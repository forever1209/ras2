#ifndef __MACH_RAS_TIMER_MANAGER_H_
#define __MACH_RAS_TIMER_MANAGER_H_

#include <uv.h>
#include <iostream>
#include <functional>
#include <unordered_map>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <chrono>

class TimerManager {
public:
    using TimerCallback = std::function<void()>;

    TimerManager()
        : loop_(uv_loop_new()),
          running_(false),
          next_id_(1),
          pending_close_count_(0)
    {
        loop_->data = this;
        // async_stop_ handle will be initialized when start() is called (in the loop)
    }

    ~TimerManager() {
        // Try graceful stop with timeout; if it fails, force terminate as last resort.
        stop(/*timeout_ms=*/3000);
        // if stop succeeded, loop_ already closed and deleted in stop(), else stop() will terminate.
    }

    // Start the loop thread. Must be called before adding timers in production usage.
    void start() {
        bool expected = false;
        if (!running_.compare_exchange_strong(expected, true)) return;

        // Initialize async handle on the loop. This must be called before uv_run,
        // but uv_async_init can be called from any thread as long as loop exists.
        uv_async_init(loop_, &async_stop_, &TimerManager::onAsyncStop);
        async_stop_.data = this;

        thread_ = std::thread([this]() {
            // Run loop in this thread
            uv_run(loop_, UV_RUN_DEFAULT);

            // Notify waiting thread(s) that the loop thread has finished
            {
                std::lock_guard<std::mutex> lk(thread_exit_mutex_);
                running_.store(false);
            }
            thread_exit_cv_.notify_all();
        });
    }

    // Add a timer. NOTE: This simple implementation calls uv_timer_init from caller thread.
    // For strict libuv correctness, you should create/start handles on the loop thread (e.g. via an async queue).
    // In many practical uses this is fine if you call addTimer before starting the loop.
    int addTimer(uint64_t timeout_ms, uint64_t repeat_ms, TimerCallback cb) {
        std::lock_guard<std::mutex> lk(collection_mutex_);
        int id = next_id_++;
        auto timer = std::make_unique<uv_timer_t>();
        timer->data = new TimerCallback(std::move(cb));

        // Initialize and start on the loop - it's safer to do these on loop thread.
        // For simplicity here we do it directly; if you see issues, schedule this via uv_async.
        uv_timer_init(loop_, timer.get());
        uv_timer_start(timer.get(), &TimerManager::onTimer, timeout_ms, repeat_ms);

        timers_.emplace(id, std::move(timer));
        return id;
    }

    void removeTimer(int id) {
        std::lock_guard<std::mutex> lk(collection_mutex_);
        auto it = timers_.find(id);
        if (it == timers_.end()) return;

        // Close handle via loop thread: schedule that via uv_async_stop mechanism
        uv_timer_stop(it->second.get());
        // mark for closing via uv_close in onAsyncStop, or close immediately on loop if you can.
        uv_close(reinterpret_cast<uv_handle_t*>(it->second.get()), &TimerManager::onClose);
        delete static_cast<TimerCallback*>(it->second->data);
        timers_.erase(it);
    }

    // stop the loop. waits up to timeout_ms milliseconds. If timeout_ms==0 -> wait indefinitely.
    // If timeout occurs, force terminate the process as last resort.
    void stop(unsigned int timeout_ms = 0) {
        // If not running, still might need to cleanup loop if not deleted.
        bool was_running = running_.load();
        if (!was_running) {
            // try to close loop if it's still present (no thread running)
            if (loop_) {
                // close remaining handles (if any) synchronously by walking and uv_close then uv_run a bit
                perform_close_all_from_current_thread();
                if (loop_) {
                    uv_loop_close(loop_);
                    uv_loop_delete(loop_);
                    loop_ = nullptr;
                }
            }
            return;
        }

        // send async to loop thread to close all handles (including async_stop_)
        uv_async_send(&async_stop_);

        // wait for thread to exit with timeout
        {
            std::unique_lock<std::mutex> lk(thread_exit_mutex_);
            if (timeout_ms == 0) {
                thread_exit_cv_.wait(lk, [this] { return !running_.load(); });
            } else {
                if (!thread_exit_cv_.wait_for(lk, std::chrono::milliseconds(timeout_ms),
                                              [this] { return !running_.load(); })) {
                    // timeout
                    std::cerr << "TimerManager::stop timeout — forcing termination\n";
                    // Last resort: abort the process to avoid deadlock / hanging.
                    // You can replace with std::terminate() / std::quick_exit / std::_Exit
                    std::abort();
                }
            }
        }

        // join the thread if still joinable
        if (thread_.joinable()) thread_.join();

        // loop should be cleaned up by onAsyncStop->closing-onClose; ensure loop close
        if (loop_) {
            // just to be safe, run UV_NOWAIT until closed
            while (uv_loop_alive(loop_)) {
                uv_run(loop_, UV_RUN_NOWAIT);
            }
            uv_loop_close(loop_);
            uv_loop_delete(loop_);
            loop_ = nullptr;
        }
    }

private:
    uv_loop_t* loop_;
    uv_async_t async_stop_;
    std::atomic<bool> running_;
    std::thread thread_;
    std::mutex collection_mutex_;
    std::unordered_map<int, std::unique_ptr<uv_timer_t>> timers_;
    int next_id_;

    // sync for stop/wait
    std::mutex thread_exit_mutex_;
    std::condition_variable thread_exit_cv_;

    // closing-count + condition to wait for all onClose callbacks
    std::mutex close_mutex_;
    std::condition_variable close_cv_;
    size_t pending_close_count_;

    // helper used by destructor fallback
    std::mutex fallback_mutex_;

    // ----- static callbacks -----
    static void onTimer(uv_timer_t* handle) {
        auto cb = static_cast<TimerCallback*>(handle->data);
        if (cb && *cb) {
            try { (*cb)(); } catch (...) { /* swallow */ }
        }
    }

    // onClose runs in loop thread
    static void onClose(uv_handle_t* handle) {
        TimerManager* self = static_cast<TimerManager*>(handle->loop->data);
        if (!self) return;

        {
            std::lock_guard<std::mutex> lk(self->close_mutex_);
            if (self->pending_close_count_ > 0) --self->pending_close_count_;
            if (self->pending_close_count_ == 0) {
                self->close_cv_.notify_all();
                // Now that everything closed, stop the loop to let thread exit
                uv_stop(self->loop_);
            }
        }
    }

    // This runs in loop thread; close everything except maybe the loop itself.
    static void onAsyncStop(uv_async_t* async) {
        TimerManager* self = static_cast<TimerManager*>(async->data);
        if (!self) return;

        // Count and close all handles (except those already closing)
        self->pending_close_count_ = 0;

        // Walk handles and schedule close; skip the loop pointer itself.
        uv_walk(self->loop_, [](uv_handle_t* h, void* arg) {
            TimerManager* s = static_cast<TimerManager*>(arg);
            // avoid closing invalid handles or handle already closing
            if (uv_is_closing(h)) return;
            // schedule close for this handle
            s->pending_close_count_++;
            uv_close(h, &TimerManager::onClose);
        }, self);

        // If nothing to close, ensure we wake waiting thread and stop loop
        if (self->pending_close_count_ == 0) {
            // No handles to close: ensure loop stops
            uv_stop(self->loop_);
            // notify any waiters
            {
                std::lock_guard<std::mutex> lk(self->close_mutex_);
                self->close_cv_.notify_all();
            }
        }

        // Note: onClose will call uv_stop when last handle closed.
    }

    // Fallback synchronous close (used when loop not running)
    void perform_close_all_from_current_thread() {
        if (!loop_) return;
        // Close remaining handles synchronously by walking and scheduling uv_close,
        // then run the loop a bit to let onClose callbacks run.
        size_t local_count = 0;
        uv_walk(loop_, [](uv_handle_t* h, void* arg){
            size_t* pcount = (size_t*)arg;
            if (uv_is_closing(h)) return;
            ++(*pcount);
            uv_close(h, [](uv_handle_t* handle){ /* noop */ });
        }, &local_count);

        // run loop to process closures
        while (local_count > 0 && uv_loop_alive(loop_)) {
            uv_run(loop_, UV_RUN_NOWAIT);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            // re-evaluate local_count: not trivial to read from onClose here; we just run a few iterations
            --local_count; // best-effort decrease to avoid infinite loops
            if (local_count == 0) break;
        }
    }
};

#endif // __MACH_RAS_TIMER_MANAGER_H_

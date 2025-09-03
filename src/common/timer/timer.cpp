#include "timer.h"
#include <thread>
namespace ras
{
namespace time
{
Timer::Timer(std::chrono::nanoseconds nanos, TimerCallback&& callback)
    : callback_(std::forward<TimerCallback>(callback)) , nanos_(nanos) {
  if (nanos.count() <= 0) {
    // TIME_LOG_ERROR << "Create Timer failed! "
    //                << "Timer period is invalid";
    Cancel();
  }
  period_ = time::Duration::FromChrono(nanos_);
}

Timer::Timer(Duration nanos, TimerCallback&& callback)
    : callback_(std::forward<TimerCallback>(callback)) , period_(nanos) {
  if (nanos < Duration::Min()) {
    // TIME_LOG_ERROR << "Create Timer failed! "
    //                << "Timer period is invalid";
    Cancel();
  }
  nanos_ = period_.ToChrono();
}

Timer::~Timer() {}

void Timer::Cancel() { active_ = false; }

bool Timer::IsCanceled() { return !active_.load(); }

GenericTimer::~GenericTimer() {
  Cancel();
  if (timer_thread_) {
    timer_thread_->join();
    timer_thread_.reset();
  }
}

bool GenericTimer::IsSteady() { return false; }

void GenericTimer::TriggerCallback() {
  auto lambda = [&]() -> void {
    while (active_.load()) {
      if (!active_.load()) return;
      callback_();
      clock_.SleepUntil(next_trigger_ts_.load());
      next_trigger_ts_.store(next_trigger_ts_.load() + period_);
    }
  };

  timer_thread_ = std::make_shared<std::thread>(lambda);
}

Timestamp GenericTimer::GetNextTrigger() {
  if (IsCanceled()) {
    // TIME_LOG_INFO << "GenericTimer is already canceled";
    return Timestamp::Max();
  }

  return next_trigger_ts_.load();
}

WallTimer::~WallTimer() {
  Cancel();
  if (timer_thread_) {
    timer_thread_->join();
    timer_thread_.reset();
  }
}

bool WallTimer::IsSteady() { return true; }

void WallTimer::TriggerCallback() {
  auto lambda = [&]() -> void {
    while (active_.load()) {
      if (!active_.load()) return;
      callback_();
      std::this_thread::sleep_until(next_trigger_tp_.load());
      next_trigger_tp_.store(next_trigger_tp_.load() + nanos_);
    }
  };

  timer_thread_ = std::make_shared<std::thread>(lambda);
}

Timestamp WallTimer::GetNextTrigger() {
  if (IsCanceled()) {
    // TIME_LOG_INFO << "WallTimer is already canceled";
    return Timestamp::Max();
  }

  return Timestamp(next_trigger_tp_.load());
}

} // namespace time

} // namespace ras
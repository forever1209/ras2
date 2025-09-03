#include "clock.h"
#include <algorithm>
#include <condition_variable>
#include <unistd.h>
#include <cstring>
#include <atomic>

namespace ras
{
namespace time
{
bool Clock::is_sim_{false};
std::shared_ptr<Clock::SimClockImpl> Clock::sim_impl_{nullptr};

class Clock::SimClockImpl {
 public:
  // Take a snapshot as reference when clock state changes(pause, resume, rate
  // change, jump)
  struct TimeReference {
    Timestamp sim_time;
    SteadyTimepoint steady_time;
  };

  // Timestamp from bag and steady_clock
  struct SimStorage {
    Timestamp clock_msg_tp;
    SteadyTimepoint steady_tp;
  };

  SimClockImpl() {
    auto lambda = []() { return std::chrono::steady_clock::now(); };
    now_func_steady_ = lambda;
  }
  ~SimClockImpl() = default;

  Timestamp SteadyToSim(SteadyTimepoint steady_time) {
    return reference_.sim_time + Duration::FromChrono(steady_time - reference_.steady_time) * rate_.load();
  }

  SteadyTimepoint SimToSteady(Timestamp sim_time) {
    const auto diff_nanos = ((sim_time - reference_.sim_time) / rate_.load()).ToNanoSeconds();
    return reference_.steady_time + std::chrono::nanoseconds(diff_nanos);
  }

  Timestamp GetSimNow() {
    if (paused_) {
      return reference_.sim_time;
    }
    return std::min(SteadyToSim(now_func_steady_()), storage_.clock_msg_tp);
  }

  void Snapshot(Timestamp sim_time) {
    reference_.sim_time = sim_time;
    reference_.steady_time = now_func_steady_();
    // TIME_LOG_VERBOSE << "Latest Snapshot: ref.sim = " << reference_.sim_time;
  }

  void Snapshot() { Snapshot(GetSimNow()); }

  void Jump(Timestamp sim_time) {
    std::lock_guard<std::mutex> lck(impl_mtx_);
    Snapshot(sim_time);
    cv_.notify_all();
  }

  void SleepForImpl(const Duration& duration) {
    std::unique_lock<std::mutex> lck(impl_mtx_);
    if (paused_.load()) {
      cv_.wait(lck);
    } else {
      cv_.wait_for(lck, duration.ToChrono());
    }
  }

  std::mutex impl_mtx_;
  std::condition_variable cv_;
  std::atomic<double> rate_{1.0};
  std::atomic<bool> paused_{false};
  TimeReference reference_;
  NowFuncSteady now_func_steady_;
  SimStorage storage_;
  bool ts_arrived_{false};
};

Clock::Clock() {}

Clock::~Clock() {}

Clock& Clock::GetInstance() {
  static Clock instance;
  return instance;
}

Timestamp Clock::GetSystemNow() { return Timestamp(std::chrono::system_clock::now()); }


Timestamp Clock::GetDataNow() { return Timestamp(std::chrono::data_clock::now()); }

Timestamp Clock::GetSteadyNow() { return Timestamp(std::chrono::steady_clock::now()); }

Timestamp Clock::GetMosNow() {
  if (is_sim_) {
    return sim_impl_->GetSimNow();
  }
  return Timestamp(std::chrono::system_clock::now());
}

void Clock::SleepFor(Duration duration) {
  if (duration <= Duration::Zero()) {
    // TIME_LOG_ERROR << "Sleep: Negative Duration.";
    return;
  }

  if (is_sim_) {
    // sim clock
    sim_impl_->SleepForImpl(duration);
    return;
  }

  struct timespec ts;
  ts.tv_sec = duration.ToNanoSeconds() / (int64_t)1E9;
  ts.tv_nsec = duration.ToNanoSeconds() % (int64_t)1E9;
  while ((nanosleep(&ts, nullptr) == -1) && (errno == EINTR)) {
  }
}

void Clock::SleepUntil(Timestamp ts) { return SleepFor(ts - GetMosNow()); }

void Clock::SetNow(Timestamp ts) {
  if (is_sim_) {
    std::lock_guard<std::mutex> lck(sim_impl_->impl_mtx_);
    sim_impl_->storage_.clock_msg_tp = ts;
    sim_impl_->storage_.steady_tp = sim_impl_->now_func_steady_();
    if (!sim_impl_->ts_arrived_) {
      sim_impl_->reference_.sim_time = ts;
      sim_impl_->reference_.steady_time = sim_impl_->storage_.steady_tp;
      sim_impl_->ts_arrived_ = true;
    }
  }
}

bool Clock::IsMosTimeActive() { return is_sim_; }

void Clock::EnableSimTime() {
  if (!is_sim_) {
    is_sim_ = true;
    sim_impl_ = std::make_shared<SimClockImpl>();
  }
}

}  // namespace time

double GetSystemNowInSec() { return time::Clock::GetSystemNow().UnixTime(); }


double GetDataNowInSec() { return time::Clock::GetDataNow().UnixTime(); }

double GetSteadyNowInSec() { return time::Clock::GetSteadyNow().UnixTime(); }

double GetMosNowInSec() { return time::Clock::GetMosNow().UnixTime(); }

} // namespace ras
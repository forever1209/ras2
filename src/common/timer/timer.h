#ifndef __ras_timer_timer_h
#define __ras_timer_timer_h
#include <atomic>
#include <iostream>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <thread>
#include "time.h"
#include "clock.h"
namespace ras
{
namespace time
{
// Timer interface
class Timer {
 public:
  using TimerCallback = std::function<void()>;

  explicit Timer(std::chrono::nanoseconds nanos, TimerCallback&& callback);
  explicit Timer(Duration nanos, TimerCallback&& callback);
  virtual ~Timer();

  virtual bool IsSteady() = 0;
  virtual void TriggerCallback() = 0;
  virtual Timestamp GetNextTrigger() = 0;

  void Cancel();
  bool IsCanceled();

 protected:
  std::atomic<bool> active_{true};
  TimerCallback callback_;
  Duration period_;
  std::chrono::nanoseconds nanos_;
};

// Generic timer using MosClock
class GenericTimer : public Timer {
 public:
  GenericTimer(std::chrono::nanoseconds nanos, TimerCallback&& callback) : Timer(nanos, std::move(callback)) {}
  GenericTimer(Duration nanos, TimerCallback&& callback) : Timer(nanos, std::move(callback)) {}
  ~GenericTimer();

  bool IsSteady() override;
  void TriggerCallback() override;
  Timestamp GetNextTrigger() override;

 private:
  Clock clock_{Clock::GetInstance()};
  std::atomic<Timestamp> next_trigger_ts_{Clock::GetMosNow() + period_};
  std::shared_ptr<std::thread> timer_thread_ = nullptr;
};

// Wall timer using SteadyClock
class WallTimer : public Timer {
 public:
  WallTimer(std::chrono::nanoseconds nanos, TimerCallback&& callback) : Timer(nanos, std::move(callback)) {}
  WallTimer(Duration nanos, TimerCallback&& callback) : Timer(nanos, std::move(callback)) {}
  ~WallTimer();

  bool IsSteady() override;
  void TriggerCallback() override;
  Timestamp GetNextTrigger() override;

 private:
  std::atomic<SteadyTimepoint> next_trigger_tp_{std::chrono::steady_clock::now() + nanos_};
  std::shared_ptr<std::thread> timer_thread_ = nullptr;
};

namespace details {

template <typename DurationRepT, typename DurationT>
std::chrono::nanoseconds SafeCastToPeriodInNs(std::chrono::duration<DurationRepT, DurationT> period) {
  if (period < std::chrono::duration<DurationRepT, DurationT>::zero()) {
    //TIME_LOG_WARN << "Timer period cannot be negative";
    return std::chrono::nanoseconds::max();
  }

  constexpr auto maximum_safe_cast_ns =
      std::chrono::nanoseconds::max() - std::chrono::duration<DurationRepT, DurationT>(1);

  constexpr auto ns_max_as_double =
      std::chrono::duration_cast<std::chrono::duration<double, std::chrono::nanoseconds::period>>(maximum_safe_cast_ns);
  if (period > ns_max_as_double) {
    //TIME_LOG_WARN << "Timer period must be less than std::chrono::nanoseconds::max()";
    return std::chrono::nanoseconds::max();
  }

  const auto period_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(period);
  if (period_ns < std::chrono::nanoseconds::zero()) {
    //TIME_LOG_WARN << "Casting timer period to nanoseconds resulted in integer overflow.";
    return std::chrono::nanoseconds::max();
  }

  return period_ns;
}

}  // namespace details

// create generic timer
template <typename DurationRepT, typename DurationT, typename CallbackT>
std::shared_ptr<GenericTimer> InternalCreateGenericTimer(std::chrono::duration<DurationRepT, DurationT> period,
                                                         CallbackT callback) {
  const std::chrono::nanoseconds period_ns = details::SafeCastToPeriodInNs(period);
  if (period_ns == std::chrono::nanoseconds::max()) {
    std::cout << "Duration cast failed \n";
    return nullptr;
  }
  auto timer = std::make_shared<GenericTimer>(period_ns, std::move(callback));
  timer->TriggerCallback();
  return timer;
}

template <typename CallbackT>
std::shared_ptr<GenericTimer> InternalCreateGenericTimer(Duration period, CallbackT callback) {
  auto timer = std::make_shared<GenericTimer>(period, std::move(callback));
  timer->TriggerCallback();
  return timer;
}

// create wall timer
template <typename DurationRepT, typename DurationT, typename CallbackT>
std::shared_ptr<WallTimer> InternalCreateWallTimer(std::chrono::duration<DurationRepT, DurationT> period,
                                                   CallbackT callback) {
  const std::chrono::nanoseconds period_ns = details::SafeCastToPeriodInNs(period);
  if (period_ns == std::chrono::nanoseconds::max()) {
    std::cout << "Duration cast failed \n";
    return nullptr;
  }
  auto timer = std::make_shared<WallTimer>(period_ns, std::move(callback));
  timer->TriggerCallback();
  return timer;
}

template <typename CallbackT>
std::shared_ptr<WallTimer> InternalCreateWallTimer(Duration period, CallbackT callback) {
  auto timer = std::make_shared<WallTimer>(period, std::move(callback));
  timer->TriggerCallback();
  return timer;
}
} // namespace time

} // namespace ras


#endif //__ras_timer_timer_h
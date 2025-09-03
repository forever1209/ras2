#ifndef __mach_ros_timer_clock_h
#define __mach_ros_timer_clock_h
#include <chrono>
#include <cstdint>
#include <ctime>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "time.h"
#include "chrono_data_clock.h"

namespace ras
{
namespace time
{
using Duration = ras::time::Duration;
using Timestamp = ras::time::Timestamp;
using SteadyTimepoint = std::chrono::steady_clock::time_point;
using NowFuncSteady = std::function<std::chrono::steady_clock::time_point()>;
class Clock {
 public:
  static Clock& GetInstance();
  static Timestamp GetSystemNow();
  static Timestamp GetDataNow();
  static Timestamp GetSteadyNow();
  static Timestamp GetMosNow();
  Clock();
  ~Clock();

  void SleepFor(Duration duration);
  void SleepUntil(Timestamp ts);

  // For SimulationClock
  // return true if clock is of MosClock type && sim time is active
  bool IsMosTimeActive();
  // enable sim time
  void EnableSimTime();
  // set timestamp from bag
  void SetNow(Timestamp ts);

 private:
  static bool is_sim_;

  class SimClockImpl;
  static std::shared_ptr<SimClockImpl> sim_impl_;
};
} // namespace time
double GetSystemNowInSec();


double GetDataNowInSec() ;

double GetSteadyNowInSec();

double GetMosNowInSec() ;
} // namespace ras

#endif //__mach_ros_timer_clock_h
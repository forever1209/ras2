#ifndef __ras_timer_chrono_data_clock_h
#define __ras_timer_chrono_data_clock_h
#include <chrono>
#include <cstdint>
#include <ctime>
using namespace std::chrono_literals;
namespace std {
namespace chrono {

class data_clock {
 public:
  using rep = int64_t;
  using period = std::ratio<1, 1000000000>;
  using duration = std::chrono::duration<rep, period>;
  using time_point = std::chrono::time_point<data_clock>;
  static constexpr bool is_steady = false;

  static data_clock::time_point now() noexcept;


};

}  // namespace chrono
}  // namespace std

#endif //__ras_timer_chrono_data_clock_h
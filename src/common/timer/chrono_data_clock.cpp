#include "chrono_data_clock.h"
#include <unistd.h>
#include <cstring>

namespace std {
namespace chrono {
data_clock::time_point data_clock::now() noexcept {
  int ret = 0;
  struct timespec ts;
  std::memset(&ts, 0, sizeof(ts));

  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  ts.tv_sec = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
  ts.tv_nsec = std::chrono::duration_cast<std::chrono::nanoseconds>(
    duration % std::chrono::seconds(1)).count();
  if (ret != 0) {
      // 处理错误：抛异常、返回默认值或打印日志
    //   TIME_LOG_ERROR << "PtpClockTime::get error: " << ret;
      
      return std::chrono::time_point<data_clock>(std::chrono::nanoseconds(0));
  }

  // 转换 timespec -> nanoseconds
  auto ns = static_cast<int64_t>(ts.tv_sec) * 1'000'000'000LL + ts.tv_nsec;
  return std::chrono::time_point<data_clock>(std::chrono::nanoseconds(ns));
}

}  // namespace chrono
}  // namespace std
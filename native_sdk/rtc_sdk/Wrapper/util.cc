#include "util.h"
#include <chrono>
#include <stddef.h>
#include <sys/time.h>
#include <thread>
namespace Util {
//获取当前系统时间戳，毫秒
int64_t TimeMillis() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

//休眠若干毫秒
void Sleep(int64_t durationMs) {
  std::this_thread::sleep_for(std::chrono::milliseconds(durationMs));
}
} // namespace Util
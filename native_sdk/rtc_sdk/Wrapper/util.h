#ifndef _UTIL_H_
#define _UTIL_H_
#include <stdint.h>
namespace Util {
//获取当前系统时间戳，毫秒
int64_t TimeMillis();
//休眠若干毫秒
void Sleep(int64_t duration);
} // namespace Util
#endif // !_UTIL_H_
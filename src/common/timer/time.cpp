#include "time.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <iomanip>
#include <utility>
namespace ras
{
namespace time
{
Duration& Duration::operator+=(Duration t) {
  t_ += t.t_;
  return *this;
}

Duration& Duration::operator-=(Duration t) {
  t_ -= t.t_;
  return *this;
}

Duration& Duration::operator*=(double scale) {
  t_ *= scale;
  return *this;
}

Duration& Duration::operator/=(double scale) {
  t_ /= scale;
  return *this;
}

Duration& Duration::operator*=(int scale) {
  t_ *= scale;
  return *this;
}

Duration& Duration::operator/=(int scale) {
  t_ /= scale;
  return *this;
}

constexpr Duration operator*(double scale, Duration t) { return t * scale; }

std::ostream& operator<<(std::ostream& os, Duration t) {
  os << t.ToSeconds() << "s";
  return os;
}

Timestamp& Timestamp::operator+=(Duration dt) {
  time_from_epoch_ += dt.t_;
  return *this;
}

Timestamp& Timestamp::operator-=(Duration dt) {
  time_from_epoch_ -= dt.t_;
  return *this;
}

std::string Timestamp::DebugString() const {
  const double seconds = time_from_epoch_.ToSeconds();
  const std::time_t c_time = seconds;
  const double remain_ms = 1000 * (seconds - c_time);
  tm tm_time;
  localtime_r(&c_time, &tm_time);
  std::stringstream ss;
  ss << std::put_time(&tm_time, "%Y-%m-%d %H:%M:%S") << " " << std::setprecision(15) << remain_ms << "ms"
     << " (UTC: " << std::setprecision(15) << seconds << "s)";
  return ss.str();
}

Timestamp::operator double() { return UnixTime(); }

std::ostream& operator<<(std::ostream& os, Timestamp t) {
  os << t.DebugString();
  return os;
}
} // namespace time

} // namespace ras
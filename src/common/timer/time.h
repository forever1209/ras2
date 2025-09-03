#ifndef __ras_timer_time_h
#define __ras_timer_time_h
#include <chrono>
#include <cstdint>
#include <optional>
#include <ostream>
#include <string>

namespace ras
{
namespace time
{
/**
 * @brief Basic class for time period.
 *
 */
class Duration {
 public:
  constexpr Duration() = default;
  constexpr Duration(int64_t seconds, int64_t nanoseconds)
      : t_(std::chrono::seconds(seconds) + std::chrono::nanoseconds(nanoseconds)) {}

  Duration(const Duration&) = default;

  static constexpr Duration Min() { return std::chrono::nanoseconds::min(); }
  static constexpr Duration Max() { return std::chrono::nanoseconds::max(); }
  static constexpr Duration Zero() { return Duration(); }
  static constexpr Duration Seconds(int t) { return std::chrono::nanoseconds(static_cast<int64_t>(t) * 1000000000L); }
  static constexpr Duration Seconds(int64_t t) { return std::chrono::nanoseconds(t * 1000000000L); }
  static constexpr Duration Seconds(double t) {
    return std::chrono::nanoseconds(static_cast<int64_t>(t * 1000000000L));
  }
  static constexpr Duration Microseconds(int microsec) {
    return std::chrono::nanoseconds(static_cast<int64_t>(microsec) * 1000L);
  }
  static constexpr Duration Microseconds(int64_t microsec) { return std::chrono::nanoseconds(microsec * 1000L); }
  static constexpr Duration Microseconds(double microsec) {
    return std::chrono::nanoseconds(static_cast<int64_t>(microsec * 1000L));
  }
  static constexpr Duration Milliseconds(int millisec) {
    return std::chrono::nanoseconds(static_cast<int64_t>(millisec) * 1000000L);
  }
  static constexpr Duration Milliseconds(int64_t millisec) { return std::chrono::nanoseconds(millisec * 1000000L); }
  static constexpr Duration Milliseconds(double millisec) {
    return std::chrono::nanoseconds(static_cast<int64_t>(millisec * 1000000L));
  }

  static Duration FromChrono(std::chrono::nanoseconds t) { return Duration(t); }
  std::chrono::nanoseconds ToChrono() const { return t_; }
  double ToSeconds() const { return std::chrono::duration<double>(t_).count(); }
  double ToMilliSeconds() const { return ToSeconds() * 1E3; }
  double ToMicroSeconds() const { return ToSeconds() * 1E6; }
  std::int64_t ToNanoSeconds() const { return t_.count(); }

  // Operator +-, --duration = duration
  constexpr Duration operator+() const { return +t_; }
  constexpr Duration operator-() const { return -t_; }
  // Operator +-, d3 = d1 + d2, d1 = d3 - d2
  constexpr Duration operator+(Duration t) const { return t_ + t.t_; }
  constexpr Duration operator-(Duration t) const { return t_ - t.t_; }
  // Operator */ for int and double
  constexpr Duration operator*(double scale) const { return Duration(0, t_.count() * scale); }
  constexpr Duration operator/(double scale) const { return *this * (1.0 / scale); }
  constexpr Duration operator*(int scale) const { return Duration(0, t_.count() * scale); }
  constexpr Duration operator/(int scale) const { return *this * (1.0 / scale); }
  // Operator * for d2 = a * d1
  friend constexpr Duration operator*(double scale, Duration t);
  // Operator / for a = d2 / d1
  constexpr double operator/(Duration t) const { return static_cast<double>(t_.count()) / t.t_.count(); }

  Duration operator%(Duration divisor) const { return Duration(0, t_.count() % divisor.t_.count()); }

  constexpr bool operator>(Duration t) const { return t_ > t.t_; }
  constexpr bool operator<(Duration t) const { return t_ < t.t_; }
  constexpr bool operator==(Duration t) const { return t_ == t.t_; }
  constexpr bool operator!=(Duration t) const { return t_ != t.t_; }
  constexpr bool operator>=(Duration t) const { return t_ >= t.t_; }
  constexpr bool operator<=(Duration t) const { return t_ <= t.t_; }

  Duration& operator+=(Duration t);
  Duration& operator-=(Duration t);
  Duration& operator*=(double scale);
  Duration& operator/=(double scale);
  Duration& operator*=(int scale);
  Duration& operator/=(int scale);

 private:
  std::chrono::nanoseconds t_ = std::chrono::nanoseconds();
  // enable implicit conversion for internal use
  constexpr Duration(std::chrono::nanoseconds duration) : t_(duration) {}
  friend class Timestamp;
};

static_assert(sizeof(Duration) == sizeof(std::int64_t));

constexpr Duration operator*(double scale, Duration t);
std::ostream& operator<<(std::ostream& os, Duration t);

/**
 * @brief Basic class for time point.
 *
 */
class Timestamp {
 public:
  constexpr Timestamp() = default;
  Timestamp(const Timestamp&) = default;
  template <typename ClockType>
  explicit constexpr Timestamp(std::chrono::time_point<ClockType> t)
      : time_from_epoch_(std::chrono::duration_cast<std::chrono::nanoseconds>(t.time_since_epoch())) {}
  static constexpr Timestamp FromEpoch(Duration from_epoch) { return Timestamp(from_epoch); }

  static constexpr Timestamp SecondsFromEpoch(double seconds) { return Timestamp(Duration::Seconds(seconds)); }
  static constexpr Timestamp SecondsFromEpoch(int seconds) {
    return Timestamp(Duration::Seconds(static_cast<int64_t>(seconds)));
  }
  static constexpr Timestamp SecondsFromEpoch(int64_t seconds) { return Timestamp(Duration::Seconds(seconds)); }
  static constexpr Timestamp MicrosecondsFromEpoch(double microsec) {
    return Timestamp(Duration::Microseconds(microsec));
  }
  static constexpr Timestamp MicrosecondsFromEpoch(int microsec) {
    return Timestamp(Duration::Microseconds(static_cast<int64_t>(microsec)));
  }
  static constexpr Timestamp MicrosecondsFromEpoch(int64_t microsec) {
    return Timestamp(Duration::Microseconds(microsec));
  }
  static constexpr Timestamp MillisecondsFromEpoch(double millisec) {
    return Timestamp(Duration::Milliseconds(millisec));
  }
  static constexpr Timestamp MillisecondsFromEpoch(int millisec) {
    return Timestamp(Duration::Milliseconds(static_cast<int64_t>(millisec)));
  }
  static constexpr Timestamp MillisecondsFromEpoch(int64_t millisec) {
    return Timestamp(Duration::Milliseconds(millisec));
  }

  static constexpr Timestamp Min() { return Timestamp(Duration::Min()); }
  static constexpr Timestamp Max() { return Timestamp(Duration::Max()); }

  operator double();

  constexpr Duration operator-(Timestamp t) const { return time_from_epoch_ - t.time_from_epoch_; }
  constexpr Timestamp operator-(Duration dt) const { return Timestamp(time_from_epoch_ - dt); }
  constexpr Timestamp operator+(Duration dt) const { return Timestamp(time_from_epoch_ + dt); }

  constexpr bool operator>(Timestamp t) const { return time_from_epoch_ > t.time_from_epoch_; }
  constexpr bool operator<(Timestamp t) const { return time_from_epoch_ < t.time_from_epoch_; }
  constexpr bool operator==(Timestamp t) const { return time_from_epoch_ == t.time_from_epoch_; }
  constexpr bool operator!=(Timestamp t) const { return time_from_epoch_ != t.time_from_epoch_; }
  constexpr bool operator>=(Timestamp t) const { return time_from_epoch_ >= t.time_from_epoch_; }
  constexpr bool operator<=(Timestamp t) const { return time_from_epoch_ <= t.time_from_epoch_; }

  Timestamp& operator+=(Duration dt);
  Timestamp& operator-=(Duration dt);

  std::chrono::nanoseconds ToChrono() const { return time_from_epoch_.ToChrono(); }

  // Same as stream << timestamp.
  std::string DebugString() const;
  // You should almost NEVER need to use this except for logging
  double UnixTime() const { return time_from_epoch_.ToSeconds(); }
  double AsSec() const { return time_from_epoch_.ToSeconds(); }
  double AsMs() const { return time_from_epoch_.ToSeconds() * 1e3; }
  double AsUs() const { return time_from_epoch_.ToSeconds() * 1e6; }
  double AsNs() const { return time_from_epoch_.ToSeconds() * 1e9; }
  void AsSecNs(int32_t& sec, uint32_t& ns) {
    sec = (int32_t)AsSec();
    ns = AsNs() - sec * 1e9;
  }
  friend std::ostream& operator<<(std::ostream&, Timestamp);

 private:
  explicit constexpr Timestamp(Duration from_epoch) : time_from_epoch_(from_epoch) {}

  Duration time_from_epoch_;
};

/**
 * Zero time point for all project // TODO
 */
constexpr Timestamp kT0 = Timestamp::FromEpoch(Duration(1636000000, 0));

static_assert(sizeof(Timestamp) == sizeof(std::int64_t));

std::ostream& operator<<(std::ostream& os, Timestamp t);
} // namespace time

} // namespace ras
namespace std {

inline ras::time::Duration abs(ras::time::Duration dt) { return (dt < ras::time::Duration::Zero()) ? -dt : dt; }

}  // namespace std
#endif //__ras_timer_time_h
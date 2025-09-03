/******************************************************************************
 *
 * Copyright (C), 2023, mach Inc.
 *
 * @file    log.h
 * @brief   Unify the external interface of Spdlog through macros.
 *          You only need to include this header to use logger.
 * @author  Silas (yangjinhua@megvii.com)
 * @date    2023/08/22 15:08:17
 * @version V2.0.0
 *
 * ----------------------------------------------------------------------------
 * @note    历史版本    修改人员    修改日期      修改内容
 *          V2.0.0     Silas     23/11/07     Added interface to support output
 *                                            of more log levels.
 *          V2.1.0     Silas     23/12/13     Added SCHECK_OP series interfaces.
 ******************************************************************************
 */

#ifndef RAS_COMMON_LOGGER_LOG_H_
#define RAS_COMMON_LOGGER_LOG_H_

#include <logger_manager.h>

#include <atomic>
#include <sstream>
#include <string>

#ifndef DEFAULT_LOGGER
#define DEFAULT_LOGGER ras::LoggerManager::Instance()->DefaultLogger()
#else
#error 'DEFAULT_LOGGER' has been defined.
#endif

#ifndef SLOG_MODULE
#define SLOG_MODULE(module_logger, log_severity)                \
  if ((module_logger) && module_logger->IsEnable(log_severity)) \
      ras::LoggerMessage(module_logger, log_severity).stream()
#else
#error 'SLOG_MODULE' has been defined.
#endif

#define SLOG_TRACE(module_logger) SLOG_MODULE(module_logger, ras::logger::TRACE)
#define SLOG_DEBUG(module_logger) SLOG_MODULE(module_logger, ras::logger::DEBUG)
#define SLOG_INFO(module_logger) SLOG_MODULE(module_logger, ras::logger::INFO)
#define SLOG_WARN(module_logger) SLOG_MODULE(module_logger, ras::logger::WARN)
#define SLOG_ERROR(module_logger) SLOG_MODULE(module_logger, ras::logger::ERROR)
#define SLOG_CRITICAL(module_logger) SLOG_MODULE(module_logger, ras::logger::CRITICAL)

#define STRACE SLOG_MODULE(DEFAULT_LOGGER, ras::logger::TRACE)
#define SDEBUG SLOG_MODULE(DEFAULT_LOGGER, ras::logger::DEBUG)
#define SINFO SLOG_MODULE(DEFAULT_LOGGER, ras::logger::INFO)
#define SWARN SLOG_MODULE(DEFAULT_LOGGER, ras::logger::WARN)
#define SERROR SLOG_MODULE(DEFAULT_LOGGER, ras::logger::ERROR)
#define SCRITICAL SLOG_MODULE(DEFAULT_LOGGER, ras::logger::CRITICAL)

#ifndef SLOG_MODULE_IF
#define SLOG_MODULE_IF(severity, cond, module_logger) \
  if (cond) SLOG_MODULE(module_logger, severity)
#else
#error 'SLOG_MODULE_IF' has been defined.
#endif

#define SLOG_TRACE_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::TRACE, cond, module_logger)
#define SLOG_DEBUG_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::DEBUG, cond, module_logger)
#define SLOG_INFO_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::INFO, cond, module_logger)
#define SLOG_WARN_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::WARN, cond, module_logger)
#define SLOG_ERROR_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::ERROR, cond, module_logger)
#define SLOG_CRITICAL_IF(cond, module_logger) SLOG_MODULE_IF(ras::logger::CRITICAL, cond, module_logger)

#define STRACE_IF(cond) SLOG_MODULE_IF(ras::logger::TRACE, cond, DEFAULT_LOGGER)
#define SDEBUG_IF(cond) SLOG_MODULE_IF(ras::logger::DEBUG, cond, DEFAULT_LOGGER)
#define SINFO_IF(cond) SLOG_MODULE_IF(ras::logger::INFO, cond, DEFAULT_LOGGER)
#define SWARN_IF(cond) SLOG_MODULE_IF(ras::logger::WARN, cond, DEFAULT_LOGGER)
#define SERROR_IF(cond) SLOG_MODULE_IF(ras::logger::ERROR, cond, DEFAULT_LOGGER)
#define SCRITICAL_IF(cond) SLOG_MODULE_IF(ras::logger::CRITICAL, cond, DEFAULT_LOGGER)

#define SLOG_COUNTER_VARNAME_CONCAT(base, line) base##line
#define SLOG_COUNTER_VARNAME(base, line) SLOG_COUNTER_VARNAME_CONCAT(base, line)
#define SLOG_COUNTER_N SLOG_COUNTER_VARNAME(logger_counter_n_, __LINE__)
#ifndef SLOG_MODULE_EVERY
#define SLOG_MODULE_EVERY(severity, n, module_logger) \
  static std::atomic<int> SLOG_COUNTER_N(0);          \
  if (++SLOG_COUNTER_N > n) SLOG_COUNTER_N -= n;      \
  if (1 == SLOG_COUNTER_N) SLOG_MODULE(module_logger, severity)
#else
#error 'SLOG_MODULE_EVERY' has been defined.
#endif

#define SLOG_TRACE_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::TRACE, n, module_logger)
#define SLOG_DEBUG_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::DEBUG, n, module_logger)
#define SLOG_INFO_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::INFO, n, module_logger)
#define SLOG_WARN_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::WARN, n, module_logger)
#define SLOG_ERROR_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::ERROR, n, module_logger)
#define SLOG_CRITICAL_EVERY(n, module_logger) SLOG_MODULE_EVERY(ras::logger::CRITICAL, n, module_logger)

#define STRACE_EVERY(n) SLOG_MODULE_EVERY(ras::logger::TRACE, n, DEFAULT_LOGGER)
#define SDEBUG_EVERY(n) SLOG_MODULE_EVERY(ras::logger::DEBUG, n, DEFAULT_LOGGER)
#define SINFO_EVERY(n) SLOG_MODULE_EVERY(ras::logger::INFO, n, DEFAULT_LOGGER)
#define SWARN_EVERY(n) SLOG_MODULE_EVERY(ras::logger::WARN, n, DEFAULT_LOGGER)
#define SERROR_EVERY(n) SLOG_MODULE_EVERY(ras::logger::ERROR, n, DEFAULT_LOGGER)
#define SCRITICAL_EVERY(n) SLOG_MODULE_EVERY(ras::logger::CRITICAL, n, DEFAULT_LOGGER)

#ifndef PREDICT_BRANCH_NOT_TAKEN
#if 1
#define PREDICT_BRANCH_NOT_TAKEN(x) (__builtin_expect(x, 0))
#else
#define PREDICT_BRANCH_NOT_TAKEN(x) x
#endif
#else
#error 'PREDICT_BRANCH_NOT_TAKEN' has been defined.
#endif
#define SCHECK_MODULE(cond, module_logger) \
  SLOG_CRITICAL_IF(PREDICT_BRANCH_NOT_TAKEN(!(cond)), module_logger) << "Check failed: " #cond ". "

#define SCHECK(cond) SCHECK_MODULE(cond, DEFAULT_LOGGER)

#define SLOG_CHECK(cond, module_logger) SCHECK_MODULE(cond, module_logger)

namespace baselogger {
class CheckOpMessageBuilder {
 public:
  // Inserts "exprtext" and " (" to the stream.
  explicit CheckOpMessageBuilder(const char* exprtext) : stream_(new std::ostringstream) {
    *stream_ << exprtext << " (";
  }

  // Deletes "stream_".
  ~CheckOpMessageBuilder() { delete stream_; }

  // For inserting the first variable.
  std::ostream* ForVar1() { return stream_; }

  // For inserting the second variable (adds an intermediate " vs. ").
  std::ostream* ForVar2() {
    *stream_ << " vs. ";
    return stream_;
  }

  // Get the result (inserts the closing ")").
  std::string* NewString() {
    *stream_ << ")";
    return new std::string(stream_->str());
  }

 private:
  std::ostringstream* stream_;
};

template <typename T>
inline void MakeCheckOpValueString(std::ostream* os, const T& v) {
  (*os) << v;
}

template <typename T1, typename T2>
std::string* MakeCheckOpString(const T1& v1, const T2& v2, const char* exprtext) {
  CheckOpMessageBuilder comb(exprtext);
  MakeCheckOpValueString(comb.ForVar1(), v1);
  MakeCheckOpValueString(comb.ForVar2(), v2);
  return comb.NewString();
}

template <class T>
inline const T& GetReferenceableValue(const T& t) {
  return t;
}
inline char GetReferenceableValue(char t) { return t; }
inline unsigned char GetReferenceableValue(unsigned char t) { return t; }
inline signed char GetReferenceableValue(signed char t) { return t; }
inline short GetReferenceableValue(short t) { return t; }
inline unsigned short GetReferenceableValue(unsigned short t) { return t; }
inline int GetReferenceableValue(int t) { return t; }
inline unsigned int GetReferenceableValue(unsigned int t) { return t; }
inline long GetReferenceableValue(long t) { return t; }
inline unsigned long GetReferenceableValue(unsigned long t) { return t; }
inline long long GetReferenceableValue(long long t) { return t; }
inline unsigned long long GetReferenceableValue(unsigned long long t) { return t; }

template <typename T>
T CheckNotNull(std::shared_ptr<ras::Logger> logger, const char* msg, T&& t) {
  if (t == nullptr) {
    SLOG_MODULE(logger, ras::logger::CRITICAL) << msg;
  }
  return std::forward<T>(t);
}

}  // namespace baselogger

#define DEFINE_CHECK_OP_IMPL(name, op)                                               \
  template <typename T1, typename T2>                                                \
  inline std::string* name##Impl(const T1& v1, const T2& v2, const char* exprtext) { \
    if (v1 op v2)                                                                    \
      return nullptr;                                                                \
    else                                                                             \
      return baselogger::MakeCheckOpString(v1, v2, exprtext);                        \
  }

DEFINE_CHECK_OP_IMPL(Check_EQ, ==)
DEFINE_CHECK_OP_IMPL(Check_NE, !=)
DEFINE_CHECK_OP_IMPL(Check_LE, <=)
DEFINE_CHECK_OP_IMPL(Check_LT, <)
DEFINE_CHECK_OP_IMPL(Check_GE, >=)
DEFINE_CHECK_OP_IMPL(Check_GT, >)
#undef DEFINE_CHECK_OP_IMPL

typedef std::string CheckString;
#define SCHECK_OP_LOG(name, op, val1, val2, module_logger, severity)                                              \
  if (CheckString* _result = Check##name##Impl(baselogger::GetReferenceableValue(val1),                           \
                                               baselogger::GetReferenceableValue(val2), #val1 " " #op " " #val2)) \
  SLOG_MODULE(module_logger, severity) << "Check failed: " << *_result << " "

#define SCHECK_OP(name, op, val1, val2, module_logger, severity) \
  SCHECK_OP_LOG(name, op, val1, val2, module_logger, severity)

// 检查变量之间等于或者不等于：比较两个变量，如果结果不符合预期，则输出一条“CRITICAL”级别的日志
// 你可以追加日志信息类似于：SCHECK_NE(1, 2) << ": Some awesome messages!";
#define SCHECK_EQ(val1, val2) SCHECK_OP(_EQ, ==, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)
#define SCHECK_NE(val1, val2) SCHECK_OP(_NE, !=, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)
#define SCHECK_LE(val1, val2) SCHECK_OP(_LE, <=, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)
#define SCHECK_LT(val1, val2) SCHECK_OP(_LT, <, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)
#define SCHECK_GE(val1, val2) SCHECK_OP(_GE, >=, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)
#define SCHECK_GT(val1, val2) SCHECK_OP(_GT, >, val1, val2, DEFAULT_LOGGER, ras::logger::CRITICAL)

#define SLOG_CHECK_EQ(val1, val2, module_logger) SCHECK_OP(_EQ, ==, val1, val2, module_logger, ras::logger::CRITICAL)
#define SLOG_CHECK_NE(val1, val2, module_logger) SCHECK_OP(_NE, !=, val1, val2, module_logger, ras::logger::CRITICAL)
#define SLOG_CHECK_LE(val1, val2, module_logger) SCHECK_OP(_LE, <=, val1, val2, module_logger, ras::logger::CRITICAL)
#define SLOG_CHECK_LT(val1, val2, module_logger) SCHECK_OP(_LT, <, val1, val2, module_logger, ras::logger::CRITICAL)
#define SLOG_CHECK_GE(val1, val2, module_logger) SCHECK_OP(_GE, >=, val1, val2, module_logger, ras::logger::CRITICAL)
#define SLOG_CHECK_GT(val1, val2, module_logger) SCHECK_OP(_GT, >, val1, val2, module_logger, ras::logger::CRITICAL)

// 仅在log level调整为debug或以下等级才得以生效
#define SDCHECK_EQ(val1, val2) SCHECK_OP(_EQ, ==, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)
#define SDCHECK_NE(val1, val2) SCHECK_OP(_NE, !=, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)
#define SDCHECK_LE(val1, val2) SCHECK_OP(_LE, <=, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)
#define SDCHECK_LT(val1, val2) SCHECK_OP(_LT, <, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)
#define SDCHECK_GE(val1, val2) SCHECK_OP(_GE, >=, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)
#define SDCHECK_GT(val1, val2) SCHECK_OP(_GT, >, val1, val2, DEFAULT_LOGGER, ras::logger::DEBUG)

#define SDLOG_CHECK_EQ(val1, val2, module_logger) SCHECK_OP(_EQ, ==, val1, val2, module_logger, ras::logger::DEBUG)
#define SDLOG_CHECK_NE(val1, val2, module_logger) SCHECK_OP(_NE, !=, val1, val2, module_logger, ras::logger::DEBUG)
#define SDLOG_CHECK_LE(val1, val2, module_logger) SCHECK_OP(_LE, <=, val1, val2, module_logger, ras::logger::DEBUG)
#define SDLOG_CHECK_LT(val1, val2, module_logger) SCHECK_OP(_LT, <, val1, val2, module_logger, ras::logger::DEBUG)
#define SDLOG_CHECK_GE(val1, val2, module_logger) SCHECK_OP(_GE, >=, val1, val2, module_logger, ras::logger::DEBUG)
#define SDLOG_CHECK_GT(val1, val2, module_logger) SCHECK_OP(_GT, >, val1, val2, module_logger, ras::logger::DEBUG)

// 检测输入参数是否为空指针，强烈建议在构造函数的初始化列表使用
#define CHECK_NOTNULL(val) baselogger::CheckNotNull(DEFAULT_LOGGER, "'" #val "' Must be non NULL", (val))
#define LOG_CHECK_NOTNULL(module_logger, val) \
  baselogger::CheckNotNull(module_logger, "'" #val "' Must be non NULL", (val))

// 以下接口通过观察并不常用，只是保留
// 如果有需要扩展，额外再进行开发
#ifndef RETURN_IF_NULL
#define RETURN_IF_NULL(ptr)          \
  if (nullptr == ptr) {              \
    SWARN << #ptr << " is nullptr."; \
    return;                          \
  }
#else
// #error 'RETURN_IF_NULL' has been defined.
#endif

#ifndef RETURN_VAL_IF_NULL
#define RETURN_VAL_IF_NULL(ptr, val) \
  if (nullptr == ptr) {              \
    SWARN << #ptr << " is nullptr."; \
    return val;                      \
  }
#else
// #error 'RETURN_VAL_IF_NULL' has been defined.
#endif

#ifndef RETURN_IF
#define RETURN_IF(cond)           \
  if (cond) {                     \
    SWARN << #cond << " is met."; \
    return;                       \
  }
#else
// #error 'RETURN_IF' has been defined.
#endif

#ifndef RETURN_VAL_IF
#define RETURN_VAL_IF(cond, val)  \
  if (cond) {                     \
    SWARN << #cond << " is met."; \
    return val;                   \
  }
#else
// #error 'RETURN_VAL_IF' has been defined.
#endif

#define ASSERT_WITH_LOG(cond)          \
  if (!(cond)) {                       \
    SCRITICAL << #cond << " not met."; \
    throw(#cond);                      \
  }

// TODO(yangjinhua@megvii.com): Add support for Result logger.

// Support for format
#include <fmt/core.h>

#ifndef FORMATED_STRING
#define FORMATED_STRING(...) fmt::format(__VA_ARGS__);
#else
#error "FORMATED_STRING" has been redefined
#endif  // FORMATED_STRING

#define FTRACE(...)    STRACE << FORMATED_STRING(__VA_ARGS__)
#define FDEBUG(...)    SDEBUG << FORMATED_STRING(__VA_ARGS__)
#define FINFO(...)     SINFO  << FORMATED_STRING(__VA_ARGS__)
#define FWARN(...)     SWARN  << FORMATED_STRING(__VA_ARGS__)
#define FERROR(...)    SERROR << FORMATED_STRING(__VA_ARGS__)
#define FCRITICAL(...) SCRITICAL << FORMATED_STRING(__VA_ARGS__)

#define FLOG_TRACE(module_log, ...)     \
    SLOG_TRACE(module_log) << FORMATED_STRING(__VA_ARGS__)
#define FLOG_DEBUG(module_log, ...)     \
    SLOG_DEBUG(module_log) << FORMATED_STRING(__VA_ARGS__)
#define FLOG_INFO(module_log, ...)      \
    SLOG_INFO(module_log) << FORMATED_STRING(__VA_ARGS__)
#define FLOG_WARN(module_log, ...)      \
    SLOG_WARN(module_log) << FORMATED_STRING(__VA_ARGS__)
#define FLOG_ERROR(module_log, ...)     \
    SLOG_ERROR(module_log) << FORMATED_STRING(__VA_ARGS__)
#define FLOG_CRITICAL(module_log, ...)  \
    SLOG_CRITICAL(module_log) << FORMATED_STRING(__VA_ARGS__)

#endif  // RAS_COMMON_LOGGER_LOG_H_
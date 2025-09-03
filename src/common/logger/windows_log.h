#include <iostream>
#include "log.h"

#include <iomanip>
#include <iostream>
#include <mutex>
#include <string.h>
#include <time.h>

namespace ras_ui_logger {

class UILogger {
public:
  static UILogger &GetInstance() {
    static UILogger instance;
    return instance;
  }

  std::shared_ptr<ras::Logger> &GetLogger() { return logger_; }

private:
  UILogger() {
    logger_ = ras::LoggerManager::Instance()->RegisterLogger(
        "UI", ras::logger::TRACE);
  }

  std::shared_ptr<ras::Logger> logger_;
};

} // namespace ras_ui_logger

#define __FILENAME__                                                           \
  (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)

#define UI_LOG_VERBOSE                                                     \
  SLOG_TRACE(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "
#define UI_LOG_DEBUG                                                       \
  SLOG_DEBUG(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "
#define UI_LOG_INFO                                                        \
  SLOG_INFO(ras_ui_logger::UILogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "
#define UI_LOG_WARN                                                        \
  SLOG_WARN(ras_ui_logger::UILogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "
#define UI_LOG_ERROR                                                       \
  SLOG_ERROR(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "
#define UI_LOG_FATAL                                                       \
  SLOG_CRITICAL(ras_ui_logger::UILogger::GetInstance().GetLogger())              \
      << __FILENAME__ << ":" << __LINE__ << " [QT-UI] "

#define JS_LOG_VERBOSE                                                     \
  SLOG_TRACE(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "
#define JS_LOG_DEBUG                                                       \
  SLOG_DEBUG(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "
#define JS_LOG_INFO                                                        \
  SLOG_INFO(ras_ui_logger::UILogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "
#define JS_LOG_WARN                                                        \
  SLOG_WARN(ras_ui_logger::UILogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "
#define JS_LOG_ERROR                                                       \
  SLOG_ERROR(ras_ui_logger::UILogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "
#define JS_LOG_FATAL                                                       \
  SLOG_CRITICAL(ras_ui_logger::UILogger::GetInstance().GetLogger())              \
      << __FILENAME__ << ":" << __LINE__ << " [QT-JS] "


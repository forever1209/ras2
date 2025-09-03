#include <iostream>
#include "log.h"

#include <iomanip>
#include <iostream>
#include <mutex>
#include <string.h>
#include <time.h>

namespace ras_manage_logger {

class ManageLogger {
public:
  static ManageLogger &GetInstance() {
    static ManageLogger instance;
    return instance;
  }

  std::shared_ptr<ras::Logger> &GetLogger() { return logger_; }

private:
  ManageLogger() {
    logger_ = ras::LoggerManager::Instance()->RegisterLogger(
        "MANAGE", ras::logger::TRACE);
  }

  std::shared_ptr<ras::Logger> logger_;
};

} // namespace ras_manage_logger

#define __FILENAME__                                                           \
  (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)

#define MANAGE_LOG_VERBOSE                                                     \
  SLOG_TRACE(ras_manage_logger::ManageLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "
#define MANAGE_LOG_DEBUG                                                       \
  SLOG_DEBUG(ras_manage_logger::ManageLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "
#define MANAGE_LOG_INFO                                                        \
  SLOG_INFO(ras_manage_logger::ManageLogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "
#define MANAGE_LOG_WARN                                                        \
  SLOG_WARN(ras_manage_logger::ManageLogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "
#define MANAGE_LOG_ERROR                                                       \
  SLOG_ERROR(ras_manage_logger::ManageLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "
#define MANAGE_LOG_FATAL                                                       \
  SLOG_CRITICAL(ras_manage_logger::ManageLogger::GetInstance().GetLogger())              \
      << __FILENAME__ << ":" << __LINE__ << " [APP] "


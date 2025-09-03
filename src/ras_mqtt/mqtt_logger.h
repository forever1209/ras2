#include <iostream>
#include "log.h"

#include <iomanip>
#include <iostream>
#include <mutex>
#include <string.h>
#include <time.h>

namespace ras_mqtt_logger {

class MQTTLogger {
public:
  static MQTTLogger &GetInstance() {
    static MQTTLogger instance;
    return instance;
  }

  std::shared_ptr<ras::Logger> &GetLogger() { return logger_; }

private:
  MQTTLogger() {
    logger_ = ras::LoggerManager::Instance()->RegisterLogger(
        "MQTT", ras::logger::TRACE);
  }

  std::shared_ptr<ras::Logger> logger_;
};

} // namespace ras_mqtt_logger

#define __FILENAME__                                                           \
  (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)

#define MQTT_LOG_VERBOSE                                                     \
  SLOG_TRACE(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " "
#define MQTT_LOG_DEBUG                                                       \
  SLOG_DEBUG(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " "
#define MQTT_LOG_INFO                                                        \
  SLOG_INFO(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " "
#define MQTT_LOG_WARN                                                        \
  SLOG_WARN(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())                  \
      << __FILENAME__ << ":" << __LINE__ << " "
#define MQTT_LOG_ERROR                                                       \
  SLOG_ERROR(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())                 \
      << __FILENAME__ << ":" << __LINE__ << " "
#define MQTT_LOG_FATAL                                                       \
  SLOG_CRITICAL(ras_mqtt_logger::MQTTLogger::GetInstance().GetLogger())              \
      << __FILENAME__ << ":" << __LINE__ << " "


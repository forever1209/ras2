
#include <logger.h>
#include "logger_worker.h"

namespace ras
{
LoggerMessage::~LoggerMessage() {
  switch (severity_) {
    case logger::TRACE:
      logger_->Trace(message_.str());
      break;
    case logger::DEBUG:
      logger_->Debug(message_.str());
      break;
    case logger::INFO:
      logger_->Info(message_.str());
      break;
    case logger::WARN:
      logger_->Warn(message_.str());
      break;
    case logger::ERROR:
      logger_->Error(message_.str());
      break;
    case logger::CRITICAL:
      logger_->Critical(message_.str());
      break;
    default:
      break;
  }
  logger_->FlushOn(logger::ERROR);
}
} // namespace ras

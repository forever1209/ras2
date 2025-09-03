#ifndef __ras_base_logger_logger_spdlogger_h
#define __ras_base_logger_logger_spdlogger_h

#include "logger.h"

namespace spdlog {

class logger;

}  // namespace spdlog

namespace ras {

class SPDLogger : public Logger {
 public:
  inline bool IsEnable(int severity) const override {
    return (severity >= severity_);
  }

  inline void SetLevel(int severity) override;

  SPDLogger(const std::shared_ptr<spdlog::logger> logger, int severity);
  
  ~SPDLogger();

  void Trace(const std::string& msg) override;

  void Debug(const std::string& msg) override;

  void Info(const std::string& msg) override;

  void Warn(const std::string& msg) override;

  void Error(const std::string& msg) override;

  void Critical(const std::string& msg) override;

  void FlushOn(int severity) override;

 private:
  std::shared_ptr<spdlog::logger> raw_logger_;
};
}
#endif
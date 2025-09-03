#ifndef __ras_base_logger_logger_worker_h
#define __ras_base_logger_logger_worker_h
#include <stdint.h>

#include <string>
#include <atomic>
#include <memory>
#include <unordered_map>
#include <mutex>

#include "logger.h"
namespace ras
{

namespace logger {

const int TRACE = 0;
const int DEBUG = 1;
const int INFO = 2;
const int WARN = 3;
const int ERROR = 4;
const int CRITICAL = 5;
const int OFF = 6;
const int N_LEVELS = 7;

}  // namespace logger

/**
 * @brief Logger configuration.
 *
 */
struct LoggerConf {
  LoggerConf()
      : log_dir("."),
        single_log_size(4 * 1024 * 1024),
        min_log_level(logger::INFO),
        log_backup_num(3),
        log_to_stderr(false),
        ip("224.0.0.88"),
        port(8888),
        log_to_file(true),
        use_aplog(false) {}

  std::string log_dir;
  uint64_t single_log_size;  // byte.
  int32_t min_log_level;
  unsigned int log_backup_num;  // For rotating logger.
  bool log_to_stderr;
  std::string ip;
  uint16_t port;
  bool log_to_file;
  bool use_aplog;
};

class LoggerWorker {
 public:
  virtual bool Init(const std::string& module_name,
                    const LoggerConf& conf) = 0;

  virtual std::shared_ptr<Logger> CreateLogger(
      const std::string& ctx_id, int min_logger_level) = 0;

  virtual bool IsEnable(int severity) const = 0;

  virtual void SetLoggerLevel(
      const std::string& target_name, int target_level) = 0;
  
  virtual ~LoggerWorker() = default;

  virtual int GetLevelByName(const std::string& level_name) = 0;

  inline std::shared_ptr<Logger> GetDefaultLogger() const {
    return default_logger_;
  }
 
 protected:
  std::mutex mtx_;
  std::atomic<bool> inited_flag_{false};
  int min_logger_level_;
  std::shared_ptr<Logger> default_logger_;
  std::unordered_map<std::string, std::shared_ptr<Logger>> logger_pool_;
};

} // namespace ras


#endif
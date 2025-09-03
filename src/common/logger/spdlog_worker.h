#ifndef __ras_base_logger_logger_spd_worker_h
#define __ras_base_logger_logger_spd_worker_h
#include <memory>
#include <vector>

#include "logger_worker.h"

namespace spdlog {

class logger;

namespace sinks {

class sink;

}  // namespace sinks

}  // namespace spdlog

namespace ras
{

    class SPDLogWorker : public LoggerWorker {
    public:
    SPDLogWorker() = default;
    
    bool Init(const std::string& module_name,
                const LoggerConf& conf) override;

    inline bool IsEnable(int severity) const override {
        return (severity >= severity_);
    }

    void SetLoggerLevel(const std::string& target_name,
                        int target_level) override;

    int GetLevelByName(const std::string& level_name) override;
    
    ~SPDLogWorker();

    std::shared_ptr<Logger> CreateLogger(
        const std::string& ctx_id, int log_level);

    private:
    int severity_;
    std::shared_ptr<spdlog::logger> raw_logger_;
    std::vector<std::shared_ptr<spdlog::sinks::sink>> sinks_;
    // 保留用于异步日志
    // std::shared_ptr<spdlog::details::thread_pool> spdlog_thread_pool_;
    const static std::unordered_map<std::string, int> kLevelNameToVal_;
    };
} // namespace ras

#endif
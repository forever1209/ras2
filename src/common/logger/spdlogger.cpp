#include "spdlogger.h"
#include <spdlog/spdlog.h>
namespace ras
{
    SPDLogger::SPDLogger(const std::shared_ptr<spdlog::logger> logger,
                        int severity) : raw_logger_{logger} {
    severity_ = severity;
    raw_logger_->set_level(static_cast<spdlog::level::level_enum>(severity));
    }

    inline void SPDLogger::SetLevel(int severity) {
    raw_logger_->set_level(
        static_cast<spdlog::level::level_enum>(severity));
    severity_ = severity;
    }

    SPDLogger::~SPDLogger() {
    raw_logger_->flush();
    }

    void SPDLogger::Trace(const std::string& msg) {
    raw_logger_->trace(msg);
    }

    void SPDLogger::Debug(const std::string& msg) {
    raw_logger_->debug(msg);
    }

    void SPDLogger::Info(const std::string& msg) {
    raw_logger_->info(msg);
    }

    void SPDLogger::Warn(const std::string& msg) {
    raw_logger_->warn(msg);
    }

    void SPDLogger::Error(const std::string& msg) {
    raw_logger_->error(msg);
    }

    void SPDLogger::Critical(const std::string& msg) {
    raw_logger_->critical(msg);
    }

    void SPDLogger::FlushOn(int severity) {
    raw_logger_->flush_on(
        static_cast<spdlog::level::level_enum>(severity));
    }
} // namespace ras

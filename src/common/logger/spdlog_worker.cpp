#include "spdlog_worker.h"

#include <iostream>

#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>
// 保留用于异步日志
// #include <spdlog/async.h>

#include "spdlogger.h"
#include "filesys.h"
namespace ras
{
    const std::unordered_map<std::string, int> SPDLogWorker::kLevelNameToVal_ = {
        {"TRACE", logger::TRACE}, {"DEBUG", logger::DEBUG},
        {"INFO", logger::INFO},   {"WARN", logger::WARN},
        {"ERROR", logger::ERROR}, {"CRITICAL", logger::CRITICAL},
        {"OFF", logger::OFF}};

    bool SPDLogWorker::Init(const std::string& module_name,
                            const LoggerConf& conf) {
    // 保留用于异步日志
    // spdlog::init_thread_pool(4*1024, 2);
    // spdlog_thread_pool_ = spdlog::thread_pool();
    if (conf.log_to_stderr) {
        sinks_.emplace_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    }

    int writable_flag = filesys_mkdir(conf.log_dir.c_str());
    std::string log_dir = conf.log_dir + '/' + module_name + ".log";
    if (writable_flag && conf.log_to_file) {
        sinks_.emplace_back(
            std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                log_dir, conf.single_log_size, conf.log_backup_num));
    } else if (!writable_flag) {
        std::cout << "Log to file error: " << conf.log_dir.c_str() << std::endl;
    }
    min_logger_level_ = conf.min_log_level;
    inited_flag_ = true;
    default_logger_ = CreateLogger(module_name, min_logger_level_);
    return true;
    }

    std::shared_ptr<Logger> SPDLogWorker::CreateLogger(
    const std::string& ctx_id, int log_level) {
    std::lock_guard<std::mutex> lk(mtx_);
    // 保留，用于设置异步日志
    // auto raw_logger =
    //     std::make_shared<spdlog::async_logger>(
    //         spdlog::async_logger(module_name, sinks_.begin(), sinks_.end(),
    //                              spdlog_thread_pool_));
    if (!inited_flag_) {
        return nullptr;
    }
    auto raw_logger =
        std::make_shared<spdlog::logger>(
            ctx_id, sinks_.begin(), sinks_.end());
    raw_logger->set_pattern("[%Y-%m-%d %H:%M:%S.%f] %^[%-4!l]%$ [%n] %v");
    log_level = log_level < min_logger_level_ ? min_logger_level_ : log_level;
    // set logger level by env
    char* env = ::getenv((ctx_id + "_LOG_LEVEL").c_str());
    if (nullptr != env) {
        log_level = kLevelNameToVal_.at(env);
    }
    auto logger = std::make_shared<SPDLogger>(raw_logger, log_level);
    logger_pool_[ctx_id] = logger;
    return logger;
    }

    void SPDLogWorker::SetLoggerLevel(
        const std::string& target_name, int target_level) {
    if (0 == logger_pool_.count(target_name)) {
        return;
    }
    std::lock_guard<std::mutex> lk(mtx_);
    auto logger = logger_pool_.at(target_name);
    logger->SetLevel(target_level);
    }

    SPDLogWorker::~SPDLogWorker() {
    spdlog::shutdown();
    }

    int SPDLogWorker::GetLevelByName(const std::string& level_name) {
    if (0 == kLevelNameToVal_.count(level_name)) {
        return -1;
    }
    return kLevelNameToVal_.at(level_name);
    }
} // namespace ras

#ifndef __ras_base_logger_logger_manager_h
#define __ras_base_logger_logger_manager_h
#include <logger.h>

#include <netinet/in.h>
#include <stdint.h>
#include <unistd.h>

#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "logger_worker.h"
namespace ras
{
    class LoggerManager {
    public:
    LoggerManager(const LoggerManager&) = delete;

    LoggerManager(LoggerManager&&) = delete;

    LoggerManager& operator=(const LoggerManager&) = delete;

    LoggerManager& operator=(LoggerManager&&) = delete;

    ~LoggerManager();

    static LoggerManager* Instance() { return instance_; }

    void Init(const std::string& module_name, LoggerConf conf);

    std::shared_ptr<Logger> RegisterLogger(
        const std::string& module_name, int log_level);

    const std::shared_ptr<Logger> DefaultLogger() const {
        return worker_->GetDefaultLogger();
    }

    // #ifdef MOS_AP_LOG
    // void TryRotate(std::size_t msg_size);
    // #endif  // MOS_AP_LOG

    private:
    LoggerManager() : inited_flag_(false) {}

    void SetConfByEnv(LoggerConf& conf);

    void InitSocket(const std::string& ip, uint16_t port);

    void MosLogCallback();

    void HandleMessage(const char* msg);

    void SetLevelCommandHandler();

    void SetLoggerLevel(const std::string& target_name, int target_level);

    // #ifdef MOS_AP_LOG
    // std::string CalFileName(const std::string& filename, std::size_t index);
    // #endif  // MOS_AP_LOG

    class AutoRelease {
    public:
        ~AutoRelease() {
        if (instance_) {
            delete LoggerManager::instance_;
            LoggerManager::instance_ = nullptr;
        }
        }
    };

    static LoggerManager* instance_;
    static AutoRelease autorelease_;
    int min_logger_level_;
    std::recursive_mutex mtx_;
    int socket_;
    struct sockaddr_in local_addr_;
    std::thread controller_thread_;
    bool thread_on_loop_;
    std::string app_name_;
    bool inited_flag_;
    std::unique_ptr<LoggerWorker> worker_;
    };
} // namespace ras

#endif
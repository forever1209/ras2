#include "logger_manager.h"
#include "spdlog_worker.h"

#include <arpa/inet.h>
#include <sys/socket.h>

#include <filesystem>
#include <algorithm>
#include <functional>
#include <cstring>

namespace ras
{
    namespace logger {

    // env
    constexpr char* kEnvLogDir = (char*)"LOG_DIR";
    constexpr char* kEnvLogToStderr = (char*)"LOG_TO_STDERR";
    constexpr char* kEnvMcastIp = (char*)"MCAST_IP";
    constexpr char* kEnvMcastPort = (char*)"MCAST_PORT";
    constexpr char* kEnvLogToFile = (char*)"LOG_TO_FILE";

    }
    LoggerManager* LoggerManager::instance_ =
        new (std::nothrow) LoggerManager;
    LoggerManager::AutoRelease LoggerManager::autorelease_;

    void LoggerManager::Init(const std::string& module_name, LoggerConf conf) {
    std::lock_guard lk(mtx_);
    if (inited_flag_) {
        std::cout << "LoggerManager: "
                << module_name << " had been inited.\n";
        return;
    }
    app_name_ = module_name;
    SetConfByEnv(conf);
    worker_ = std::make_unique<SPDLogWorker>();
    if (!worker_->Init(module_name, conf)) {
        std::cout << "Failed to init.\n";
        std::cout << ("Failed to inite.")<<std::endl;
        return;
    }
    InitSocket(conf.ip, conf.port);
    controller_thread_ =
        std::thread(std::bind(&LoggerManager::MosLogCallback, this));
    inited_flag_ = true;
    }

    void LoggerManager::SetConfByEnv(LoggerConf& conf) {
    char* env = nullptr;
    env = ::getenv(logger::kEnvLogDir);
    if (nullptr != env) {
        conf.log_dir = env;
    }
    env = ::getenv(logger::kEnvLogToStderr);
    if (nullptr != env) {
        conf.log_to_stderr = ::atoi(env);
    }
    env = ::getenv(logger::kEnvLogToFile);
    if (nullptr != env) {
        conf.log_to_file = ::atoi(env);
    }
    env = ::getenv(logger::kEnvMcastIp);
    if (nullptr != env) {
        conf.ip = env;
    }
    env = ::getenv(logger::kEnvMcastPort);
    if (nullptr != env) {
        conf.port = ::atoi(env);
    }
    }

    void LoggerManager::InitSocket(const std::string& ip, uint16_t port) {
    socket_ = socket(AF_INET, SOCK_DGRAM, 0);

    memset(&local_addr_, 0, sizeof(local_addr_));
    local_addr_.sin_family = AF_INET;
    local_addr_.sin_addr.s_addr = htonl(INADDR_ANY);
    local_addr_.sin_port = htons(port);
    bind(socket_, (struct sockaddr*)&local_addr_, sizeof(local_addr_));

    // Set loopback license
    int loop = 1;
    setsockopt(socket_, IPPROTO_IP, IP_MULTICAST_LOOP, &loop, sizeof(loop));

    struct ip_mreq mreq;  // Join a broadcast group
    memset(&mreq, 0, sizeof(mreq));
    mreq.imr_multiaddr.s_addr = inet_addr(ip.c_str());  // broadcast addr
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);      // default
    setsockopt(socket_, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq));
    }

    void LoggerManager::MosLogCallback() {
    thread_on_loop_ = true;
    socklen_t addr_len = sizeof(local_addr_);
    char buffer[4096] = {0};

    while (thread_on_loop_) {
        memset(buffer, 0, 4096);
        int n = recvfrom(socket_, buffer, 4096, 0, (struct sockaddr*)&local_addr_, &addr_len);
        if (-1 == n) {
        std::cout << "Recv message error: " << strerror(errno) << std::endl;
        continue;
        }
        HandleMessage(buffer);
    }
    }

    void LoggerManager::HandleMessage(const char* msg) {
    const std::string command(msg);
    if ("setlevel" == command) {
        SetLevelCommandHandler();
    }
    }

    void LoggerManager::SetLevelCommandHandler() {
    socklen_t addr_len = sizeof(local_addr_);
    char buffer[4096] = {0};

    memset(buffer, 0, 4096);
    recvfrom(socket_, buffer, 4096, 0, (struct sockaddr*)&local_addr_, &addr_len);

    std::string setlevel_arg(buffer);
    size_t pos = setlevel_arg.find('.');
    if (pos == setlevel_arg.npos) {
        std::cout << "Invalid argument" << std::endl;
        return;
    }

    std::string appid(setlevel_arg.substr(0, pos));
    if (app_name_ != appid) {
        return;
    }

    size_t pos2 = setlevel_arg.rfind('=');
    if (pos2 == setlevel_arg.npos) {
        std::cout << "Invalid argument" << std::endl;
        return;
    }

    std::string ctxid(setlevel_arg.substr(pos + 1, pos2 - pos - 1));
    std::string logger_level_str(setlevel_arg.substr(pos2 + 1, setlevel_arg.size() - pos2 - 1));
    transform(logger_level_str.begin(), logger_level_str.end(), logger_level_str.begin(), ::toupper);
    if (-1 == worker_->GetLevelByName(logger_level_str)) {
        std::cout << "Invalid level: " << logger_level_str.c_str() << std::endl;
        return;
    }

    SetLoggerLevel(ctxid, worker_->GetLevelByName(logger_level_str));
    }

    std::shared_ptr<Logger> LoggerManager::RegisterLogger(
        const std::string& module_name, int log_level) {
    return worker_->CreateLogger(module_name, log_level);
    }

    void LoggerManager::SetLoggerLevel(
        const std::string& target_name, int target_level) {
    worker_->SetLoggerLevel(target_name, target_level);
    }

    LoggerManager::~LoggerManager() {
    if (inited_flag_) {
        shutdown(socket_, SHUT_RDWR);
        thread_on_loop_ = false;
        controller_thread_.join();
    }
    inited_flag_ = false;
    }
} // namespace ras

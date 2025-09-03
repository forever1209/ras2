// config_loader.hpp
#ifndef CONFIG_LOADER_HPP
#define CONFIG_LOADER_HPP

#include <iostream>
#include <yaml-cpp/yaml.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include "common_def.h"

class ConfigLoader {
public:
    // 获取单例实例（线程安全）
    static ConfigLoader& getInstance() {
        static ConfigLoader instance;
        return instance;
    }

    // 删除拷贝构造函数和赋值运算符
    ConfigLoader(const ConfigLoader&) = delete;
    ConfigLoader& operator=(const ConfigLoader&) = delete;

    // 唯一公开接口 - 获取所有设置参数（自动加载所有必要配置）
    const SettingParams& getSettingParams() {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        // 如果已经加载过，直接返回
        if (m_settings_loaded) {
            return setting_params;
        }

        // 1. 先加载环境配置
        if (!loadConfigInternal()) {
            throw std::runtime_error("Failed to load environment config");
        }

        // 2. 加载设置参数
        if (!loadSettingsInternal()) {
            throw std::runtime_error("Failed to load settings");
        }

        return setting_params;
    }

private:
    // 私有构造函数
    ConfigLoader() = default;

    // 内部加载环境配置
    bool loadConfigInternal() {
        if (m_env_loaded) {
            return true;
        }

        std::string appPath = getExeRunPath();
        std::string configPath = appPath + "/config/env.yaml";

        const char* ras_env_var = std::getenv("RAS_ENV_PATH");
        if (ras_env_var != nullptr) {
            configPath = ras_env_var;
            // 保存配置文件所在目录
            size_t last_slash = configPath.find_last_of('/');
            if (last_slash != std::string::npos) {
                m_configDir = configPath.substr(0, last_slash);
            } else {
                m_configDir = ".";
            }
        } else {
            m_configDir = appPath + "/config";
        }


        bool success = loadEnv(configPath, m_env);
        if (success) {
            m_env_loaded = true;
        }
        return success;
    }

    // 内部加载设置参数
    bool loadSettingsInternal() {
        if (m_settings_loaded) {
            return true;
        }

        if (!m_env_loaded && !loadConfigInternal()) {
            return false;
        }

        std::string settingsPath = m_configDir + 
                                 ((m_env == "staging") ? "/staging-settings.yaml" : "/settings.yaml");
        
        try {
            YAML::Node node = YAML::LoadFile(settingsPath);
            
            // 解析 cockpit 配置
            if (node["cockpit"]) {
                setting_params.cockpit_config.cockpit_id = node["cockpit"]["id"].as<std::string>();
                setting_params.cockpit_config.cockpid_version = node["cockpit"]["version"].as<std::string>();
            }
            
            // 解析 RTC 配置
            if (node["mach_rtc"]) {
                setting_params.rtc_config.server_path = node["mach_rtc"]["server_path"].as<std::string>();
                setting_params.rtc_config.decode_type = node["mach_rtc"]["decode_type"].as<int>();
                setting_params.rtc_config.fps_to_log = node["mach_rtc"]["fps_to_log"].as<bool>();
            }

            // 解析url
            if (node["urls"]) {
                setting_params.url_config.dashboard = node["urls"]["dashboard"].as<std::string>();
            }
            
            m_settings_loaded = true;
            return true;
            
        } catch (const YAML::Exception& e) {
            std::cerr << "YAML Error in settings: " << e.what() << std::endl;
            return false;
        }
    }

    // 获取可执行文件运行路径
    std::string getExeRunPath() const {
        char *p = NULL;
        const int len = 1024;
        char l_pExecutionPath[len];
        memset(l_pExecutionPath, 0, len);
        int n = readlink("/proc/self/exe", l_pExecutionPath, len);
        if (NULL != (p = strrchr(l_pExecutionPath,'/'))) {
            *p = '\0';
        }
        return l_pExecutionPath;
    }

    // 加载环境配置
    bool loadEnv(const std::string& env_path, std::string& env) {
        env = "";
        try {
            YAML::Node node = YAML::LoadFile(env_path);
            env = node["env"].as<std::string>();
        } catch (const YAML::Exception& e) {
            std::cerr << "YAML Error: " << e.what() << std::endl;
            return false;
        }
        return true;
    }

    std::string m_env;
    std::string m_configDir;
    SettingParams setting_params;
    bool m_env_loaded = false;
    bool m_settings_loaded = false;
    std::mutex m_mutex;
};
inline SettingParams getSettingParams() {
    return ConfigLoader::getInstance().getSettingParams();
}

#endif // CONFIG_LOADER_HPP

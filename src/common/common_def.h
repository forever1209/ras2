#ifndef __MACH_RAS_COMMON_DEFINE__H
#define __MACH_RAS_COMMON_DEFINE__H
#include <iostream>
#include <chrono>
#include <string>
#include <map>
#include "g29.h"

struct SettingParams
{
    struct rasCockpit
    {
        std::string cockpit_id;
        std::string cockpid_version;
    };

    struct machRtc
    {
        std::string server_path;
        int decode_type; //0 soft 1 hard
        bool fps_to_log;
    };
    
    struct rasUrls
    {
        std::string dashboard;

    };
    rasCockpit cockpit_config;
    machRtc rtc_config;
    rasUrls url_config;
};

struct RasMqttInfo
{
    bool response_code;
    std::string client_id;
    std::string server_url;
    std::string username;
    std::string password;
    RasMqttInfo()
    {
        response_code = false;
        client_id = "";
        server_url  = "";
        username  = "";
        password  = "";
    }
};
enum GearType
{
    Neutral = 0,  // 
    Drive = 1,    // 
    Reverse = 2,  // 
    Park = 6      //
};

struct VehicleInfo {
    // 基础信息
    std::string vehicle_id;
    int64_t timestamp;
    int32_t mode;
    
    // 位置与运动
    double longitude;
    double latitude;
    double speed;
    
    // 操控状态
    int32_t gear;
    int32_t handbrake;
    float steer_wheel;
    float accelerator_pedal;
    float brake_pedal;
    float clutch_pedal;
    
    // 部件状态
    std::map<std::string, int32_t> door_status;   // "front_left", "rear_right"...
    std::map<std::string, int32_t> window_status;
    std::map<std::string, int32_t> lights_status; // "headlight", "brake_light"...
    
    // 网络与传感器
    int32_t rssi;
    int32_t rsrp;
    int32_t sensor_status;
    std::string sensor_description;
    int32_t lidar_status;
    std::string lidar_description;
    int32_t chassis_status;
    std::string chassis_description;
    int32_t camera_status;
    std::string camera_description;

    // 构造函数（初始化默认值）
    VehicleInfo() :
        vehicle_id(""),
        timestamp(std::chrono::duration_cast<std::chrono::milliseconds>(
                 std::chrono::system_clock::now().time_since_epoch()).count()),
        mode(0),
        longitude(0.0),
        latitude(0.0),
        speed(0.0),
        gear(0),
        handbrake(0),
        steer_wheel(0.0f),
        accelerator_pedal(0.0f),
        brake_pedal(0.0f),
        clutch_pedal(0.0f),
        rssi(0),
        rsrp(0),
        sensor_status(0),
        lidar_status(0),
        chassis_status(0),
        camera_status(0) {}

    // 赋值接口
    void setBasicInfo(const std::string& id, int32_t m, int64_t ts) {
        vehicle_id = id;
        mode = m;
        timestamp = ts;
    }

    void setPosition(double lon, double lat, double spd) {
        longitude = lon;
        latitude = lat;
        speed = spd;
    }

    void setControls(int32_t g, int32_t hb, float sw, float acc, float brk, float clt) {
        gear = g;
        handbrake = hb;
        steer_wheel = sw;
        accelerator_pedal = acc;
        brake_pedal = brk;
        clutch_pedal = clt;
    }

    // 输出接口
    void printInfo() const {
        std::cout << "===== Vehicle Status =====" << std::endl;
        std::cout << "ID: " << vehicle_id << std::endl;
        std::cout << "Timestamp: " << timestamp << " ms" << std::endl;
        std::cout << "Mode: " << (mode == 0 ? "Autonomous" : "Remote") << std::endl;
        std::cout << "Position: (" << longitude << ", " << latitude << ")" << std::endl;
        std::cout << "Speed: " << speed << " km/h" << std::endl;
        std::cout << "Gear: " << gear << " | Handbrake: " << handbrake << std::endl;
        std::cout << "Controls [Steer|Acc|Brake|Clutch]: " 
                  << steer_wheel << " | " << accelerator_pedal << " | "
                  << brake_pedal << " | " << clutch_pedal << std::endl;
        
        // 打印车门状态
        std::cout << "Doors: ";
        for (const auto& [name, state] : door_status) {
            std::cout << name << "=" << (state ? "Open" : "Closed") << " ";
        }
        std::cout << std::endl;

        // 打印传感器状态
        std::cout << "Sensors: " 
                 << "Lidar=" << (lidar_status ? "Fault" : "OK")
                 << " | Camera=" << (camera_status ? "Fault" : "OK")
                 << " | Chassis=" << (chassis_status ? "Fault" : "OK") << std::endl;
        if (!sensor_description.empty()) {
            std::cout << "Sensor Error: " << sensor_description << std::endl;
        }
        std::cout << "RSSI: " << rssi << " | RSRP: " << rsrp << std::endl;
        std::cout << "==========================" << std::endl;
    }
};

namespace g29report
{
    // 总体报告（包含事件和状态）
    struct Report {
        std::list<logitechg29::Event> events;
        logitechg29::State state;
    };
}
const std::string cockpit_heart_topic = "/ras/notify/cockpit/heartbeat/";
const std::string cockpit_offline_topic = "/ras/notify/cockpit/offline/";
const std::string cockpit_login_reqest_topic = "/ras/request/cockpit/login/";
const std::string cockpit_login_response_topic = "/ras/response/dispatch/login/";
const std::string cockpit_logout_request_topic = "/ras/request/cockpit/logout/";
const std::string cockpit_logout_response_topic = "/ras/response/dispatch/logout/";
const std::string cockpit_request_task_topic = "/ras/request/cockpit/request_task/";
const std::string cockpit_response_task_topic = "/ras/response/dispatch/request_task/";

const std::string vehicle_requrst_dispatch_task_topic = "/ras/request/dispatch/task/";
const std::string vehicle_response_dispatch_task_topic = "/ras/response/cockpit/task/";
const std::string cockpit_request_supervise_topic = "/ras/request/cockpit/supervise/";
const std::string cockpit_response_dispatch_supervise_topic = "/ras/response/dispatch/supervise/" ;
const std::string cockpit_request_takeover_topic = "/ras/request/cockpit/takeover/";
const std::string cockpit_response_takeover_topic = "/ras/response/dispatch/takeover/";

const std::string cockpit_request_control_vehicle_topic = "/ras/request/cockpit/vehicle_control/";
const std::string cockpit_response_control_vehicle_topic = "/ras/response/dispatch/vehicle_control/";
//实际控车topic
const std::string cockpit_request_control_topic = "/ras/request/cockpit/control/";
const std::string cockpit_response_control_topic = "/ras/response/vehicle/control/";

const std::string vehicle_notify_status_topic =  "/ras/notify/vehicle/status/";

const std::string vehicle_dealy_ping_topic = "/ras/request/cockpit/ping/";
const std::string vehicle_dealy_pong_topic = "/ras/response/vehicle/pong/";

// Q_DECLARE_METATYPE(FrameData)
#endif //__MACH_RAS_COMMON_DEFINE__H
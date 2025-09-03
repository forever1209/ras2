#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QTimer>
#include <QByteArray>

#include "manager.h"
#include "settings.hpp"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include "ras_proto/ras.pb.h"
#include "g29.h"
namespace ras
{
namespace time
{
// Timer
template <typename DurationRepT, typename DurationT, typename CallbackT>
std::shared_ptr<GenericTimer> CreateTimer(std::chrono::duration<DurationRepT, DurationT> period, CallbackT callback) {
  return InternalCreateGenericTimer(period, callback);
}

template <typename CallbackT>
std::shared_ptr<GenericTimer> CreateTimer(Duration period, CallbackT callback) {
  return InternalCreateGenericTimer(period, callback);
}

template <typename DurationRepT, typename DurationT, typename CallbackT>
std::shared_ptr<WallTimer> CreateWallTimer(std::chrono::duration<DurationRepT, DurationT> period,
                                           CallbackT callback) {
  return InternalCreateWallTimer(period, callback);
}

template <typename CallbackT>
std::shared_ptr<WallTimer> CreateWallTimer(Duration period, CallbackT callback) {
  return InternalCreateWallTimer(period, callback);
}
} // namespace time

} // namespace ras

MachRasManage::MachRasManage(const std::string &config_path,QObject *parent) : QObject(parent)
{
    MANAGE_LOG_INFO<<"Ras manager init ";
}

MachRasManage::~MachRasManage()
{
    MANAGE_LOG_INFO<<"Ras manager release begin";
    StopAll();
    MANAGE_LOG_INFO<<"Ras manager release end";

}

bool MachRasManage::InitAll()
{
    bool mqtt_inited = InitMachMqtt();
    if(!mqtt_inited)
    {
        MANAGE_LOG_ERROR <<"mqtt connect failed";
        return false;
    }

    bool timer_inited = InitTimer();
    MANAGE_LOG_INFO<<" timer init res " << timer_inited ;
    if(timer_inited == false)
    {
        MANAGE_LOG_ERROR <<"timer_inited failed";
        return false;
    }
    bool g29_inited = InitG29Device();
    if(!g29_inited)
    {
        MANAGE_LOG_ERROR <<"g29 device init failed";
    }

    mach_ras_bridge_ = std::make_shared<Bridge>();

    mach_video_manager_ = std::make_shared<VideoManage>();

    InitConnect();
    return true;

}



void MachRasManage::StartLoop()
{
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        MANAGE_LOG_ERROR <<" Loop already running";
        return ;
    }
    stop_requested_.store(false);
    //only test use
        {
            // emit signalOpenRtc("" , "2d42049e-4c28-4128-939b-4deeaace06e1" , "6bfa4d989c5ca237e500a9ce101432e7" ,"LJUBMSA18RK007102");
        }
    loop_thread_ = std::thread([this]() {
        MANAGE_LOG_INFO<< " Loop thread started";
        while (!stop_requested_.load()) {
            try {
                auto current_time = ras::GetSystemNowInSec() * 1000;
                DealG29Data();
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait_for(lock, std::chrono::milliseconds(20), [this] {
                    return stop_requested_.load();
                });
            }
            catch (const std::exception& e) {
                MANAGE_LOG_ERROR << " Exception in loop: " << e.what();
            }
        }
        running_.store(false);
        MANAGE_LOG_INFO << " Loop thread exiting";
    });

}


Bridge *MachRasManage::GetRasBridge()
{
    if(mach_ras_bridge_ != nullptr)
    {
        return mach_ras_bridge_.get();
    }
    return nullptr;
}

VideoManage *MachRasManage::GetVideoManager()
{
    if(mach_video_manager_!=nullptr)
    {
        return mach_video_manager_.get();
    }
    return nullptr;
}

bool MachRasManage::InitTimer()
{
    cockpit_heart_timer_ = CreateWallTimer(
            std::chrono::milliseconds(1000), 
            std::bind(&MachRasManage::HeartReport, this));

    if(cockpit_heart_timer_ == nullptr)
    {
        return false;
    }

    cockpit_ping_timer_ = CreateWallTimer(
            std::chrono::milliseconds(1000), 
            std::bind(&MachRasManage::MsgToVehicleDealy, this));

    if(cockpit_ping_timer_ == nullptr)
    {
        return false;
    }
    return true;

}

void MachRasManage::InitConnect()
{
    if(mach_ras_bridge_ != nullptr && mach_video_manager_ != nullptr)
    {
        auto bridge = mach_ras_bridge_.get();
        auto video = mach_video_manager_.get();
        connect(bridge, &Bridge::signalUserLogin, this, &MachRasManage::SlotClintLogin);
        connect(bridge, &Bridge::signalUserLogout, this, &MachRasManage::SlotClintLogout);
        connect(bridge, &Bridge::signalRequestTask, this, &MachRasManage::SlotRequestTask);
        connect(bridge, &Bridge::signalDealTask,    this, &MachRasManage::SlotDealTask);
        connect(bridge, &Bridge::signalControlVehicle, this, &MachRasManage::SlotControlVehicle);
        connect(bridge, &Bridge::signalCancelTakeOver, this, &MachRasManage::SlotCancelTakeOver);

        connect(this, &MachRasManage::signalLoginResponseCode,  bridge, &Bridge::signalLoginResponseCode);
        connect(this, &MachRasManage::signalLogoutResponseCode, bridge, &Bridge::signalLogoutResponseCode);
        connect(this, &MachRasManage::signalTaskResponseCode,   bridge, &Bridge::signalTaskResponseCode);
        connect(this, &MachRasManage::signalDispatchTaskInfo,   bridge, &Bridge::signalDispatchTaskInfo);
        connect(this, &MachRasManage::signalControlVehicleResponseCode, bridge, &Bridge::signalControlVehicleResponseCode);
        connect(this, &MachRasManage::signalCancelTakeoverResponseCode, bridge, &Bridge::signalCancelTakeoverResponseCode);

        connect(this, &MachRasManage::signalVehicleHeart, bridge, &Bridge::signalVehicleHeart);
        connect(this, &MachRasManage::signalControlDelay, bridge, &Bridge::signalControlDelay);
        connect(this, &MachRasManage::signalCheckDriveMode, bridge, &Bridge::signalCheckDriveMode);
        connect(video, &VideoManage::signalVideoInfo, bridge, &Bridge::signalVideoInfo);

        connect(this, &MachRasManage::signalUpdateVehicleInfo, bridge, &Bridge::signalUpdateVehicleInfo);
        connect(this, &MachRasManage::signalOpenRtc, video, &VideoManage::SlotOpenRtc, Qt::QueuedConnection);
        connect(this, &MachRasManage::signalCloseRtc, video, &VideoManage::SlotCloseRtc);
    }

}

bool MachRasManage::InitMachMqtt()
{
    auto setting_params = getSettingParams();
    RasMqttInfo mqtt_info;// = RasMqttInfo//QtGetMqttInfo(setting_params.cockpit_config.cockpit_id);
    MANAGE_LOG_INFO<< "mqtt_info username is "<<mqtt_info.username;
    //临时配置
    if(!mqtt_info.response_code)
    {
        mqtt_info.response_code = true;
        mqtt_info.client_id = "";
        mqtt_info.password = "";
        mqtt_info.server_url = "";
        mqtt_info.username = "";
    }
    if( mqtt_info.response_code && mach_mqtt_prt_ == nullptr)
    {
        mach_mqtt_prt_ = std::make_shared<RasMqttClient>(mqtt_info.server_url,mqtt_info.client_id,mqtt_info.username,mqtt_info.password);
        bool l_bConnect = mach_mqtt_prt_->connect();
        return l_bConnect;
    }
    return false;
}


bool MachRasManage::InitG29Device()
{
    int res = logitechg29::G29::init();
    if(res == 0)
    {
        return logitechg29::G29::is_connected();
    }
    return false;
}

void MachRasManage::StopAll()
{
    CockpitOffline();
    if(logitechg29::G29::is_connected())
    {
        logitechg29::G29::destroy();
    }
    if(mach_mqtt_prt_)
    {
        mach_mqtt_prt_->disconnect();
    }
    
    stop_requested_.store(true);
    cv_.notify_all();
    if (loop_thread_.joinable()) {
        loop_thread_.join();
    }
}



RasMqttInfo MachRasManage::QtGetMqttInfo(const std::string &cockpit_id)
{
    RasMqttInfo info;

    QNetworkAccessManager manager;
    QEventLoop loop;
    QTimer timer;

    QString url = QString("https://ras-cloud-platform.mcd.megvii-inc.com/ras/broker/allocate?device_id=%1&device_type=1")
                      .arg(QString::fromStdString(cockpit_id));

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // 忽略 SSL 验证（测试用）
    QSslConfiguration sslConfig = QSslConfiguration::defaultConfiguration();
    sslConfig.setPeerVerifyMode(QSslSocket::VerifyNone);
    sslConfig.setProtocol(QSsl::TlsV1_2OrLater);
    request.setSslConfiguration(sslConfig);

    // 超时定时器（类似 curl timeout）
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, [&]() {
        MANAGE_LOG_ERROR << "Request timeout";
        loop.quit();
    });

    // GET 请求
    QNetworkReply* reply = manager.get(request);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    // 启动超时
    timer.start(5000); // 5秒超时
    loop.exec(); // 阻塞等待

    if (!timer.isActive()) {
        // 超时退出
        reply->abort();
        reply->deleteLater();
        return info;
    }
    timer.stop();

    // 网络错误
    if (reply->error() != QNetworkReply::NoError) {
        MANAGE_LOG_ERROR << "Qt HTTP error: " << qtToStdString(reply->errorString()) ;
        reply->deleteLater();
        return info;
    }

    // 获取响应数据
    QByteArray responseData = reply->readAll();
    reply->deleteLater();

    try {
        // 用 nlohmann::json 解析
        auto j = nlohmann::json::parse(qtToStdString(responseData));

        if (!j.contains("data") || !j["data"].is_object()) {
            throw std::runtime_error("Missing 'data' object in response");
        }
        const auto& data = j["data"];

        info.client_id = data.value("client_id", "");
        info.server_url = data.value("server_url", "");
        info.username = data.value("username", "");
        info.password = data.value("password", "");
        info.response_code = true;

        if (info.server_url.empty()) {
            throw std::runtime_error("Required field 'server_url' is missing in 'data'");
        }

    } catch (const nlohmann::json::exception& e) {
        MANAGE_LOG_ERROR << "JSON parse error: " << e.what()
                  << "\nInput JSON:\n" << qtToStdString(responseData) ;
    } catch (const std::exception& e) {
        MANAGE_LOG_ERROR << "Error: " << e.what() ;
    }

    return info;
}

void MachRasManage::HeartReport()
{
    auto setting_params = getSettingParams();
    std::string topic = cockpit_heart_topic +  setting_params.cockpit_config.cockpit_id;
    if(mach_mqtt_prt_)
    {
        ras::RasNotifyCockpitHeartbeatStruct heart_info;
        heart_info.set_cockpit_id(setting_params.cockpit_config.cockpit_id);
        auto current_time = ras::GetSystemNowInSec() * 1000;
        heart_info.set_timestamp(current_time);
        std::string payload;
        if (!heart_info.SerializeToString(&payload)) {
            MANAGE_LOG_ERROR << " Failed to serialize heartbeat message" ;
            return ;
        }
        mach_mqtt_prt_->publish(topic,payload,2);

    }
}

void MachRasManage::CockpitOffline()
{
    //下线前确保mqtt的指针依然存在
    if(mach_mqtt_prt_)
    {
        auto setting_params = getSettingParams();
        auto cockpit_id = setting_params.cockpit_config.cockpit_id;
        auto current_time = ras::GetSystemNowInSec() * 1000;
        std::string off_topic = cockpit_offline_topic + cockpit_id;
        ras::RasNotifyCockpitOfflineStruct offline_info;
        offline_info.set_cockpit_id(cockpit_id);
        offline_info.set_reason(0);
        offline_info.set_timestamp(current_time);
        std::string payload;
        if (!offline_info.SerializeToString(&payload)) {
            MANAGE_LOG_ERROR << " Failed to serialize RasNotifyCockpitOfflineStruct message" ;
            return ;
        }
        MANAGE_LOG_INFO << "=========舱端正常下线通知=======";
        mach_mqtt_prt_->publish(off_topic,payload,2);
    }
}

bool is_state_equal(const logitechg29::State& a, const logitechg29::State& b) {
    return a.wheel == b.wheel &&
           a.accelerator == b.accelerator &&
           a.brake == b.brake &&
           a.gear == b.gear;
}

void MachRasManage::DealG29Data()
{
    g29report::Report g29_report_info;
    static logitechg29::State last_state{};
    static bool has_last_state = false;

    bool has_data = false;

    // ------------------- 事件处理 -------------------
    if (logitechg29::G29::has_event())
    {
        has_data = true;
        auto g29_events = logitechg29::G29::get_events();
        g29_report_info.events = g29_events;

        for (auto &event : g29_events)
        {
            if ((int)event.type() != logitechg29::State::KeyDown &&
                (int)event.type() != logitechg29::State::KeyUp)
            {
                continue;
            }

            auto event_type = (int)event.type();
            auto event_key = event.key();

            if (event_key == logitechg29::Key::L1 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "turn left key down" ;
            if (event_key == logitechg29::Key::R1 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "turn right key down" ;
            if (event_key == logitechg29::Key::L2 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "OPEN vehicle light" ;
            if (event_key == logitechg29::Key::L3 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "toggle_hazard" ;
            if (event_key == logitechg29::Key::DpadUp && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "DpadUp" ;
            if (event_key == logitechg29::Key::DpadDown && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "DpadDown" ;
            if (event_key == logitechg29::Key::DpadLeft && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "DpadLeft" ;
            if (event_key == logitechg29::Key::DpadRight && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "DpadRight" ;
            if (event_key == logitechg29::Key::R2 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "horn open" ;
            if (event_key == logitechg29::Key::R3 && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "epb open" ;
            if (event_key == logitechg29::Key::RotaryCenter && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "check control status" ;
            if (event_key == logitechg29::Key::X && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "vehicle lock" ;
            if (event_key == logitechg29::Key::Triangle && event_type == logitechg29::State::KeyDown)
                MANAGE_LOG_DEBUG << "Folding rearview mirror" ;
        }
    }

    // ------------------- 状态处理（带历史保存） -------------------
    logitechg29::State effective_state; // 实际用的状态

    if (logitechg29::G29::has_state())
    {
        auto states = logitechg29::G29::get_state();

        // 如果有新状态且和上一次不一样，更新 last_state
        if (!has_last_state || !is_state_equal(states, last_state)) {
            last_state = states;
            has_last_state = true;
        }

        effective_state = last_state;
        has_data = true;
    }
    else
    {
        // 没有新状态，用上一次的
        if (has_last_state) {
            effective_state = last_state;
            has_data = true;
        } else {
            has_data = false; // 没有任何数据
        }
    }

    if (has_data)
    {
        // 保存到 report
        g29_report_info.state = effective_state;

        auto wheel = effective_state.wheel * 200 - 100;
        auto accelerator = effective_state.accelerator * 100;
        auto brake = effective_state.brake * 100;

        auto gear = GearType::Neutral;
        switch (effective_state.gear) {
            case 0: gear = GearType::Neutral; break;
            case 1: gear = GearType::Drive;   break;
            case 2: gear = GearType::Reverse; break;
            case 6: gear = GearType::Park;    break;
            default: gear = GearType::Neutral; break;
        }
        // ------------------- 新增逻辑：仅在档位切换时发信号 -------------------
        static GearType last_gear = GearType::Neutral;  // 记住上一次档位
        if (gear != last_gear) {
            if (gear == GearType::Drive) {
                emit signalCheckDriveMode(0);
                MANAGE_LOG_DEBUG << "前进挡,切换正常视图";
            } else if (gear == GearType::Reverse) {
                emit signalCheckDriveMode(1);
                MANAGE_LOG_DEBUG << "倒挡，切换倒车视图";
            }
            last_gear = gear; // 更新上一次档位
        }
        MANAGE_LOG_DEBUG << "\n===== G29 状态报告 =====";
        MANAGE_LOG_DEBUG << std::fixed << std::setprecision(2);
        MANAGE_LOG_DEBUG << "方向盘位置: " << std::setw(6) << wheel << " (范围: -100 到 100)\n";
        MANAGE_LOG_DEBUG << "油门踏板:   " << std::setw(6) << accelerator << "%\n";
        MANAGE_LOG_DEBUG << "刹车踏板:   " << std::setw(6) << brake << "%\n";
        MANAGE_LOG_DEBUG << "当前档位:   ";
        switch (gear) {
            case GearType::Neutral: MANAGE_LOG_DEBUG << "空挡"; break;
            case GearType::Drive:   MANAGE_LOG_DEBUG << "前进挡"; break;
            case GearType::Reverse: MANAGE_LOG_DEBUG << "倒挡"; break;
            case GearType::Park:    MANAGE_LOG_DEBUG << "停车挡"; break;
            default:                MANAGE_LOG_DEBUG << "未知档位"; break;
        }
        MANAGE_LOG_DEBUG << "========================";

        // 发布
        PublishG29Info(g29_report_info);
    }
}
void MachRasManage::ClearCurrentTaskInfo()
{
    current_vehicle_id = "";
    current_user_id = "";
    current_token_id = "";
    current_task_id = "";
    current_control_token = "";
    current_task_sequence = 0;
}
void MachRasManage::RequestSupervise()
{
    auto setting_params = getSettingParams();
    auto cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto request_topic = cockpit_request_supervise_topic + cockpit_id;
    auto response_topic = cockpit_response_dispatch_supervise_topic + cockpit_id;
    auto user_id = current_user_id;
    auto vehicle_id = current_vehicle_id;
    auto task_id = current_task_id;
    auto token_id = current_token_id;
    int operation_type = 0;
    static int sequence = 0;
    auto current_time = ras::GetSystemNowInSec() * 1000;

    ras::RasRequestCockpitSuperviseStruct supervise_request;
    supervise_request.set_user_id(user_id);
    supervise_request.set_cockpit_id(cockpit_id);
    supervise_request.set_vehicle_id(vehicle_id);
    supervise_request.set_task_id(task_id);
    supervise_request.set_token_id(token_id);
    supervise_request.set_operation_type(operation_type);
    supervise_request.set_sequence(sequence);
    supervise_request.set_timestamp(current_time);
    std::string payload;
    if (!supervise_request.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitSuperviseStruct message" ;
        return ;
    }
    mach_mqtt_prt_->publish(request_topic,payload,2);

    mach_mqtt_prt_->setMessageCallback(response_topic ,[ this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchSuperviseStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseDispatchSuperviseStruct message from topic: " << topic ;
        return;
    }
        auto response_code = recv_info.code();
        auto user_id = recv_info.user_id();
        auto server_url = recv_info.server_url();
        auto app_id = recv_info.app_id();
        auto app_key = recv_info.app_key();
        auto vehicle_id = recv_info.vehicle_id();
        auto operation_type = recv_info.operation_type();
        //TODO: ADD operation_type
        // int operation_type = 0;
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchSuperviseStruct from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  response_code:  " << response_code ;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        MANAGE_LOG_DEBUG << "  app_id:  " << recv_info.app_id() ;
        MANAGE_LOG_DEBUG << "  vehicle_id:  " << recv_info.vehicle_id() ;
        if(response_code == 0)
        {
            //请求接管，接收车身状态信息，上报给前端解析
            InitReceiveVehicleInfo(vehicle_id);
            //请求监管车辆，接收视频流
            emit signalOpenRtc(QString::fromStdString(server_url),QString::fromStdString(app_id),QString::fromStdString(app_key) , QString::fromStdString(vehicle_id));
        }

    });
    mach_mqtt_prt_->subscribe(response_topic, 2);

}
void MachRasManage::RequestTakeOver(const std::string &user_id,const std::string &vehicle_id,const std::string &task_id,
            const std::string &token_id,const int &operation_type,const int &sequence ,const uint64_t &timestamp)
{
    ras::RasRequestCockpitTakeoverStruct take_over_info;
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto request_topic  = cockpit_request_takeover_topic + str_cockpit_id;
    auto response_topic = cockpit_response_takeover_topic + str_cockpit_id;
    take_over_info.set_user_id(user_id);
    take_over_info.set_cockpit_id(str_cockpit_id);
    take_over_info.set_vehicle_id(vehicle_id);
    take_over_info.set_task_id(task_id);
    take_over_info.set_token_id(token_id);
    take_over_info.set_operation_type(operation_type);
    take_over_info.set_sequence(sequence);
    take_over_info.set_timestamp(timestamp);
    std::string payload;
    if (!take_over_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitTakeoverStruct message" ;
        return ;
    }
    mach_mqtt_prt_->publish(request_topic,payload,2);

    // 等待回复消息
    mach_mqtt_prt_->setMessageCallback(response_topic , [request_sequence = sequence,  this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchTakeoverStruct1 recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseDispatchTakeoverStruct1 message from topic: " << topic ;
        return;
    }
        auto cockpit_id = recv_info.cockpit_id();
        auto server_url = recv_info.server_url();
        auto app_id = recv_info.app_id();
        auto app_key = recv_info.app_key();
        auto response_code = recv_info.code();
        auto user_id = recv_info.user_id();
        auto task_id = recv_info.task_id();
        auto vehicle_id = recv_info.vehicle_id();
        auto operation_type = recv_info.operation_type();
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchTakeoverStruct1 from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  response_code:  " << response_code ;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        MANAGE_LOG_DEBUG << "  operation_type:  " << operation_type ;
        //开始接管
        if(response_code == 0 && operation_type == 0)
        {
            //请求接管，接收车身状态信息，上报给前端解析
            InitReceiveVehicleInfo(vehicle_id);
            //请求接管，接收视频流
            emit signalOpenRtc(QString::fromStdString(server_url),QString::fromStdString(app_id),QString::fromStdString(app_key) , QString::fromStdString(vehicle_id));
        }
        //停止接管
        if(response_code == 0 && operation_type == 1)
        {
            //给前端响应
            emit signalCancelTakeoverResponseCode(response_code , QString::fromStdString(vehicle_id) , QString::fromStdString(task_id) ,
            QString::fromStdString(user_id) , operation_type);
            //停止视频流
            emit signalCloseRtc();
        }
    });
    mach_mqtt_prt_->subscribe(response_topic, 2);
}

void MachRasManage::PublishG29Info(g29report::Report report_info)
{
    if (!begin_control_.load(std::memory_order_acquire))
    {
        MANAGE_LOG_DEBUG <<" begin_control_ is false";
        return;
    }
    // 增加开始控车的标志
    if(current_control_token.empty())
    {
        MANAGE_LOG_ERROR<< "current_control_token is empty";
        return;
        // current_vehicle_id  = "LJUBMSA18RK007102";
    }

    static uint64_t sequence = 0;
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto control_request_topic = cockpit_request_control_topic + current_vehicle_id;
    auto control_response_topic = cockpit_response_control_topic + current_vehicle_id;
        //如果有控车token才执行
    auto current_time = ras::GetSystemNowInSec() * 1000;
    auto states = report_info.state;
    auto wheel = states.wheel * 200 - 100;
    // scale value to 0 to 100
    auto accelerator = states.accelerator * 100;
    auto brake = states.brake * 100;
    // gear
    auto g29_gear = states.gear;
    int gear = 0;
    //# 当前档位值 0:无效 1:P, 2:R, 3:N, 4:D
    switch (g29_gear) {
        case GearType::Neutral: gear = 3 ;  break;
        case GearType::Drive:   gear = 4 ; break;
        case GearType::Reverse: gear = 2 ; break;
        case GearType::Park:    gear = 1 ; break;
        default:                gear = 0;
    }
    // MANAGE_LOG_DEBUG <<"pub control gear is "<<gear;
    ras::RasRequestCockpitControlStruct control_info;
    control_info.set_vehicle_id(current_vehicle_id);
    control_info.set_cockpit_id(str_cockpit_id);
    control_info.set_task_id(current_task_id);
    control_info.set_token_id(current_control_token);
    control_info.set_steer_wheel((-1)*wheel);
    // if(control_last_speed_ >= 15.0)
    // {
    //     accelerator = 0;
    // }
    control_info.set_accelerator_pedal(accelerator);
    control_info.set_brake_pedal(brake);
    control_info.set_clutch_pedal(0);
    control_info.set_gear(gear);
    //TODO:手刹
    control_info.set_handbrake(0);
    control_info.set_sequence(sequence);
    control_info.set_timestamp(current_time);

    std::string payload;
    if (!control_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitControlStruct message" ;
        return ;
    }
    mach_mqtt_prt_->publish(control_request_topic,payload,0);

    mach_mqtt_prt_->setMessageCallback(control_response_topic , [veh_id = current_vehicle_id, sequence_num = sequence , 
        accelerator_local = accelerator , brake_local = brake, this](const std::string& topic, const std::string& message) {
    ras::RasResponseVehicleControlStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseVehicleControlStruct message from topic: " << topic ;
        return;
    }
        auto response_code = recv_info.code();
        auto vehicle_id = recv_info.vehicle_id();
        auto task_id = recv_info.task_id();
        auto steer_wheel = recv_info.steer_wheel();
        auto mode = recv_info.mode();
        auto longitude = recv_info.longitude();
        auto latitude = recv_info.latitude();
        auto speed = recv_info.speed();
        auto door = recv_info.door();
        auto window = recv_info.window();
        auto lights = recv_info.lights();
        auto accelerator_pedal = recv_info.accelerator_pedal();
        auto brake_pedal = recv_info.brake_pedal();
        auto clutch_pedal = recv_info.clutch_pedal();
        auto gear = recv_info.gear();
        auto handbrake = recv_info.handbrake();
        auto sequence = recv_info.sequence();
        auto timestamp = recv_info.timestamp();
        control_last_speed_ = speed;
        if(sequence_num != sequence)
        {
            MANAGE_LOG_ERROR <<" RasResponseVehicleControlStruct sequence_num"<<sequence_num<<" sequence "<<sequence <<"is error";
            // return ;
        }
        nlohmann::json j;
        j["response_code"]     = response_code;
        j["vehicle_id"]        = vehicle_id;
        j["task_id"]           = task_id;
        j["mode"]              = mode;
        j["longitude"]         = longitude;
        j["latitude"]          = latitude;
        j["speed"]             = (int)speed;
        j["steer_wheel"]       = (-1)*steer_wheel;
        j["accelerator_pedal"] = accelerator_local;
        j["door"]              = door;
        j["window"]            = window;
        j["lights"]            = lights;
        j["brake_pedal"]       = brake_local;
        j["clutch_pedal"]      = clutch_pedal;
        j["gear"]              = gear;
        j["handbrake"]         = handbrake;
        j["sequence"]          = sequence;
        j["timestamp"]         = timestamp;

        // 转成 JSON 字符串
        std::string json_str = j.dump(4); // 美化输出，缩进 4 个空格
        emit signalUpdateVehicleInfo(QString::fromStdString(json_str));
        auto current_local_time = ras::GetSystemNowInSec() * 1000;
        MANAGE_LOG_DEBUG << current_local_time<<" receive control response" <<json_str;

        MANAGE_LOG_DEBUG <<"control dealy "<<(current_local_time - timestamp)/2;
        emit signalControlDelay((int)(current_local_time - timestamp)/2);
    });
    mach_mqtt_prt_->subscribe(control_response_topic, 2);
    

    sequence++;

}
void MachRasManage::InitReceiveVehicleInfo(const std::string &vehicle_id)
{
    if(vehicle_id.empty())
    {
        //警告车端id为空，无法监听
        MANAGE_LOG_ERROR <<" vehicle id is null ";
        return ;
    }
    std::string status_topic = vehicle_notify_status_topic + vehicle_id;

    // 等待回复消息
    mach_mqtt_prt_->setMessageCallback(status_topic , [this](const std::string& topic, const std::string& message) {
    ras::RasNotifyVehicleStatusStruct vehicle_info;

    if (!vehicle_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasNotifyVehicleStatusStruct message from topic: " << topic ;
        return;
    }
        auto vehicle_id = vehicle_info.vehicle_id();
        auto timestamp = vehicle_info.timestamp();
        auto mode = vehicle_info.mode();
        auto longitude = vehicle_info.longitude();
        auto latitude = vehicle_info.latitude();
        auto speed = vehicle_info.speed();
        auto gear = vehicle_info.gear();
        auto handbrake = vehicle_info.handbrake();
        auto steer_wheel = vehicle_info.steer_wheel();
        auto accelerator_pedal = vehicle_info.accelerator_pedal();
        auto brake_pedal = vehicle_info.brake_pedal();
        auto clutch_pedal = vehicle_info.clutch_pedal();
        auto door = vehicle_info.door();
        auto window = vehicle_info.window();
        auto lights = vehicle_info.lights();
        auto rssi = vehicle_info.rssi();
        auto rsrp = vehicle_info.rsrp();
        auto sensor_status = vehicle_info.sensor_status();
        auto sensor_description = vehicle_info.sensor_description();
        auto lidar_status = vehicle_info.lidar_status();
        auto lidar_description = vehicle_info.lidar_description();
        auto chassis_status = vehicle_info.chassis_status();
        auto chassis_description = vehicle_info.chassis_description();
        auto camera_status = vehicle_info.camera_status();
        auto camera_description = vehicle_info.camera_description();
        {
            nlohmann::json j;
            j["vehicle_id"] = vehicle_id;
            j["timestamp"] = timestamp;
            j["mode"] = mode;
            j["longitude"] = longitude;
            j["latitude"] = latitude;
            j["speed"] = (int)speed;
            j["gear"] = gear;
            j["handbrake"] = handbrake;
            j["steer_wheel"] = (-1)*steer_wheel;
            j["accelerator_pedal"] = accelerator_pedal;
            j["brake_pedal"] = brake_pedal;
            j["clutch_pedal"] = clutch_pedal;
            j["door"] = door;
            j["window"] = window;
            j["lights"] = lights;
            j["rssi"] = rssi;
            j["rsrp"] = rsrp;

            // 子系统
            j["subsystems"] = {
                {"sensor",  {{"status", sensor_status},  {"description", sensor_description}}},
                {"lidar",   {{"status", lidar_status},   {"description", lidar_description}}},
                {"chassis", {{"status", chassis_status}, {"description", chassis_description}}},
                {"camera",  {{"status", camera_status},  {"description", camera_description}}}
            };

            // 转成字符串
            std::string json_str = j.dump(4); // 4 个空格缩进
            emit signalVehicleHeart(QString::fromStdString(json_str));
            MANAGE_LOG_DEBUG<< "receive vehicle info "<<json_str;
            // std::cout << "JSON string:\n" << json_str ;
        }
    });
    mach_mqtt_prt_->subscribe(status_topic, 2);

}
void MachRasManage::MsgToVehicleDealy()
{
    // auto vehicle_id = current_vehicle_id;
    std::string vehicle_id = "LJUBMSA18RK007102";
    std::string ping_request_topic = vehicle_dealy_ping_topic + vehicle_id;
    std::string pong_response_topic = vehicle_dealy_pong_topic + vehicle_id;
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    //非控车的时候使用这个接口
    if(!vehicle_id.empty() && !begin_control_.load(std::memory_order_acquire))
    {
        ras::RasRequestCockpitPingStruct control_dealy_request;
        control_dealy_request.set_vehicle_id(vehicle_id);
        control_dealy_request.set_camera_name("");
        control_dealy_request.set_cockpit_id(str_cockpit_id);
        //发送回复不需要校验
        control_dealy_request.set_sequence(0);
        control_dealy_request.set_timestamp(current_time);
        std::string payload;
        if (!control_dealy_request.SerializeToString(&payload)) {
            MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitPingStruct message" ;
            return ;
        }
        MANAGE_LOG_DEBUG<<"======舱端控制延时ping====== ";
        mach_mqtt_prt_->publish(ping_request_topic,payload,0);

        mach_mqtt_prt_->setMessageCallback(pong_response_topic , [cockpit_local = str_cockpit_id, vehicle_local = vehicle_id , this](const std::string& topic, const std::string& message) {
        ras::RasResponseVehiclePongStruct control_dealy_response;
        if (!control_dealy_response.ParseFromString(message)) {
            MANAGE_LOG_ERROR << " Failed to parse RasResponseVehiclePongStruct message from topic: " << topic ;
            return;
        }
            auto vehicle_id = control_dealy_response.vehicle_id();
            auto cockpit_id = control_dealy_response.cockpit_id();
            auto timestamp = control_dealy_response.timestamp();
            MANAGE_LOG_DEBUG<<"======车端回复控制延时pong====== ";
            MANAGE_LOG_DEBUG << " vehicle_id : " << vehicle_id 
            << "  cockpit_id: " << cockpit_id 
            << "  timestamp:  " << timestamp ;
            auto current_local_time = ras::GetSystemNowInSec() * 1000;
            if(!begin_control_.load(std::memory_order_acquire)){
                emit signalControlDelay((int)(current_local_time - timestamp)/2);
            }
        });
        mach_mqtt_prt_->subscribe(pong_response_topic, 0);
        
    }
}
void MachRasManage::SlotRequestTask(const QString &cockpit_id, const QString &user_id, const QString &token_id, const int &operation_type, const uint64_t &sequence, const uint64_t &timestamp)
{
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto request_topic  = cockpit_request_task_topic + str_cockpit_id;
    auto response_topic = cockpit_response_task_topic +  str_cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    ras::RasRequestCockpitRequestTaskStruct task_request;
    task_request.set_cockpit_id(str_cockpit_id);
    task_request.set_user_id(qtToStdString(user_id));
    task_request.set_token_id(qtToStdString(token_id));
    task_request.set_operation_type(operation_type);
    task_request.set_sequence(sequence);
    task_request.set_timestamp(timestamp);

    std::string payload;
    if (!task_request.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitRequestTaskStruct message" ;
        return ;
    }
    MANAGE_LOG_INFO<<"======舱端开始请求任务====== ";
    mach_mqtt_prt_->publish(request_topic,payload,2);

    mach_mqtt_prt_->setMessageCallback(response_topic , [request_user = qtToStdString(user_id), sequence_num = sequence , this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchRequestTaskStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseDispatchRequestTaskStruct message from topic: " << topic ;
        return;
    }
        auto response_code = recv_info.code();
        auto user_id = recv_info.user_id();
        auto operation_type = recv_info.operation_type();
        MANAGE_LOG_INFO<<"======云端回复开始接收任务/停止接收任务====== ";
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchRequestTaskStruct from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        MANAGE_LOG_DEBUG << "  operation_type:  " << recv_info.operation_type() ;
        emit signalTaskResponseCode(response_code,QString::fromStdString(user_id),operation_type);
        if(operation_type == 0)
        {
            ListenControlTask();
        }
        //停止接单
        if(operation_type == 1)
        {
            //后续处理
            MANAGE_LOG_INFO <<"stop request_task";
        }
    });
    mach_mqtt_prt_->subscribe(response_topic, 2);
}

//调度中心下发监管/接管任务
void MachRasManage::ListenControlTask()
{
    auto setting_params = getSettingParams();
    auto cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    auto request_topic  = vehicle_requrst_dispatch_task_topic + cockpit_id;
    MANAGE_LOG_INFO <<" Clinet Listen Control Task";
    mach_mqtt_prt_->setMessageCallback(request_topic , [this](const std::string& topic, const std::string& message) {
    ras::RasRequestDispatchTaskStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << "[APP] Failed to parse RasRequestDispatchTaskStruct message from topic: " << topic ;
        return;
    }
        std::string vehicle_id = recv_info.vehicle_id();
        std::string cockpit_id = recv_info.cockpit_id();
        std::string user_id = recv_info.user_id();
        std::string task_id = recv_info.task_id();
        int task_type = recv_info.task_type();
        int operation_type = recv_info.operation_type();
        int sequence = recv_info.sequence();
        int64_t timestamp = recv_info.timestamp();
        std::string description = recv_info.description();

        current_vehicle_id = vehicle_id;
        current_user_id = user_id;

        current_task_id = task_id;
        current_task_sequence = sequence;

        const int field_width = 16;
        MANAGE_LOG_DEBUG << " Received RasRequestDispatchTaskStruct from topic: " << topic << "\n"
          << std::left << std::setw(field_width) << "  vehicle_id:" << vehicle_id << "\n"
          << std::setw(field_width) << "  cockpit_id:" << cockpit_id << "\n"
          << std::setw(field_width) << "  user_id:" << user_id << "\n"
          << std::setw(field_width) << "  task_id:" << task_id << "\n"
          << std::setw(field_width) << "  task_type:" << task_type << "\n"
          << std::setw(field_width) << "  operation_type:" << operation_type << "\n"
          << std::setw(field_width) << "  sequence:" << sequence << "\n"
          << std::setw(field_width) << "  timestamp:" << timestamp << "\n"
          << std::setw(field_width) << "  description:" << description << "\n"
          ;

        emit signalDispatchTaskInfo(QString::fromStdString(vehicle_id) , QString::fromStdString(task_id) , task_type , operation_type , QString::fromStdString(description),timestamp);
        //给前端发送信号 signalDispatchTaskInfo(const QString &vehicle_id ,const QString & task_id ， const QString &task_type , const QString &operation_type , const QString & description);
    });
    mach_mqtt_prt_->subscribe(request_topic, 2);
}

void MachRasManage::SlotDealTask(const QString &task_id, const int & task_type , const int &code, const QString &reason, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    ResponseCockpitTask(task_id,task_type,code,reason,operation_type,sequence,timestamp);
}

// mqtt login
void MachRasManage::SlotClintLogin(const QString &user_id, const QString &user_pwd, const int &login_type, const QString &cockpit_id, const uint64_t &sequence, const uint64_t &timestamp)
{
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    auto request_topic  = cockpit_login_reqest_topic + str_cockpit_id;
    auto response_topic = cockpit_login_response_topic + str_cockpit_id;
    auto str_user_id = qtToStdString(user_id);
    auto str_user_pwd = qtToStdString(user_pwd);
    if(qtToStdString(cockpit_id) != str_cockpit_id)
    {
        // 前端获取和后端不一致，窗口报错
    }
    ras::RasRequestCockpitLoginStruct login_info;
    login_info.set_user_id(str_user_id);
    login_info.set_user_pwd(str_user_pwd);
    login_info.set_login_type(login_type);
    login_info.set_cockpit_id(str_cockpit_id);
    login_info.set_sequence(sequence);
    login_info.set_timestamp(timestamp);
    std::string payload;
    if (!login_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitLoginStruct message" ;
        return ;
    }
    MANAGE_LOG_INFO<<"======舱端开始请求登录====== ";
    mach_mqtt_prt_->publish(request_topic,payload,2);

    // 等待回复消息
    mach_mqtt_prt_->setMessageCallback(response_topic,[request_sequence = sequence,  this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchLoginStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseDispatchLoginStruct message from topic: " << topic ;
        return;
    }
        auto token_id = recv_info.token_id();
        auto response_code = recv_info.code();

        current_token_id = token_id;
        MANAGE_LOG_INFO<<"======云端回复登录结果====== ";
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchLoginStruct from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  response_code: "<<response_code;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        emit signalLoginResponseCode(response_code , QString::fromStdString(token_id));
    });
    mach_mqtt_prt_->subscribe(response_topic, 2);
}

void MachRasManage::SlotClintLogout(const QString &user_id, const QString &cockpit_id, const QString &token_id, const uint64_t &sequence, const uint64_t &timestamp)
{
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    auto request_topic  = cockpit_logout_request_topic + str_cockpit_id;
    auto response_topic = cockpit_logout_response_topic + str_cockpit_id;
    auto str_user_id = qtToStdString(user_id);
    auto str_token_id = qtToStdString(token_id);
    ras::RasRequestCockpitLogoutStruct logout_info;
    logout_info.set_user_id(str_user_id);
    logout_info.set_cockpit_id(str_cockpit_id);
    logout_info.set_token_id(str_token_id);
    logout_info.set_sequence(sequence);
    logout_info.set_timestamp(current_time);
    std::string payload;
    if (!logout_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitLogoutStruct message" ;
        return ;
    }
    MANAGE_LOG_INFO << "=========舱端请求退出登录=======";
    mach_mqtt_prt_->publish(request_topic,payload,2);

    // 等待回复消息
    mach_mqtt_prt_->setMessageCallback(response_topic,[request_sequence = sequence,  this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchLogoutStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR << " Failed to parse RasResponseDispatchLogoutStruct message from topic: " << topic ;
        return;
    }
        auto cockpit_id = recv_info.cockpit_id();
        auto response_code = recv_info.code();
        auto user_id = recv_info.user_id();
        MANAGE_LOG_INFO << "=========云端退出登录回复=======";
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchLogoutStruct from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  response_code:  " << response_code ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        emit signalLogoutResponseCode(response_code , QString::fromStdString(user_id));
    });
    mach_mqtt_prt_->subscribe(response_topic, 2);
}

void MachRasManage::SlotControlVehicle(const QString &user_id, const QString &cockpit_id, const QString &vehicle_id, const QString &task_id, const QString &token_id, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    auto setting_params = getSettingParams();
    auto str_cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto request_topic = cockpit_request_control_vehicle_topic + str_cockpit_id;
    auto response_topic = cockpit_response_control_vehicle_topic + str_cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    MANAGE_LOG_INFO<<"======舱端请求控制(取消控制)车辆====== "<<qtToStdString(vehicle_id);
    MANAGE_LOG_INFO<<"======operation_type====== "<<operation_type;
    ras::RasRequestCockpitControlOperationStruct control_info;
    control_info.set_vehicle_id(qtToStdString(vehicle_id));
    control_info.set_cockpit_id(str_cockpit_id);
    control_info.set_user_id(qtToStdString(user_id));
    control_info.set_task_id(qtToStdString(task_id));
    control_info.set_token_id(qtToStdString(token_id));
    control_info.set_operation_type(operation_type);
    control_info.set_sequence(sequence);
    control_info.set_timestamp(current_time);
    std::string payload;
    if (!control_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasRequestCockpitControlOperationStruct message" ;
        return ;
    }
    mach_mqtt_prt_->publish(request_topic,payload,2);

    // 等待回复消息
    mach_mqtt_prt_->setMessageCallback(response_topic,[request_sequence = sequence,  this](const std::string& topic, const std::string& message) {
    ras::RasResponseDispatchControlOperationStruct recv_info;
    if (!recv_info.ParseFromString(message)) {
        MANAGE_LOG_ERROR<< " Failed to parse RasResponseDispatchControlOperationStruct message from topic: " << topic ;
        return;
    }
        auto cockpit_id = recv_info.cockpit_id();
        auto response_code = recv_info.code();
        auto user_id = recv_info.user_id();
        auto control_token = recv_info.token_id();
        auto vehicle_id = recv_info.vehicle_id();
        auto task_id = recv_info.task_id();
        auto operation_type = recv_info.operation_type();
        current_control_token = control_token;
        MANAGE_LOG_INFO<<"======云端请求控制(取消控制)车辆回复====== ";
        MANAGE_LOG_DEBUG << " Received RasResponseDispatchControlOperationStruct from topic: " << topic ;
        MANAGE_LOG_DEBUG << "  cockpit_id: " << recv_info.cockpit_id() ;
        MANAGE_LOG_DEBUG << "  response_code:  " << response_code ;
        MANAGE_LOG_DEBUG << "  timestamp:  " << recv_info.timestamp() ;
        MANAGE_LOG_DEBUG << "  sequence:  " << recv_info.sequence() ;
        MANAGE_LOG_DEBUG << "  operation_type:  " << operation_type ;
        emit signalControlVehicleResponseCode(response_code , QString::fromStdString(vehicle_id) , QString::fromStdString(task_id) ,
            QString::fromStdString(user_id) , operation_type);
        if(operation_type == 0)
        {
            //begin control
            begin_control_.store(true);
        }
        if(operation_type == 1)
        {
            //cancel control
            begin_control_.store(false);
        }
    });
    mach_mqtt_prt_->subscribe(response_topic, 2);
}

void MachRasManage::ResponseCockpitTask(const QString &task_id, const int & task_type , const int &code,
                                        const QString &reason, const int &operation_type, const int &sequence, const int64_t &timestamp)
{
    auto setting_params = getSettingParams();
    auto cockpit_id = setting_params.cockpit_config.cockpit_id;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    auto response_topic  = vehicle_response_dispatch_task_topic + cockpit_id;
    ras::RasResponseCockpitTaskStruct response_info;
    response_info.set_task_id(qtToStdString(task_id));
    response_info.set_reason(qtToStdString(reason));
    response_info.set_code(code);
    response_info.set_operation_type(operation_type);
    //TODO: USE WEB current_task_id
    response_info.set_sequence(current_task_sequence);
    response_info.set_timestamp(timestamp);

    std::string payload;
    if (!response_info.SerializeToString(&payload)) {
        MANAGE_LOG_ERROR << " Failed to serialize RasResponseCockpitTaskStruct message" ;
        return ;
    }
    mach_mqtt_prt_->publish(response_topic,payload,2);
    //接受任务，直接发布一个请求监管的消息/请求接管的消息
    if(code == 0)
    {
        if(task_type == 0)
        {
            // 监管任务，830不做
            RequestSupervise();
        }
        if(task_type == 1)
        {
            // 接管任务
            {
                auto user_id = current_user_id;
                auto vehicle_id = current_vehicle_id;
                auto task_id = current_task_id;
                auto token_id = current_token_id;
                static int sequence = 0;
                auto current_time = ras::GetSystemNowInSec() * 1000;
                MANAGE_LOG_INFO<<"======云端下发了接管任务，舱端请求接管====== ";
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                MANAGE_LOG_DEBUG 
                    << " user_id=" << user_id
                    << " vehicle_id=" << vehicle_id
                    << " task_id=" << task_id
                    << " token_id=" << token_id
                    << " sequence=" << sequence++
                    << " current_time=" << current_time;
                RequestTakeOver(user_id,vehicle_id,task_id,token_id,0,sequence,current_time);
            }
        }
    }
}

void MachRasManage::SlotCancelTakeOver(const QString &user_id, const QString &vehicle_id, const QString &task_id, const QString &token_id, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    MANAGE_LOG_INFO<<"======舱端取消接管====== ";
    control_last_speed_ = 0;
    auto current_time = ras::GetSystemNowInSec() * 1000;
    RequestTakeOver(qtToStdString(user_id),qtToStdString(vehicle_id),qtToStdString(task_id),qtToStdString(token_id),operation_type,sequence,current_time);
}

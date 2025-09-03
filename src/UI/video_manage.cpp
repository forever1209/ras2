#include "video_manage.h"
#include "windows_log.h"
#include "bridge.h"
#include "settings.hpp"
VideoManage::VideoManage(QObject *parent)
{
    InitProvider();
        // 加载 dashboard
    auto setting_params = getSettingParams();
    bool fps_log = setting_params.rtc_config.fps_to_log;
    UI_LOG_INFO <<"fps to log is : "<<fps_log;
    fps_log_ = fps_log;
    // 状态更新定时器
    statusTimer = new QTimer(this);
    connect(statusTimer, &QTimer::timeout, this, &VideoManage::onTimer);
    statusTimer->start(1000);
}

VideoManage::~VideoManage()
{
    if (m_spRtcClient) {
        m_spRtcClient->Stop();
        m_spRtcClient = nullptr;
    }
    delete frontWidgetProvider;
    delete frontLeftWidgetProvider;
    delete frontRightWidgetProvider;
    delete backWidgetProvider;
    delete backLeftWidgetProvider;
    delete backRightWidgetProvider;
    delete surroundWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetFrontProvider()
{
    return frontWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetFrontLeftProvider()
{
    return frontLeftWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetFrontRightProvider()
{
    return frontRightWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetBackProvider()
{
    return backWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetBackLeftProvider()
{
    return backLeftWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetBackRightProvider()
{
    return backRightWidgetProvider;
}

Q_INVOKABLE VideoFrameProvider *VideoManage::GetSurroundProvider()
{
    return surroundWidgetProvider;
}

void VideoManage::onTimer()
{
    auto rtc_client = m_spRtcClient;
    if(rtc_client != nullptr)
    {
        // ================== Recv Rate ==================
        std::stringstream recv_info;
        recv_info << "[recv rate] front:"      << rtc_client->GetFrontFramerate()      << "Hz"
                << ", front left:"           << rtc_client->GetFrontLeftFramerate()  << "Hz"
                << ", front right:"          << rtc_client->GetFrontRightFramerate() << "Hz"
                << ", back:"                 << rtc_client->GetBackFramerate()       << "Hz"
                << ", back left:"            << rtc_client->GetBackLeftFramerate()   << "Hz"
                << ", back right:"           << rtc_client->GetBackRightFramerate()  << "Hz"
                << ", surround:"             << rtc_client->GetSurroundFramerate()   << "Hz";

        // ================== Input Frame Rate ==================
        std::stringstream input_info;
        input_info << "[input frame rate] front:"      << frontWidgetProvider->GetInputFrameRate()      << "Hz"
                << ", front left:"                  << frontLeftWidgetProvider->GetInputFrameRate()  << "Hz"
                << ", front right:"                 << frontRightWidgetProvider->GetInputFrameRate() << "Hz"
                << ", back:"                        << backWidgetProvider->GetInputFrameRate()       << "Hz"
                << ", back left:"                   << backLeftWidgetProvider->GetInputFrameRate()   << "Hz"
                << ", back right:"                  << backRightWidgetProvider->GetInputFrameRate()  << "Hz"
                << ", surround:"                    << surroundWidgetProvider->GetInputFrameRate()   << "Hz";

        // ================== Render Rate ==================
        std::stringstream render_info;
        render_info << "[render rate] front:"      << frontWidgetProvider->GetRenderRate()      << "Hz"
                    << ", front left:"             << frontLeftWidgetProvider->GetRenderRate()  << "Hz"
                    << ", front right:"            << frontRightWidgetProvider->GetRenderRate() << "Hz"
                    << ", back:"                   << backWidgetProvider->GetRenderRate()       << "Hz"
                    << ", back left:"              << backLeftWidgetProvider->GetRenderRate()   << "Hz"
                    << ", back right:"             << backRightWidgetProvider->GetRenderRate()  << "Hz"
                    << ", surround:"               << surroundWidgetProvider->GetRenderRate()   << "Hz";

        // ================== Bitrate ==================
        std::stringstream bitrate_info;
        bitrate_info << "[bit rate] front:"      << rtc_client->GetFrontByterate()      / 1024.0 / 1024 * 8 << "Mbps"
                    << ", front left:"          << rtc_client->GetFrontLeftByterate()  / 1024.0 / 1024 * 8 << "Mbps"
                    << ", front right:"         << rtc_client->GetFrontRightByterate() / 1024.0 / 1024 * 8 << "Mbps"
                    << ", back:"                << rtc_client->GetBackByterate()       / 1024.0 / 1024 * 8 << "Mbps"
                    << ", back left:"           << rtc_client->GetBackLeftByterate()   / 1024.0 / 1024 * 8 << "Mbps"
                    << ", back right:"          << rtc_client->GetBackRightByterate()  / 1024.0 / 1024 * 8 << "Mbps"
                    << ", surround:"            << rtc_client->GetSurroundByterate()   / 1024.0 / 1024 * 8 << "Mbps"
                    << ", total:"               << rtc_client->GetTotalByterate()      / 1024.0 / 1024 * 8 << "Mbps";

        // ================== Latency ==================
        std::stringstream latency_info;
        latency_info << "[total latency] front:"      << rtc_client->GetFrontTotalLatency()      << "ms"
                    << ", front left:"               << rtc_client->GetFrontLeftTotalLatency()  << "ms"
                    << ", front right:"              << rtc_client->GetFrontRightTotalLatency() << "ms"
                    << ", back:"                     << rtc_client->GetBackTotalLatency()       << "ms"
                    << ", back left:"                << rtc_client->GetBackLeftTotalLatency()   << "ms"
                    << ", back right:"               << rtc_client->GetBackRightTotalLatency()  << "ms"
                    << ", surround:"                 << rtc_client->GetSurroundTotalLatency()   << "ms";

        // ================== 输出 ==================
        if (fps_log_) {
            UI_LOG_INFO << recv_info.str();
            UI_LOG_INFO << input_info.str();
            UI_LOG_INFO << render_info.str();
            UI_LOG_INFO << bitrate_info.str();
            UI_LOG_INFO << latency_info.str();
        }



        UI_LOG_DEBUG << "video to web view input fps is " << frontWidgetProvider->GetInputFrameRate();
        UI_LOG_DEBUG << "video to web view render fps is " << frontWidgetProvider->GetRenderRate();
        emit signalVideoInfo(frontWidgetProvider->GetRenderRate() , rtc_client->GetFrontLeftTotalLatency());
    }
}

void VideoManage::InitProvider()
{
    frontWidgetProvider = new VideoFrameProvider();
    frontLeftWidgetProvider = new VideoFrameProvider();
    frontRightWidgetProvider = new VideoFrameProvider();
    backWidgetProvider = new VideoFrameProvider();
    backLeftWidgetProvider = new VideoFrameProvider();
    backRightWidgetProvider = new VideoFrameProvider();
    surroundWidgetProvider = new VideoFrameProvider();
}

void VideoManage::SlotOpenRtc(const QString &server_url, const QString &app_id,
                             const QString &app_key, const QString &vehicle_id)
{
    UI_LOG_INFO<<"open video rtc ";
    auto rgb_cb = [this](const std::string &uid, const uint8_t *rgb, int w, int h){
        if (uid == "front") { frontWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "front_left") {  frontLeftWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "front_right") {  frontRightWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back") {  backWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back_left") {  backLeftWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back_right") {  backRightWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "surround") {  surroundWidgetProvider->InputFrame(rgb, w, h); }
    };

    auto setting_params = getSettingParams();
    auto client_id = setting_params.cockpit_config.cockpit_id;
    // auto client_id = "test";
    const std::string libPath = setting_params.rtc_config.server_path;

    if (!m_spRtcClient) {
        m_spRtcClient = std::make_shared<RtcClient>(
            qtToStdString(vehicle_id), client_id, Role::Puller,
            qtToStdString(app_id), qtToStdString(app_key),
            libPath, VideoCodec(), "/tmp");
    } else {

    }
    m_spRtcClient->SetRgbDataCallback(rgb_cb);
    m_spRtcClient->Start();
}
void VideoManage::SlotCloseRtc()
{
    if(m_spRtcClient != nullptr)
    {
        UI_LOG_INFO << "====本次接管任务结束，关闭当前视频流====";
        m_spRtcClient->Stop();
        m_spRtcClient.reset();
        m_spRtcClient = nullptr;
    }

    const int w = 1920;
    const int h = 1080;
    const int channels = 3;  // RGB
    const size_t frame_size = w * h * channels;

    // 创建一个全黑的图像缓冲区（如果要白色可以填 255）
    std::vector<uint8_t> blank(frame_size, 0);

    // 定义 uid 列表
    std::vector<std::string> uids = {
        "front", "front_left", "front_right",
        "back", "back_left", "back_right", "surround"
    };

    auto rgb_cb = [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
        if (uid == "front") { frontWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "front_left") {  frontLeftWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "front_right") {  frontRightWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back") {  backWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back_left") {  backLeftWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "back_right") {  backRightWidgetProvider->InputFrame(rgb, w, h); }
        else if (uid == "surround") {  surroundWidgetProvider->InputFrame(rgb, w, h); }
    };

    // 循环喂给所有 widget
    for (const auto &uid : uids) {
        rgb_cb(uid, blank.data(), w, h);
    }
}

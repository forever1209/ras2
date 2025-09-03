#ifndef __MACH_RAS_MANAGE_H__
#define __MACH_RAS_MANAGE_H__
#include <QObject>
#include <QString>
#include <iostream>
#include <memory>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <condition_variable>

#include "log.h"
#include "timer/timer.h"
#include "manage_log.h"
#include "bridge.h"
#include "common_def.h"
#include "ras_mqtt_client.h"
#include "video_manage.h"

using namespace ras::time;

class MachRasManage: public QObject
{
    Q_OBJECT
public:
    MachRasManage(const std::string & config_path = "" , QObject *parent = nullptr);
    ~MachRasManage();

    bool InitAll();

    void StartLoop();

    Bridge * GetRasBridge();

    VideoManage *GetVideoManager();


private:
    bool InitTimer();
    void InitConnect();
    bool InitMachMqtt();
    bool InitG29Device();
    void StopAll();
    RasMqttInfo QtGetMqttInfo(const std::string &cockpit_id);
    //舱端心跳
    void HeartReport();
    //舱端下线
    void CockpitOffline();

    void DealG29Data();
    void ClearCurrentTaskInfo();
    //接受任务，直接发布一个请求监管的消息
    void RequestSupervise();

    //接受任务，直接发布一个请求接管的消息
    void RequestTakeOver(const std::string &user_id,const std::string &vehicle_id,const std::string &task_id,
            const std::string &token_id,const int &operation_type,const int &sequence, const uint64_t &timestamp);
    //g29设备信息发布
    void PublishG29Info(g29report::Report report_info);
    //车身信息订阅
    void InitReceiveVehicleInfo(const std::string & vehicle_id);

    void MsgToVehicleDealy();


signals:
    void signalLoginResponseCode(const int & code , const QString & token);
    void signalLogoutResponseCode(const int & code , const QString & user_id);
    void signalTaskResponseCode(const int & code , const QString & user_id , const int &sequence);
    void signalDispatchTaskInfo(const QString &vehicle_id ,const QString & task_id , const int &task_type ,
         const int &operation_type , const QString & description, const uint64_t &timestamp);
    void signalControlVehicleResponseCode(const int & code ,const QString & vehicle_id , const QString & task_id , const QString & user_id , const int & operation_type);

    void signalCancelTakeoverResponseCode(const int & code ,const QString & vehicle_id , const QString & task_id , const QString & user_id , const int & operation_type);

    void signalOpenRtc(const QString &server_url, const QString & app_id,const QString & app_key , const QString & vehicle_id);
    void signalCloseRtc();
    void signalVehicleHeart(const QString & message);
    void signalUpdateVehicleInfo(const QString & message);
    void signalControlDelay(const double &delay);

    Q_INVOKABLE void signalCheckDriveMode(const int & mode);
public slots:
    void SlotRequestTask(const QString &cockpit_id , const QString &user_id,const QString &token_id
                , const int &operation_type , const uint64_t & sequence ,const uint64_t & timestamp);
    void SlotDealTask(const QString & task_id, const int & task_type  , const int & code , const QString & reason  
                , const int & operation_type , const int & sequence , const uint64_t &timestamp);
    void SlotClintLogin(const QString &user_id , const QString & user_pwd , const int &login_type 
                , const QString &cockpit_id , const uint64_t & sequence , const uint64_t & timestamp);
    void SlotClintLogout(const QString &user_id , const QString &cockpit_id , const QString &token_id
                , const uint64_t & sequence , const uint64_t & timestamp);
    void SlotControlVehicle(const QString &user_id , const QString &cockpit_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);
    void ResponseCockpitTask(const QString &task_id , const int & task_type ,const int & code , const QString & reason, const int &operation_type ,const int & sequence,const int64_t &timestamp);

    void SlotCancelTakeOver(const QString &user_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);

private slots:
    void ListenControlTask();

private:
    std::shared_ptr<RasMqttClient> mach_mqtt_prt_ = nullptr;
    std::shared_ptr<Bridge> mach_ras_bridge_ = nullptr;
    std::shared_ptr<VideoManage> mach_video_manager_ = nullptr;
    // 仓端心跳定时器
    std::shared_ptr<ras::time::WallTimer> cockpit_heart_timer_ = nullptr;
    std::shared_ptr<ras::time::WallTimer> cockpit_ping_timer_ = nullptr;

    std::thread loop_thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> stop_requested_{false};
    std::atomic<bool> begin_control_{false};
    std::condition_variable cv_;
    std::mutex mu_;

    // 任务过程中的内容
    std::string current_vehicle_id = "";
    std::string current_user_id = "";
    std::string current_token_id = "";
    std::string current_control_token = "";
    std::string current_task_id = "";
    int32_t current_task_sequence = 0;
    //TODO:考虑新任务清理订阅
    std::map<std::string,bool> topic_receve_status_;
    float control_last_speed_ = 0;
    // struct SettingParams::machRtc rtc_info;

};

#endif
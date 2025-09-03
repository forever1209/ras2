#ifndef BIRDGE_H
#define BIRDGE_H

#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <iostream>
inline std::string qtToStdString(const QString &s) {
    QByteArray ba = s.toUtf8();
    return std::string(ba.constData(), ba.size());
}
class Bridge : public QObject
{
    Q_OBJECT
public:
    explicit Bridge(QObject *parent = nullptr);
public:
    Q_INVOKABLE QString GetWebUrl();
    Q_INVOKABLE void sendJsToQt(QString message);
    Q_INVOKABLE QString get_cockpit_id() const;
    Q_INVOKABLE QString get_cockpit_version() const;
    Q_INVOKABLE void webview_log(const QString &msg);
    Q_INVOKABLE void webview_log(const int & level , const QString &msg);
    //登录
    Q_INVOKABLE void user_login(const QString & login_info);
    Q_INVOKABLE void user_login(const QString &user_id , const QString & user_pwd , const int &login_type 
                , const QString &cockpit_id , const uint64_t & sequence , const uint64_t & timestamp);
    //退出
    Q_INVOKABLE void user_logout(const QString & logout_info);
    Q_INVOKABLE void user_logout(const QString &user_id , const QString &cockpit_id , const QString &token_id
                , const uint64_t & sequence , const uint64_t & timestamp);

    Q_INVOKABLE void begin_request_task(const QString &task_info);         
    Q_INVOKABLE void begin_request_task(const QString &cockpit_id , const QString &user_id,const QString &token_id
                , const int &operation_type , const uint64_t & sequence ,const uint64_t & timestamp);

    Q_INVOKABLE void deal_task(const QString & task_info);
    Q_INVOKABLE void deal_task(const QString & task_id , const int & task_type , const int & code , const QString & reason  
                , const int & operation_type , const int & sequence , const uint64_t &timestamp);

    Q_INVOKABLE void begin_control_vehicle(const QString &takeover_info);        
    Q_INVOKABLE void begin_control_vehicle(const QString &user_id , const QString &cockpit_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);

    //取消接管
    Q_INVOKABLE void cancel_takeover_vehicle(const QString &takeover_info);
    Q_INVOKABLE void cancel_takeover_vehicle(const QString &user_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);
signals:
    void signalGetOneMess(const QString &message);
    void signalVehicleHeart(const QString & message);
    void signalUserLogin(const QString &user_id , const QString & user_pwd , const int &login_type 
                , const QString &cockpit_id , const uint64_t & sequence , const uint64_t & timestamp);
    void signalUserLogout(const QString &user_id , const QString &cockpit_id , const QString &token_id
                , const uint64_t & sequence , const uint64_t & timestamp);
    void signalDispatchTaskInfo(const QString &vehicle_id ,const QString & task_id , const int &task_type ,
         const int &operation_type , const QString & description, const uint64_t &timestamp);
    void signalDealTask(const QString & task_id , const int & task_type , const int & code , const QString & reason  
                , const int & operation_type , const int & sequence , const uint64_t &timestamp);
    void signalControlVehicle(const QString &user_id , const QString &cockpit_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);

    void signalRequestTask(const QString &cockpit_id , const QString &user_id,const QString &token_id
                , const int &operation_type , const uint64_t & sequence ,const uint64_t & timestamp);
    
    void signalCancelTakeOver(const QString &user_id , const QString &vehicle_id 
                , const QString &task_id , const QString &token_id ,const int &operation_type ,const int &sequence , const uint64_t &timestamp);

    void signalLoginResponseCode(const int & code , const QString & token);
    void signalLogoutResponseCode(const int & code , const QString & user_id);
    void signalTaskResponseCode(const int & code , const QString & user_id , const int &sequence);
    void signalControlVehicleResponseCode(const int & code ,const QString & vehicle_id , const QString & task_id , const QString & user_id , const int & operation_type);
    void signalCancelTakeoverResponseCode(const int & code ,const QString & vehicle_id , const QString & task_id , const QString & user_id , const int & operation_type);
    void signalUpdateVehicleInfo(const QString & info);

    void signalControlDelay(const double &delay);
    void signalVideoInfo(const double & fps , const double & delay);

    Q_INVOKABLE void signalCheckDriveMode(const int & mode);
public slots:
    Q_INVOKABLE void test(QString msg);
};

#endif // BIRDGE_H

#include "bridge.h"
#include <QDebug>
#include "settings.hpp"

#include "windows_log.h"
Bridge::Bridge(QObject *parent) : QObject(parent)
{

}

Q_INVOKABLE QString Bridge::GetWebUrl()
{
    QString url = "";
    auto setting_params = getSettingParams();
    auto config_url = setting_params.url_config.dashboard;
    if(!config_url.empty())
    {
        url = QString::fromStdString(config_url);
    }
    return url;

}

void Bridge::sendJsToQt(QString message)
{
    emit signalGetOneMess(message);
    qDebug()<<message;
    QJsonDocument jsonDocument = QJsonDocument::fromJson(message.toLocal8Bit().data());
    if(jsonDocument.isNull())
    {
    qDebug()<< "String NULL"<< message.toLocal8Bit().data();
    }
    QJsonObject jsonObject = jsonDocument.object();
    qDebug()<< jsonObject;
}
QString Bridge::get_cockpit_id() const {
    auto setting_params = getSettingParams();
    QString cockpit_id = QString::fromStdString(setting_params.cockpit_config.cockpit_id) ;
    return cockpit_id;
}

QString Bridge::get_cockpit_version() const {
    auto setting_params = getSettingParams();
    QString cockpit_version = QString::fromStdString(setting_params.cockpit_config.cockpid_version) ;
    return cockpit_version;
}
void Bridge::webview_log(const QString &msg) {
    qDebug() << "[WebView Log]" << msg;  // 临时调试输出
}
Q_INVOKABLE void Bridge::webview_log(const int &level, const QString &msg)
{
    switch (level)
    {
    case 0:
        //info
        JS_LOG_INFO<<qtToStdString(msg);
        break;
    case 1:
        //debug
        JS_LOG_DEBUG<<qtToStdString(msg);
        break;
    case 2:
        //error
        JS_LOG_ERROR<<qtToStdString(msg);
        break;
    default:
        break;
    }
}
Q_INVOKABLE void Bridge::user_login(const QString &login_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(login_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString user_id = jsonObj["user_id"].toString();
    QString user_pwd = jsonObj["user_pwd"].toString();
    int login_type = jsonObj["login_type"].toInt(0); // 默认0
    QString cockpit_id = jsonObj["cockpit_id"].toString();
    quint64 sequence = static_cast<quint64>(jsonObj["sequence"].toDouble());
    quint64 timestamp = static_cast<quint64>(jsonObj["timestamp"].toDouble());

    // 3. 参数验证
    if (user_id.isEmpty() || user_pwd.isEmpty()) {
        qWarning() << "关键字段缺失: user_id或user_pwd为空";
        return;
    }

    // 4. 调用第二个重载
    this->user_login(user_id, user_pwd, login_type, 
                   cockpit_id, sequence, timestamp);
}

Q_INVOKABLE void Bridge::user_login(const QString &user_id, const QString &user_pwd, const int &login_type, const QString &cockpit_id, const uint64_t &sequence, const uint64_t &timestamp)
{
    qDebug() << "[WebView Login] : "<<user_id <<" , "<<user_pwd;
    emit signalUserLogin(user_id,user_pwd,login_type,cockpit_id,sequence,timestamp);
}

Q_INVOKABLE void Bridge::user_logout(const QString &logout_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(logout_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "Logout JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString user_id = jsonObj["user_id"].toString();
    QString cockpit_id = jsonObj["cockpit_id"].toString("default_cockpit"); // 默认值
    QString token_id = jsonObj["token_id"].toString();
    quint64 sequence = jsonObj.contains("sequence") ? 
                      jsonObj["sequence"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();
    quint64 timestamp = jsonObj.contains("timestamp") ? 
                       jsonObj["timestamp"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();

    // 3. 关键字段验证
    if (user_id.isEmpty() || token_id.isEmpty()) {
        qWarning() << "退出失败: user_id或token_id为空";
        return;
    }

    // 4. 调用参数化版本
    this->user_logout(user_id, cockpit_id, token_id, sequence, timestamp);
}

Q_INVOKABLE void Bridge::user_logout(const QString &user_id, const QString &cockpit_id, const QString &token_id, const uint64_t &sequence, const uint64_t &timestamp)
{
    emit signalUserLogout(user_id, cockpit_id, token_id , sequence, timestamp);
}
Q_INVOKABLE void Bridge::begin_request_task(const QString &task_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(task_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "任务请求JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString cockpit_id = jsonObj["cockpit_id"].toString();
    QString user_id = jsonObj["user_id"].toString();
    QString token_id = jsonObj["token_id"].toString();
    int operation_type = jsonObj["operation_type"].toInt(0); // 默认0
    quint64 sequence = jsonObj.contains("sequence") ? 
                      jsonObj["sequence"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();
    quint64 timestamp = jsonObj.contains("timestamp") ? 
                       jsonObj["timestamp"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();

    // 3. 关键字段验证
    if (user_id.isEmpty() || token_id.isEmpty()) {
        qWarning() << "任务请求失败: 关键字段缺失";
        return;
    }

    // 4. 调用参数化版本
    this->begin_request_task(cockpit_id, user_id, token_id, operation_type, sequence, timestamp);
}
Q_INVOKABLE void Bridge::begin_request_task(const QString &cockpit_id, const QString &user_id, const QString &token_id, const int &operation_type, const uint64_t &sequence, const uint64_t &timestamp)
{
    emit signalRequestTask(cockpit_id , user_id , token_id , operation_type , sequence , timestamp);
}

Q_INVOKABLE void Bridge::deal_task(const QString &task_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(task_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "任务处理JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString task_id = jsonObj["task_id"].toString();
    int task_type = jsonObj["task_type"].toInt(-1);
    int code = jsonObj["code"].toInt(-1); // 默认-1表示未设置
    QString reason = jsonObj["reason"].toString("No reason provided");
    int operation_type = jsonObj["operation_type"].toInt(0);
    int sequence = jsonObj["sequence"].toInt(0);
    quint64 timestamp = jsonObj.contains("timestamp") ? 
                       jsonObj["timestamp"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();

    // 3. 关键字段验证
    if (task_id.isEmpty() || code == -1) {
        qWarning() << "任务处理失败: task_id或code无效";
        return;
    }

    // 4. 调用参数化版本
    this->deal_task(task_id, task_type , code, reason, operation_type, sequence, timestamp);
}

Q_INVOKABLE void Bridge::deal_task(const QString &task_id, const int & task_type ,const int &code, const QString &reason, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    emit signalDealTask(task_id , task_type , code , reason , operation_type, sequence , timestamp);
}
Q_INVOKABLE void Bridge::begin_control_vehicle(const QString &takeover_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(takeover_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "接管任务JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString user_id = jsonObj["user_id"].toString();
    QString cockpit_id = jsonObj["cockpit_id"].toString();
    QString vehicle_id = jsonObj["vehicle_id"].toString();
    QString task_id = jsonObj["task_id"].toString();
    QString token_id = jsonObj["token_id"].toString();
    int operation_type = jsonObj["operation_type"].toInt(0);
    int sequence = jsonObj["sequence"].toInt(0);
    quint64 timestamp = jsonObj.contains("timestamp") ? 
                       jsonObj["timestamp"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();

    // 3. 关键字段验证
    if (user_id.isEmpty() || vehicle_id.isEmpty() || token_id.isEmpty()) {
        qWarning() << "接管失败: 关键字段缺失";
        return;
    }

    // 4. 调用参数化版本
    this->begin_control_vehicle(user_id, cockpit_id, vehicle_id, 
                        task_id, token_id, operation_type, 
                        sequence, timestamp);
}
Q_INVOKABLE void Bridge::begin_control_vehicle(const QString &user_id, const QString &cockpit_id, const QString &vehicle_id, const QString &task_id, const QString &token_id, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    emit signalControlVehicle(user_id,cockpit_id,vehicle_id,task_id,token_id,operation_type, sequence , timestamp);
}
Q_INVOKABLE void Bridge::cancel_takeover_vehicle(const QString &takeover_info)
{
    // 1. JSON解析
    QJsonParseError parseError;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(takeover_info.toUtf8(), &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "接管任务JSON解析失败:" << parseError.errorString();
        return;
    }

    QJsonObject jsonObj = jsonDoc.object();
    
    // 2. 提取字段（带默认值）
    QString user_id = jsonObj["user_id"].toString();
    QString vehicle_id = jsonObj["vehicle_id"].toString();
    QString task_id = jsonObj["task_id"].toString();
    QString token_id = jsonObj["token_id"].toString();
    int operation_type = jsonObj["operation_type"].toInt(0);
    int sequence = jsonObj["sequence"].toInt(0);
    quint64 timestamp = jsonObj.contains("timestamp") ? 
                       jsonObj["timestamp"].toString().toULongLong() : QDateTime::currentSecsSinceEpoch();
    // 3. 关键字段验证
    if (user_id.isEmpty() || vehicle_id.isEmpty() || token_id.isEmpty()) {
        qWarning() << "取消接管失败: 关键字段缺失";
        return;
    }
    this->cancel_takeover_vehicle(user_id,vehicle_id,task_id,token_id,operation_type,sequence,timestamp);
}
Q_INVOKABLE void Bridge::cancel_takeover_vehicle(const QString &user_id, const QString &vehicle_id, const QString &task_id, const QString &token_id, const int &operation_type, const int &sequence, const uint64_t &timestamp)
{
    emit signalCancelTakeOver(user_id,vehicle_id,task_id,token_id,operation_type,sequence,timestamp);
}
void Bridge::test(QString msg)
{
       //qDebug()<<msg;
    QJsonDocument a;

}

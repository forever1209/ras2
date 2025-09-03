#ifndef __ras_ui_video_manage_h_
#define __ras_ui_video_manage_h_
#include <QObject>
#include <QString>
#include <QTimer>
#include <atomic>
#include "rtc_client.h"
#include "video_frame_provider.h"
class VideoManage: public QObject
{
    Q_OBJECT
public:
    VideoManage( QObject *parent = nullptr);
    ~VideoManage();

public:
    Q_INVOKABLE VideoFrameProvider *GetFrontProvider();
    Q_INVOKABLE VideoFrameProvider *GetFrontLeftProvider();
    Q_INVOKABLE VideoFrameProvider *GetFrontRightProvider();
    Q_INVOKABLE VideoFrameProvider *GetBackProvider();
    Q_INVOKABLE VideoFrameProvider *GetBackLeftProvider();
    Q_INVOKABLE VideoFrameProvider *GetBackRightProvider();
    Q_INVOKABLE VideoFrameProvider *GetSurroundProvider();

signals:
    void signalVideoInfo(const double & fps , const double & delay);
public slots:
    void SlotOpenRtc(const QString &server_url, const QString & app_id,
                     const QString & app_key , const QString & vehicle_id);
    void SlotCloseRtc();
private:
    void onTimer();
    void InitProvider();
private:
    bool fps_log_ = false;

    // 视频更新器
    VideoFrameProvider *frontWidgetProvider = nullptr;
    VideoFrameProvider *frontLeftWidgetProvider = nullptr;
    VideoFrameProvider *frontRightWidgetProvider = nullptr;
    VideoFrameProvider *backWidgetProvider = nullptr;
    VideoFrameProvider *backLeftWidgetProvider = nullptr;
    VideoFrameProvider *backRightWidgetProvider = nullptr;
    VideoFrameProvider *surroundWidgetProvider = nullptr;

    QTimer *statusTimer = nullptr;

    std::shared_ptr<RtcClient> m_spRtcClient = nullptr;
};
#endif //__ras_ui_video_manage_h_

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "video_frame_provider.h"
#include "manager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    ras::LoggerConf conf;
    conf.log_to_stderr = true;
    conf.min_log_level = ras::logger::INFO;
    conf.single_log_size = 256 * 1024 * 1024;
    ras::LoggerManager::Instance()->Init("ras_clinet_log", conf);

    QQmlApplicationEngine engine;

    std::shared_ptr<MachRasManage> ras_manager = std::make_shared<MachRasManage>();
    bool success = ras_manager->InitAll();
    if(success = false)
    {
        MANAGE_LOG_ERROR<<"Ras Manager init failed";
    }
    auto ras_bridge = ras_manager->GetRasBridge();
    if(ras_bridge != nullptr)
    {
        engine.rootContext()->setContextProperty("ras_bridge", ras_bridge);
    }
    else
    {
        MANAGE_LOG_ERROR<<"RasBridge init failed ";
    }

    auto ras_video_manager = ras_manager->GetVideoManager();
    if (ras_video_manager != nullptr)
    {
        MANAGE_LOG_INFO<<"开始注册所有视频提供者";
        // 注册所有视频 provider 到 QML
        engine.rootContext()->setContextProperty("frontProvider", ras_video_manager->GetFrontProvider());
        engine.rootContext()->setContextProperty("frontleftProvider", ras_video_manager->GetFrontLeftProvider());
        engine.rootContext()->setContextProperty("frontrightProvider", ras_video_manager->GetFrontRightProvider());
        engine.rootContext()->setContextProperty("backProvider", ras_video_manager->GetBackProvider());
        engine.rootContext()->setContextProperty("backleftProvider", ras_video_manager->GetBackLeftProvider());
        engine.rootContext()->setContextProperty("backrightProvider", ras_video_manager->GetBackRightProvider());
        engine.rootContext()->setContextProperty("surroundProvider", ras_video_manager->GetSurroundProvider());
    }

    ras_manager->StartLoop();
    engine.load(QUrl(QStringLiteral("qrc:/main_win.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}

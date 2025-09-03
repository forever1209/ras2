#pragma once
#include <QObject>
#include <QVideoSink>
#include <QVideoFrame>
#include <QImage>
#include <QTimer>
#include <QWidget>
#include <atomic>
#include <mutex>

class VideoFrameProvider : public QObject
{
    Q_OBJECT
public:
    explicit VideoFrameProvider(QObject *parent = nullptr);

    Q_INVOKABLE void setVideoSink(QVideoSink *sink);

    void InputFrame(const uint8_t *rgb, int width, int height);

    // 推送单帧图像到 QVideoSink
    Q_INVOKABLE void pushFrame(const QImage &img);

    int32_t GetRenderRate();

    int32_t GetInputFrameRate();

    QVideoSink* videoSink() const;
signals:
  void signalUpdateFrame(const QImage &frame);
private:
    QVideoSink *m_sink;
    QTimer *timer_ = nullptr;
    std::atomic<int32_t> render_rate_{0};
    std::atomic<int32_t> frame_num_{0};
    std::atomic<int32_t> input_frame_rate_{0};
    std::atomic<int32_t> input_frame_num_{0};

};

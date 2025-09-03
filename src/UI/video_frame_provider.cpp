#include "video_frame_provider.h"
#include <QVideoFrameFormat>
#include <QDebug>

VideoFrameProvider::VideoFrameProvider(QObject *parent)
    : QObject(parent)
    , m_sink(nullptr)
{
  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this, [this] {
    render_rate_ = frame_num_.exchange(0);
    input_frame_rate_ = input_frame_num_.exchange(0);
  });
  timer_->start(1000);

  connect(this, &VideoFrameProvider::signalUpdateFrame, this,
      [this](const QImage &img) {
        pushFrame(img);
      },
      Qt::QueuedConnection);
    // m_timer.start(50);
}

void VideoFrameProvider::setVideoSink(QVideoSink *sink)
{
    m_sink = sink;
}

void VideoFrameProvider::InputFrame(const uint8_t *rgb, int width, int height)
{
    QImage frame(rgb, width, height, QImage::Format_RGB888);
    // 转换成 Qt Quick 更适合的格式 (ARGB32 Premultiplied → 内部存储就是 BGRA8888)
    QImage converted = frame.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    // 发射信号，交给 pushFrame 处理
    emit signalUpdateFrame(converted);
    input_frame_num_++;
}

void VideoFrameProvider::pushFrame(const QImage &img)
{
    if (!m_sink) {
        qWarning() << "VideoSink not set!";
        return;
    }

    if (img.isNull()) {
        qWarning() << "pushFrame: image is null!";
        return;
    }

    // 1. 创建 QVideoFrameFormat，BGRA8888 对应 ARGB32_Premultiplied
    QVideoFrameFormat format(QSize(img.width(), img.height()), QVideoFrameFormat::Format_BGRA8888);

    // 2. 创建 QVideoFrame
    QVideoFrame frame(format);
    if (!frame.map(QVideoFrame::MapMode::WriteOnly)) {
        qWarning() << "Failed to map QVideoFrame";
        return;
    }

    // 3. 拷贝数据（这里是 4 字节对齐的）
    memcpy(frame.bits(0), img.bits(), img.sizeInBytes());

    frame.unmap();

    // 4. 推送到 QML VideoOutput
    m_sink->setVideoFrame(frame);
    frame_num_++;
}

QVideoSink* VideoFrameProvider::videoSink() const
{
    return m_sink;
}

int32_t VideoFrameProvider::GetRenderRate() { return render_rate_.load(); }

int32_t VideoFrameProvider::GetInputFrameRate() { return input_frame_rate_.load(); }
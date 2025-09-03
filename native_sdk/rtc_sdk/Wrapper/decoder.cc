#include "decoder.h"
#include "util.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
H265Decoder::H265Decoder(const std::string &uid)
    : rgb_cb_(nullptr), running_(false), av_codec_(nullptr),
      av_codec_ctx_(nullptr), av_packet_(nullptr), av_frame_(nullptr),
      sws_ctx_(nullptr), uid_(uid), decode_latency_(0) {
  fprintf(stdout, "H265Decoder contruct\r\n");
}

H265Decoder::~H265Decoder() {
  fprintf(stdout, "H265Decoder destruct\r\n");
  Stop();
}

void H265Decoder::SetRgbDataCallback(RgbDataCallback rgb_cb) {
  rgb_cb_ = rgb_cb;
}

void H265Decoder::InputFrame(const uint8_t *data, int size) {
  if (data == nullptr || size <= 0) {
    return;
  }
  H265Frame frame;
  frame.timestamp = Util::TimeMillis();
  frame.data.assign(data, data + size);
  {
    std::lock_guard<std::mutex> lock(mtx_);
    queue_.push(std::move(frame));
  }
  cond_.notify_one();
}

bool H265Decoder::Start() {
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true)) {
    return false;
  }
#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(58, 9, 100)
  avcodec_register_all();
#endif
  do {
    // av_codec_ =
    //     avcodec_find_decoder_by_name("hevc_nvdec"); // NVIDIA GPU 硬件解码器
    // if (av_codec_) {
    //   fprintf(stdout, "hevc_cuvid hardware decoder found\r\n");
    //   break;
    // }
    // av_codec_ =
    //     avcodec_find_decoder_by_name("hevc_vaapi"); // AMD GPU 硬件解码器
    // if (av_codec_) {
    //   fprintf(stdout, "hevc_vaapi hardware decoder found\r\n");
    //   break;
    // }
    // av_codec_ =
    //     avcodec_find_decoder_by_name("hevc_qsv"); // Intel GPU 硬件解码器
    // if (av_codec_) {
    //   fprintf(stdout, "hevc_qsv hardware decoder found\r\n");
    //   break;
    // }
    // av_codec_ =
    //     avcodec_find_decoder_by_name("hevc_v4l2m2m"); // V4L2 mem2mem
    //     硬件解码器
    // if (av_codec_) {
    //   fprintf(stdout, "hevc_v4l2m2m hardware decoder found\r\n");
    //   break;
    // }
    av_codec_ = avcodec_find_decoder(AV_CODEC_ID_HEVC); // 软解码
    if (av_codec_) {
      fprintf(stdout, "hevc software decoder found\r\n");
      break;
    }
  } while (false);

  if (av_codec_ == nullptr) {
    fprintf(stderr, "avcodec_find_decoder failed\r\n");
    return false;
  }
  av_codec_ctx_ = avcodec_alloc_context3(av_codec_);
  if (!av_codec_ctx_) {
    fprintf(stderr, "avcodec_alloc_context3 failed\r\n");
    return false;
  }
  if (avcodec_open2(av_codec_ctx_, av_codec_, nullptr) < 0) {
    fprintf(stderr, "avcodec_open2 failed\r\n");
    return false;
  }
  av_packet_ = av_packet_alloc();
  av_frame_ = av_frame_alloc();
  thread_ = std::thread(&H265Decoder::ThreadFunc, this);
  return true;
}

void H265Decoder::Stop() {
  bool expected = true;
  if (!running_.compare_exchange_strong(expected, false)) {
    return;
  }
  cond_.notify_all();
  if (thread_.joinable()) {
    thread_.join();
  }
  if (av_packet_) {
    av_packet_free(&av_packet_);
    av_packet_ = nullptr;
  }
  if (av_frame_) {
    av_frame_free(&av_frame_);
    av_frame_ = nullptr;
  }
  if (av_codec_ctx_) {
    avcodec_free_context(&av_codec_ctx_);
    av_codec_ctx_ = nullptr;
  }
  if (sws_ctx_) {
    sws_freeContext(sws_ctx_);
    sws_ctx_ = nullptr;
  }
}

int32_t H265Decoder::GetDecodeLatency() { return decode_latency_.load(); };

void H265Decoder::ThreadFunc() {
  while (running_.load()) {
    H265Frame frame;
    {
      std::unique_lock<std::mutex> lock(mtx_);
      cond_.wait(lock, [this] { return !queue_.empty() || !running_.load(); });
      if (!running_.load() && queue_.empty())
        break;

      frame = std::move(queue_.front());
      queue_.pop();
    }
    av_packet_->data = frame.data.data();
    av_packet_->size = static_cast<int>(frame.data.size());

    if (avcodec_send_packet(av_codec_ctx_, av_packet_) < 0)
      continue;

    while (avcodec_receive_frame(av_codec_ctx_, av_frame_) == 0) {
      int width = av_frame_->width;
      int height = av_frame_->height;
      //支持动态分辨率
      if (!sws_ctx_ || width != av_codec_ctx_->width ||
          height != av_codec_ctx_->height) {
        if (sws_ctx_) {
          sws_freeContext(sws_ctx_);
          sws_ctx_ = nullptr;
        }
        sws_ctx_ = sws_getContext(
            width, height, (AVPixelFormat)av_frame_->format, width, height,
            AV_PIX_FMT_RGB24, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
        buffer_.resize(width * height * 3);
      }

      uint8_t *dst[1] = {buffer_.data()};
      int dstStride[1] = {width * 3};
      // YUV420P转RGB24
      sws_scale(sws_ctx_, av_frame_->data, av_frame_->linesize, 0, height, dst,
                dstStride);
      if (rgb_cb_) {
        rgb_cb_(uid_, buffer_.data(), width, height);
      }
      av_frame_unref(av_frame_);
    }
    av_packet_unref(av_packet_);
    //计算解码时延
    decode_latency_.store(Util::TimeMillis() - frame.timestamp);
  }
}

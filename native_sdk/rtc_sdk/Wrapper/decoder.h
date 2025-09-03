#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

using RgbDataCallback = std::function<void(const std::string &uid,
                                           const uint8_t *rgb, int w, int h)>;

struct H265Frame {
  int64_t timestamp;
  std::vector<uint8_t> data;
};

class H265Decoder {
public:
  H265Decoder(const std::string &uid);
  ~H265Decoder();
  void SetRgbDataCallback(RgbDataCallback rgb_cb);
  void InputFrame(const uint8_t *data, int size);
  bool Start();
  void Stop();
  int32_t GetDecodeLatency();

private:
  void ThreadFunc();

private:
  RgbDataCallback rgb_cb_;
  std::thread thread_;
  std::mutex mtx_;
  std::condition_variable cond_;
  std::queue<H265Frame> queue_;
  std::atomic<bool> running_;
  AVCodec *av_codec_;
  AVCodecContext *av_codec_ctx_;
  AVPacket *av_packet_;
  AVFrame *av_frame_;
  SwsContext *sws_ctx_;
  std::vector<uint8_t> buffer_;
  std::string uid_;
  std::atomic<int32_t> decode_latency_;
};

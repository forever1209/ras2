#ifndef RTC_CLIENT_H
#define RTC_CLIENT_H
#include "AliRTCEngineCentralInterface.h"
#include "AliRTCSdkDefineCentral.h"
#include "decoder.h"
#include <atomic>
#include <functional>
#include <thread>
using YuvDataCallback =
    std::function<void(const std::string &, const char *, const char *,
                       const char *, int32_t, int32_t)>;
using H265DataCallback = std::function<void(const std::string &, const char *,
                                            int32_t, int32_t, int32_t)>;
enum Role {
  Pusher = 0, //推流端，车端
  Puller = 1, //拉流端，舱端
};

struct VideoCodec {
  int32_t width;     // 宽度
  int32_t height;    // 高度
  int32_t framerate; // 帧率
  int32_t bitrate;   // 码率,Kbps
  int32_t gop;       // 关键帧间隔
};

const int32_t RENDER_LATENCY = 50; //渲染时延，单位：毫秒

const int32_t WINDOW_SIZE = 1000; //时间窗口，单位：毫秒

const int32_t SLEEP_TIME = 50; //休眠时间，单位：毫秒

class RtcClient : public AliRTCSdk::Central::EngineEventHandlerInterface {
public:
  RtcClient(const std::string &roomId, const std::string &userId, Role role,
            const std::string &appId, const std::string &appKey,
            const std::string &coreServicePath,
            VideoCodec videoCodec = VideoCodec(),
            const std::string &logPath = "");
  ~RtcClient();

  bool Start();

  void Stop();

  void InputH265(const void *data, size_t len);

  void InputYUV(const void *data, size_t len);

  void SetRgbDataCallback(RgbDataCallback rgb_cb);

  void SetYuvDataCallback(YuvDataCallback yuv_cb);

  void SetH265DataCallback(H265DataCallback h265_cb);

  int32_t SendDataChannelMessage(const std::string &msg);

  int32_t GetFrontFramerate();

  int32_t GetFrontLeftFramerate();

  int32_t GetFrontRightFramerate();

  int32_t GetBackFramerate();

  int32_t GetBackLeftFramerate();

  int32_t GetBackRightFramerate();

  int32_t GetSurroundFramerate();

  int32_t GetFrontByterate();

  int32_t GetFrontLeftByterate();

  int32_t GetFrontRightByterate();

  int32_t GetBackByterate();

  int32_t GetBackLeftByterate();

  int32_t GetBackRightByterate();

  int32_t GetSurroundByterate();

  int32_t GetTotalByterate();

  int32_t GetFrontTotalLatency();

  int32_t GetFrontLeftTotalLatency();

  int32_t GetFrontRightTotalLatency();

  int32_t GetBackTotalLatency();

  int32_t GetBackLeftTotalLatency();

  int32_t GetBackRightTotalLatency();

  int32_t GetSurroundTotalLatency();

protected:
  void
  OnRemoteVideoSample(const char *uid,
                      const AliRTCSdk::Central::VideoFrame *frame) override;

  void OnRemoteVideoEncodedSample(
      const char *uid, const AliRTCSdk::Central::VideoFrame *frame) override;

  void
  OnDataChannelMsg(const char *uid,
                   AliRTCSdk::Central::AliEngineDataChannelMsg &msg) override;

private:
  void OnTimer1();

  void OnTimer2();

private:
  std::string roomId_;
  std::string userId_;
  Role role_;
  std::string appId_;
  std::string appKey_;
  std::string coreServicePath_;
  std::string logPath_;
  VideoCodec videoCodec_;
  AliRTCSdk::Central::AliRTCEngineInterface *engine_;
  std::shared_ptr<H265Decoder> front_decoder_;
  std::shared_ptr<H265Decoder> front_left_decoder_;
  std::shared_ptr<H265Decoder> front_right_decoder_;
  std::shared_ptr<H265Decoder> back_decoder_;
  std::shared_ptr<H265Decoder> back_left_decoder_;
  std::shared_ptr<H265Decoder> back_right_decoder_;
  std::shared_ptr<H265Decoder> surround_decoder_;
  std::atomic<bool> running_;
  RgbDataCallback rgb_cb_;
  YuvDataCallback yuv_cb_;
  H265DataCallback h265_cb_;
  std::unique_ptr<std::thread> thread1_;
  std::unique_ptr<std::thread> thread2_;

  std::atomic<int64_t> front_frame_num_{0};       //前视帧数
  std::atomic<int64_t> front_left_frame_num_{0};  //左前帧数
  std::atomic<int64_t> front_right_frame_num_{0}; //右前帧数
  std::atomic<int64_t> back_frame_num_{0};        //后视帧数
  std::atomic<int64_t> back_left_frame_num_{0};   //左后帧数
  std::atomic<int64_t> back_right_frame_num_{0};  //右后帧数
  std::atomic<int64_t> surround_frame_num_{0};    //环视帧数

  std::atomic<int64_t> front_framerate_{0};       //前视帧率
  std::atomic<int64_t> front_left_framerate_{0};  //左前帧率
  std::atomic<int64_t> front_right_framerate_{0}; //右前帧率
  std::atomic<int64_t> back_framerate_{0};        //后视帧率
  std::atomic<int64_t> back_left_framerate_{0};   //左后帧率
  std::atomic<int64_t> back_right_framerate_{0};  //右后帧率
  std::atomic<int64_t> surround_framerate_{0};    //环视帧率

  std::atomic<int64_t> front_byte_num_{0};       //前视字节个数
  std::atomic<int64_t> front_left_byte_num_{0};  //左前字节个数
  std::atomic<int64_t> front_right_byte_num_{0}; //右前字节个数
  std::atomic<int64_t> back_byte_num_{0};        //后视字节个数
  std::atomic<int64_t> back_left_byte_num_{0};   //左后字节个数
  std::atomic<int64_t> back_right_byte_num_{0};  //右后字节个数
  std::atomic<int64_t> surround_byte_num_{0};    //环视字节个数
  std::atomic<int64_t> total_byte_num_{0};       //总字节个数

  std::atomic<int64_t> front_byterate_{0};       //前视字节速率
  std::atomic<int64_t> front_left_byterate_{0};  //左前字节速率
  std::atomic<int64_t> front_right_byterate_{0}; //右前字节速率
  std::atomic<int64_t> back_byterate_{0};        //后视字节速率
  std::atomic<int64_t> back_left_byterate_{0};   //左后字节速率
  std::atomic<int64_t> back_right_byterate_{0};  //右后字节速率
  std::atomic<int64_t> surround_byterate_{0};    //环视字节速率
  std::atomic<int64_t> total_byterate_{0};       //总字节速率

  std::atomic<int64_t> front_network_latency_{0};       //前视网络时延
  std::atomic<int64_t> front_left_network_latency_{0};  //左前网络时延
  std::atomic<int64_t> front_right_network_latency_{0}; //右前网络时延
  std::atomic<int64_t> back_network_latency_{0};        //后视网络时延
  std::atomic<int64_t> back_left_network_latency_{0};   //左后网络时延
  std::atomic<int64_t> back_right_network_latency_{0};  //右后网络时延
  std::atomic<int64_t> surround_network_latency_{0};    //环视网络时延

  std::atomic<int64_t> front_process_latency_{0};       //前视处理时延
  std::atomic<int64_t> front_left_process_latency_{0};  //左前处理时延
  std::atomic<int64_t> front_right_process_latency_{0}; //右前处理时延
  std::atomic<int64_t> back_process_latency{0};         //后视处理时延
  std::atomic<int64_t> back_left_process_latency_{0};   //左后处理时延
  std::atomic<int64_t> back_right_process_latency_{0};  //右后处理时延
  std::atomic<int64_t> surround_process_latency_{0};    //环视处理时延

  std::atomic<int64_t> front_timestamp_{0};       //前视时间戳
  std::atomic<int64_t> front_left_timestamp_{0};  //前左时间戳
  std::atomic<int64_t> front_right_timestamp_{0}; //前右时间戳
  std::atomic<int64_t> back_timestamp_{0};        //后视时间戳
  std::atomic<int64_t> back_left_timestamp_{0};   //后左时间戳
  std::atomic<int64_t> back_right_timestamp_{0};  //后右时间戳
  std::atomic<int64_t> surround_timestamp_{0};    //环视时间戳
};
#endif // RTC_CLIENT_H
#include "rtc_client.h"
#include "ras_proto/ras.pb.h"
#include "util.h"
#include <chrono>
#include <sys/time.h>
RtcClient::RtcClient(const std::string &roomId, const std::string &userId,
                     Role role, const std::string &appId,
                     const std::string &appKey,
                     const std::string &coreServicePath, VideoCodec videoCodec,
                     const std::string &logPath)
    : roomId_(roomId), role_(role), appId_(appId), appKey_(appKey),
      coreServicePath_(coreServicePath), logPath_(logPath),
      videoCodec_(videoCodec), engine_(nullptr), front_decoder_(nullptr),
      front_left_decoder_(nullptr), front_right_decoder_(nullptr),
      back_decoder_(nullptr), back_left_decoder_(nullptr),
      back_right_decoder_(nullptr), surround_decoder_(nullptr), running_(false),
      rgb_cb_(nullptr), yuv_cb_(nullptr), h265_cb_(nullptr), thread1_(nullptr),
      thread2_(nullptr) {
  userId_ = "Cockpit-" + userId;
  fprintf(stdout, "RtcClient construct\r\n");
}

RtcClient::~RtcClient() { fprintf(stdout, "RtcClient destruct\r\n"); }

bool RtcClient::Start() {
  fprintf(stdout, "RtcClient start, room id: %s, user id: %s, role: %d\r\n",
          roomId_.c_str(), userId_.c_str(), role_);
  bool expected = false;
  if (!running_.compare_exchange_strong(expected, true)) {
    return false;
  }
  // 创建前解码器
  if (front_decoder_ == nullptr) {
    front_decoder_ = std::make_shared<H265Decoder>("front");
    front_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!front_decoder_->Start()) {
      fprintf(stderr, "front decoder start failed\r\n");
      return false;
    }
  }
  //创建前左解码器
  if (front_left_decoder_ == nullptr) {
    front_left_decoder_ = std::make_shared<H265Decoder>("front_left");
    front_left_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!front_left_decoder_->Start()) {
      fprintf(stderr, "front left decoder start failed\r\n");
      return false;
    }
  }
  //创建前右解码器
  if (front_right_decoder_ == nullptr) {
    front_right_decoder_ = std::make_shared<H265Decoder>("front_right");
    front_right_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!front_right_decoder_->Start()) {
      fprintf(stderr, "front right decoder start failed\r\n");
      return false;
    }
  }
  //创建后解码器
  if (back_decoder_ == nullptr) {
    back_decoder_ = std::make_shared<H265Decoder>("back");
    back_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!back_decoder_->Start()) {
      fprintf(stderr, "back decoder start failed\r\n");
      return false;
    }
  }
  //创建后左解码器
  if (back_left_decoder_ == nullptr) {
    back_left_decoder_ = std::make_shared<H265Decoder>("back_left");
    back_left_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!back_left_decoder_->Start()) {
      fprintf(stderr, "back left decoder start failed\r\n");
      return false;
    }
  }
  //创建后右解码器
  if (back_right_decoder_ == nullptr) {
    back_right_decoder_ = std::make_shared<H265Decoder>("back_right");
    back_right_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!back_right_decoder_->Start()) {
      fprintf(stderr, "back right decoder start failed\r\n");
      return false;
    }
  }
  //创建环视解码器
  if (surround_decoder_ == nullptr) {
    surround_decoder_ = std::make_shared<H265Decoder>("surround");
    surround_decoder_->SetRgbDataCallback(
        [this](const std::string &uid, const uint8_t *rgb, int w, int h) {
          if (rgb_cb_) {
            rgb_cb_(uid, rgb, w, h);
          }
        });
    if (!surround_decoder_->Start()) {
      fprintf(stderr, "surround decoder start failed\r\n");
      return false;
    }
  }
  std::string extra =
      "{\"user_specified_video_observer_codec\":1                                                     \
  }";
  engine_ = AliRTCSdk::Central::CreateAliRTCEngine(
      this, 42000, 45000, logPath_.c_str(), coreServicePath_.c_str(), false,
      extra.c_str());
  if (nullptr == engine_) {
    fprintf(stderr, "rtc engine start failed\r\n");
    return false;
  }
  // 入会配置
  AliRTCSdk::Central::JoinChannelConfig joinConfig;
  joinConfig.channelProfile =
      AliRTCSdk::Central::ChannelProfile::ChannelProfileInteractiveLive;
  if (role_ == Role::Pusher) {
    joinConfig.subscribeMode = AliRTCSdk::Central::SubscribeManually;
    joinConfig.publishMode = AliRTCSdk::Central::PublishAutomatically;
  } else {
    joinConfig.subscribeMode = AliRTCSdk::Central::SubscribeAutomatically;
    joinConfig.publishMode = AliRTCSdk::Central::PublishAutomatically;
  }
  joinConfig.publishAvsyncMode = AliRTCSdk::Central::PublishAvsyncNoDelay;
  joinConfig.subscribeVideoFormat =
      AliRTCSdk::Central::VideoFormat::VideoFormatH264;
  joinConfig.subscribeAudioFormat =
      AliRTCSdk::Central::AudioFormat::AudioFormatPcmBeforMixing;
  joinConfig.isAudioOnly = false;
  engine_->PublishLocalVideoStream(role_ == Role::Pusher);
  engine_->PublishLocalAudioStream(true);
  // 相机配置
  AliRTCSdk::Central::AliEngineVideoEncoderConfiguration videoConfig;
  videoConfig.bitrate = videoCodec_.bitrate;
  videoConfig.dimensions.width = videoCodec_.width;
  videoConfig.dimensions.height = videoCodec_.height;
  videoConfig.frameRate =
      (AliRTCSdk::Central::AliEngineFrameRate)videoCodec_.framerate;
  videoConfig.keyFrameInterval = videoCodec_.gop;
  engine_->SetVideoEncoderConfiguration(videoConfig);
  engine_->SetExternalVideoSource(role_ == Role::Pusher,
                                  AliRTCSdk::Central::VideoSourceCamera,
                                  AliRTCSdk::Central::RenderModeFill);
  engine_->SetExternalAudioSource(true, 16000, 2);
  engine_->SetClientRole(
      AliRTCSdk::Central::AliEngineClientRole::AliEngineClientRoleInteractive);
  AliRTCSdk::Central::AuthInfo authInfo;
  authInfo.appid = appId_.c_str();
  authInfo.channel = roomId_.c_str();
  authInfo.userid = userId_.c_str();
  authInfo.username = userId_.c_str();
  authInfo.nonce = "";
  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  authInfo.timestamp =
      std::chrono::duration_cast<std::chrono::seconds>(duration).count() +
      24 * 60 * 60;
  engine_->GenerateToken(authInfo, appKey_.c_str());
  engine_->GenerateToken(authInfo, "");
  // 入会
  engine_->JoinChannel(authInfo, joinConfig);
  // 开启DataChannel
  std::string param = "{\"data\":{\"enablePubDataChannel\":true,"
                      "\"enableSubDataChannel\":true}}";
  int32_t code = engine_->SetParameter(param.c_str());
  fprintf(stdout, "rtc engine enable data channel, code: %d\r\n", code);
  thread1_.reset(new std::thread(std::bind(&RtcClient::OnTimer1, this)));
  thread2_.reset(new std::thread(std::bind(&RtcClient::OnTimer2, this)));
  return true;
}

void RtcClient::Stop() {
  fprintf(stdout, "RtcClient stop, room id: %s, user id: %s, role: %d\r\n",
          roomId_.c_str(), userId_.c_str(), role_);
  bool expected = true;
  if (!running_.compare_exchange_strong(expected, false)) {
    return;
  }
  if (engine_ != nullptr) {
    // 结束推流
    engine_->PublishLocalVideoStream(false);
    engine_->PublishLocalAudioStream(false);
    // 离会
    engine_->LeaveChannel();
    //销毁SDK
    engine_->Release();
    engine_ = nullptr;
  }
  //销毁前解码器
  if (front_decoder_ != nullptr) {
    front_decoder_->Stop();
    front_decoder_.reset();
  }
  //销毁前左解码器
  if (front_left_decoder_ != nullptr) {
    front_left_decoder_->Stop();
    front_left_decoder_.reset();
  }
  //销毁前右解码器
  if (front_right_decoder_ != nullptr) {
    front_right_decoder_->Stop();
    front_right_decoder_.reset();
  }
  //销毁后解码器
  if (back_decoder_ != nullptr) {
    back_decoder_->Stop();
    back_decoder_.reset();
  }
  //销毁后左解码器
  if (back_left_decoder_ != nullptr) {
    back_left_decoder_->Stop();
    back_left_decoder_.reset();
  }
  //销毁后右解码器
  if (back_right_decoder_ != nullptr) {
    back_right_decoder_->Stop();
    back_right_decoder_.reset();
  }
  //销毁环视解码器
  if (surround_decoder_ != nullptr) {
    surround_decoder_->Stop();
    surround_decoder_.reset();
  }
  if (thread1_ && thread1_->joinable()) {
    thread1_->join();
  }
  if (thread2_ && thread2_->joinable()) {
    thread2_->join();
  }
}

void RtcClient::InputH265(const void *data, size_t len) {
  if (role_ != Role::Pusher || data == nullptr || len <= 0) {
    return;
  }
}

void RtcClient::InputYUV(const void *data, size_t len) {
  if (role_ != Role::Pusher || data == nullptr || len <= 0) {
    return;
  }
  int width = videoCodec_.width;
  int height = videoCodec_.height;
  if (len != width * height * 3 / 2) {
    fprintf(stdout,
            "input data format error, len: %ld, width: %d, height: %d\r\n", len,
            width, height);
    return;
  }
  static int64_t count = 0;
  AliRTCSdk::Central::VideoDataSample sample;
  sample.data = (unsigned char *)data;
  sample.format = AliRTCSdk::Central::VideoDataFormat::VideoDataFormatI420;
  sample.width = width;
  sample.height = height;
  sample.strideY = width;
  sample.strideU = width / 2;
  sample.strideV = width / 2;
  sample.dataLen = len;
  sample.timeStamp = count++ * 1000 / videoCodec_.framerate;
  sample.rotation = 0;
  //输入外部视频数据
  if (engine_) {
    int ret = engine_->PushExternalVideoFrame(
        &sample, AliRTCSdk::Central::VideoSourceCamera);
    fprintf(stdout, "input yuv data, timestamp: %lld, count: %ld, ret: %d\r\n",
            sample.timeStamp, count, ret);
  }
}

void RtcClient::SetRgbDataCallback(RgbDataCallback rgb_cb) { rgb_cb_ = rgb_cb; }

void RtcClient::SetYuvDataCallback(YuvDataCallback yuv_cb) { yuv_cb_ = yuv_cb; }

void RtcClient::SetH265DataCallback(H265DataCallback h265_cb) {
  h265_cb_ = h265_cb;
}

int32_t RtcClient::SendDataChannelMessage(const std::string &msg) {
  static int progress = 0;
  AliRTCSdk::Central::AliEngineDataChannelMsg dataChannelMsg;
  dataChannelMsg.data = (void *)msg.c_str();
  dataChannelMsg.dataLen = msg.length();
  dataChannelMsg.networkTime = Util::TimeMillis();
  dataChannelMsg.progress = progress++;
  dataChannelMsg.type = AliRTCSdk::Central::AliEngineDataChannelProgress;
  return engine_->SendDataChannelMessage(dataChannelMsg);
}

int32_t RtcClient::GetFrontFramerate() { return front_framerate_.load(); }

int32_t RtcClient::GetFrontLeftFramerate() {
  return front_left_framerate_.load();
}

int32_t RtcClient::GetFrontRightFramerate() {
  return front_right_framerate_.load();
}

int32_t RtcClient::GetBackFramerate() { return back_framerate_.load(); }

int32_t RtcClient::GetBackLeftFramerate() {
  return back_left_framerate_.load();
}

int32_t RtcClient::GetBackRightFramerate() {
  return back_right_framerate_.load();
}

int32_t RtcClient::GetSurroundFramerate() { return surround_framerate_.load(); }

int32_t RtcClient::GetFrontByterate() { return front_byterate_.load(); }

int32_t RtcClient::GetFrontLeftByterate() {
  return front_left_byterate_.load();
}

int32_t RtcClient::GetFrontRightByterate() {
  return front_right_byterate_.load();
}

int32_t RtcClient::GetBackByterate() { return back_byterate_.load(); }

int32_t RtcClient::GetBackLeftByterate() { return back_left_byterate_.load(); }

int32_t RtcClient::GetBackRightByterate() {
  return back_right_byterate_.load();
}

int32_t RtcClient::GetSurroundByterate() { return surround_byterate_.load(); }

int32_t RtcClient::GetTotalByterate() { return total_byterate_.load(); }

int32_t RtcClient::GetFrontTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> front_decoder = front_decoder_;
  if (front_decoder) {
    decode_latency = front_decoder->GetDecodeLatency();
  }
  return front_process_latency_ + front_network_latency_ + decode_latency +
         RENDER_LATENCY;
}

int32_t RtcClient::GetFrontLeftTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> front_left_decoder = front_left_decoder_;
  if (front_left_decoder) {
    decode_latency = front_left_decoder->GetDecodeLatency();
  }
  return front_left_process_latency_ + front_left_network_latency_ +
         decode_latency + RENDER_LATENCY;
}

int32_t RtcClient::GetFrontRightTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> front_right_decoder = front_right_decoder_;
  if (front_right_decoder) {
    decode_latency = front_right_decoder->GetDecodeLatency();
  }
  return front_right_process_latency_ + front_right_network_latency_ +
         decode_latency + RENDER_LATENCY;
}

int32_t RtcClient::GetBackTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> back_decoder = back_decoder_;
  if (back_decoder) {
    decode_latency = back_decoder->GetDecodeLatency();
  }
  return back_process_latency + back_network_latency_ + decode_latency +
         RENDER_LATENCY;
}

int32_t RtcClient::GetBackLeftTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> back_left_decoder = back_left_decoder_;
  if (back_left_decoder) {
    decode_latency = back_left_decoder->GetDecodeLatency();
  }
  return back_left_process_latency_ + back_left_network_latency_ +
         decode_latency + RENDER_LATENCY;
}

int32_t RtcClient::GetBackRightTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> back_right_decoder = back_right_decoder_;
  if (back_right_decoder) {
    decode_latency = back_right_decoder->GetDecodeLatency();
  }
  return back_right_process_latency_ + back_right_network_latency_ +
         decode_latency + RENDER_LATENCY;
}

int32_t RtcClient::GetSurroundTotalLatency() {
  int32_t decode_latency = 0;
  std::shared_ptr<H265Decoder> surround_decoder = surround_decoder_;
  if (surround_decoder) {
    decode_latency = surround_decoder->GetDecodeLatency();
  }
  return surround_process_latency_ + surround_network_latency_ +
         decode_latency + RENDER_LATENCY;
}

void RtcClient::OnRemoteVideoSample(
    const char *uid, const AliRTCSdk::Central::VideoFrame *frame) {
  if (role_ != Role::Puller || uid == nullptr || frame == nullptr ||
      frame->frame.h264 == nullptr) {
    return;
  }
  if (frame->type == AliRTCSdk::Central::VideoFrameType::VideoFrameH264) {
    AliRTCSdk::Central::VideoH264Frame *h264Frame = frame->frame.h264;
    std::string UserId = uid;
    int W = h264Frame->width;
    int H = h264Frame->height;
    const char *Y = h264Frame->buf_;
    const char *U = Y + W * H;
    const char *V = U + W * H / 4;
    if (yuv_cb_) {
      yuv_cb_(UserId, Y, U, V, W, H);
    }
  }
}

void RtcClient::OnRemoteVideoEncodedSample(
    const char *uid, const AliRTCSdk::Central::VideoFrame *frame) {
  if (role_ != Role::Puller || uid == nullptr || frame == nullptr ||
      frame->frame.h264 == nullptr) {
    return;
  }
  if (frame->type == AliRTCSdk::Central::VideoFrameType::VideoFrameH264Nalu) {
    AliRTCSdk::Central::VideoH264Frame *h264Frame = frame->frame.h264;
    const char *data = h264Frame->buf_;
    unsigned int length = h264Frame->bufSize_;
    int width = h264Frame->width;
    int height = h264Frame->height;
    if (strcasecmp(uid, "front") == 0) {
      front_frame_num_++;
      front_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (front_decoder_ != nullptr) {
        //送入前解码器
        front_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else if (strcasecmp(uid, "front_left") == 0) {
      front_left_frame_num_++;
      front_left_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (front_left_decoder_ != nullptr) {
        //送入前左解码器
        front_left_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else if (strcasecmp(uid, "front_right") == 0 &&
               front_right_decoder_ != nullptr) {
      front_right_frame_num_++;
      front_right_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      //送入前右解码器
      front_right_decoder_->InputFrame((const uint8_t *)data, length);
    } else if (strcasecmp(uid, "back") == 0) {
      back_frame_num_++;
      back_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (back_decoder_ != nullptr) {
        //送入后解码器
        back_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else if (strcasecmp(uid, "back_left") == 0) {
      back_left_frame_num_++;
      back_left_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (back_left_decoder_ != nullptr) {
        //送入后左解码器
        back_left_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else if (strcasecmp(uid, "back_right") == 0) {
      back_right_frame_num_++;
      back_right_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (back_right_decoder_ != nullptr) {
        //送入后右解码器
        back_right_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else if (strcasecmp(uid, "surround") == 0) {
      surround_frame_num_++;
      surround_byte_num_ += length;
      total_byte_num_ += length;
      if (h265_cb_) {
        h265_cb_(uid, data, length, width, height);
      }
      if (surround_decoder_ != nullptr) {
        //送入环视解码器
        surround_decoder_->InputFrame((const uint8_t *)data, length);
      }
    } else {
      fprintf(stderr, "unknown uid: %s\r\n", uid);
    }
  }
}

void RtcClient::OnDataChannelMsg(
    const char *uid, AliRTCSdk::Central::AliEngineDataChannelMsg &msg) {
  int64_t now = Util::TimeMillis();
  if (role_ == Role::Puller) {
    std::string payload((char *)msg.data, msg.dataLen);
    ras::RasResponseVehiclePongStruct struct_ras_response_vehicle_pong;
    if (struct_ras_response_vehicle_pong.ParseFromString(payload)) {
      int32_t sequence = struct_ras_response_vehicle_pong.sequence();
      int64_t timestamp = struct_ras_response_vehicle_pong.timestamp();
      std::string vehicle_id = struct_ras_response_vehicle_pong.vehicle_id();
      std::string camera_name = struct_ras_response_vehicle_pong.camera_name();
      std::string cockpit_id = struct_ras_response_vehicle_pong.cockpit_id();
      int32_t process_latency =
          struct_ras_response_vehicle_pong.process_latency();
      if (vehicle_id == roomId_ && cockpit_id == userId_) {
        if (camera_name == "front") {
          front_process_latency_ = process_latency;
          if (now - front_timestamp_ >= WINDOW_SIZE) {
            front_network_latency_ = (now - timestamp) / 2;
            front_timestamp_ = now;
          } else {
            front_network_latency_ =
                std::max(front_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "front_left") {
          front_left_process_latency_ = process_latency;
          if (now - front_left_timestamp_ >= WINDOW_SIZE) {
            front_left_network_latency_ = (now - timestamp) / 2;
            front_left_timestamp_ = now;
          } else {
            front_left_network_latency_ = std::max(
                front_left_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "front_right") {
          front_right_process_latency_ = process_latency;
          if (now - front_right_timestamp_ >= WINDOW_SIZE) {
            front_right_network_latency_ = (now - timestamp) / 2;
            front_right_timestamp_ = now;
          } else {
            front_right_network_latency_ = std::max(
                front_right_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "back") {
          back_process_latency = process_latency;
          if (now - back_timestamp_ >= WINDOW_SIZE) {
            back_network_latency_ = (now - timestamp) / 2;
            back_timestamp_ = now;
          } else {
            back_network_latency_ =
                std::max(back_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "back_left") {
          back_left_process_latency_ = process_latency;
          if (now - back_left_timestamp_ >= WINDOW_SIZE) {
            back_left_network_latency_ = (now - timestamp) / 2;
            back_left_timestamp_ = now;
          } else {
            back_left_network_latency_ = std::max(
                back_left_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "back_right") {
          back_right_process_latency_ = process_latency;
          if (now - back_right_timestamp_ >= WINDOW_SIZE) {
            back_right_network_latency_ = (now - timestamp) / 2;
            back_right_timestamp_ = now;
          } else {
            back_right_network_latency_ = std::max(
                back_right_network_latency_.load(), (now - timestamp) / 2);
          }
        } else if (camera_name == "surround") {
          surround_process_latency_ = process_latency;
          if (now - surround_timestamp_ >= WINDOW_SIZE) {
            surround_network_latency_ = (now - timestamp) / 2;
            surround_timestamp_ = now;
          } else {
            surround_network_latency_ = std::max(
                surround_network_latency_.load(), (now - timestamp) / 2);
          }
        } else {
          fprintf(stdout, "unknown camera name: %s\r\n", camera_name.c_str());
        }
      }
    } else {
      fprintf(stderr, "RasResponseVehiclePongStruct deserialize failed\r\n");
    }
  }
}

void RtcClient::OnTimer1() {
  while (running_.load()) {
    front_framerate_ = front_frame_num_.exchange(0);
    front_left_framerate_ = front_left_frame_num_.exchange(0);
    front_right_framerate_ = front_right_frame_num_.exchange(0);
    back_framerate_ = back_frame_num_.exchange(0);
    back_left_framerate_ = back_left_frame_num_.exchange(0);
    back_right_framerate_ = back_right_frame_num_.exchange(0);
    surround_framerate_ = surround_frame_num_.exchange(0);

    front_byterate_ = front_byte_num_.exchange(0);
    front_left_byterate_ = front_left_byte_num_.exchange(0);
    front_right_byterate_ = front_right_byte_num_.exchange(0);
    back_byterate_ = back_byte_num_.exchange(0);
    back_left_byterate_ = back_left_byte_num_.exchange(0);
    back_right_byterate_ = back_right_byte_num_.exchange(0);
    surround_byterate_ = surround_byte_num_.exchange(0);
    total_byterate_ = total_byte_num_.exchange(0);

    Util::Sleep(1000);
  }
}

void RtcClient::OnTimer2() {
  while (running_.load()) {
    if (role_ == Role::Puller) {
      {
        //周期性发送PING报文
        ras::RasRequestCockpitPingStruct struct_ras_request_cockpit_ping;
        struct_ras_request_cockpit_ping.set_sequence(0);
        struct_ras_request_cockpit_ping.set_timestamp(Util::TimeMillis());
        struct_ras_request_cockpit_ping.set_vehicle_id(roomId_);
        struct_ras_request_cockpit_ping.set_camera_name("");
        struct_ras_request_cockpit_ping.set_cockpit_id(userId_);
        std::string message;
        //序列化
        if (struct_ras_request_cockpit_ping.SerializeToString(&message)) {
          int32_t code = SendDataChannelMessage(message);
          if (code != 0) {
            fprintf(stderr, "send data channel msg failed, code: %d\r\n", code);
          }
        }
      }
    }
    Util::Sleep(SLEEP_TIME);
  }
}
#include "reader.h"
#include "rtc_client.h"
#include "util.h"
#include <atomic>
#include <csignal>
#define APP_ID "2d42049e-4c28-4128-939b-4deeaace06e1"
#define APP_KEY "6bfa4d989c5ca237e500a9ce101432e7"
std::atomic<bool> g_exit(false);

void handle_sigint(int sig) {
  fprintf(stdout, "收到信号 %d，准备退出...\r\n", sig);
  g_exit = true;
}

int main(int argc, char *argv[]) {
  if (9 != argc) {
    fprintf(stderr,
            "Usage: %s <RoomId> <UserId> <CoreServicePath> <YuvFilePath> "
            "<Width> <Height> <FrameRate> <Bitrate>\r\n",
            argv[0]);
    return -1;
  }

  AliRTCSdk::Central::SetLogLevel(AliRTCSdk::Central::LogLevelInfo, true);

  std::string roomId = argv[1];
  std::string userId = argv[2];
  // std::string coreServicePath = argv[3];
  std::string coreServicePath = "/home/quxiaohui/workspace/CockpitDemo/Cpp/"
                                "Release-7.5.1/lib/AliRtcCoreService";
  // std::string filePath = argv[4];
  std::string filePath = "/home/quxiaohui/workspace/ras/cam_front_120.yuv";
  int32_t width = std::stod(argv[5]);
  int32_t height = std::stod(argv[6]);
  int32_t frameRate = std::stod(argv[7]);
  int32_t bitRate = std::stod(argv[8]);

  fprintf(stdout,
          "RoomId: %s, UserId: %s, CoreFilePath: %s, FilePath: %s, Width: "
          "%d, Height: %d, FrameRate: %d, Bitrate: %d Kbps\r\n",
          roomId.c_str(), userId.c_str(), coreServicePath.c_str(),
          filePath.c_str(), width, height, frameRate, bitRate);

  VideoCodec videoCodec;
  videoCodec.width = width;
  videoCodec.height = height;
  videoCodec.framerate = frameRate;
  videoCodec.bitrate = bitRate;

  RtcClient *client = new RtcClient(
      roomId, userId, Role::Pusher, APP_ID, APP_KEY, coreServicePath,
      videoCodec, "/home/quxiaohui/workspace/CockpitDemo/build/pusher_log");
  client->Start();

  auto lambda = [=](const char *data, int size) {
    client->InputYUV(data, size);
  };

  Reader *reader = new YUVReader(filePath, frameRate, width, height);
  reader->SetDataCallback(lambda);
  reader->Start();

  // 注册信号处理函数，捕获退出信号
  signal(SIGINT, handle_sigint);

  while (!g_exit.load()) {
    Util::Sleep(1000);
  }

  if (reader) {
    reader->Stop();
    delete reader;
    reader = NULL;
  }

  if (client) {
    client->Stop();
    delete client;
    client = NULL;
  }

  return 0;
}
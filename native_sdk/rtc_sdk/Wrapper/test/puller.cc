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
  if (4 != argc) {
    fprintf(stderr, "Usage: %s <RoomId> <UserId> <CoreServicePath>\r\n",
            argv[0]);
    return -1;
  }

  AliRTCSdk::Central::SetLogLevel(AliRTCSdk::Central::LogLevelInfo, true);

  std::string roomId = argv[1];
  std::string userId = argv[2];
  // std::string coreServicePath = argv[3];
  std::string coreServicePath = "/home/quxiaohui/workspace/CockpitDemo/Cpp/"
                                "Release-7.5.1/lib/AliRtcCoreService";

  fprintf(stdout, "RoomId: %s, UserId: %s, CoreFilePath: %s\r\n",
          roomId.c_str(), userId.c_str(), coreServicePath.c_str());

  auto lambda = [](const std::string &UID, const char *Y, const char *U,
                   const char *V, int32_t W, int32_t H) {
    static int count = 0;
    fprintf(stdout, "YUV Data Callback, UID: %s, W: %d, H: %d, Count: %d\r\n",
            UID.c_str(), W, H, count++);
  };
  RtcClient *client = new RtcClient(
      roomId, userId, Role::Puller, APP_ID, APP_KEY, coreServicePath,
      VideoCodec(), "/home/quxiaohui/workspace/CockpitDemo/build/puller_log");
  client->SetYuvDataCallback(lambda);
  client->Start();

  // 注册信号处理函数，捕获退出信号
  signal(SIGINT, handle_sigint);

  while (!g_exit.load()) {
    Util::Sleep(1000);
  }

  if (client) {
    client->Stop();
    delete client;
    client = NULL;
  }

  return 0;
}
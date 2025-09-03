#ifndef _G29_H_
#define _G29_H_

#include <iostream>
#include <vector>
#include <list>
#include <cstdint>
#include <atomic>
#include <thread>
#include <functional>
#include <condition_variable>
#include <mutex>

#include <hidapi.h>

#include "g29.state.h"
#include "g29.key.h"
#include "g29.event.h"


namespace logitechg29 {
    
class G29 {
private:
    static constexpr uint16_t VendorId = 0x046d;
    static constexpr uint16_t ProductId = 0xc24f;
    static constexpr wchar_t ProductName[] = L"G29 Driving Force Racing Wheel";

    static constexpr int MaxInputReportSize = 64;
    static constexpr int MaxEventSize = 100;
    static constexpr int KeyDownInterval = 100;
    static constexpr int KeyHoldInterval = 500;
    static constexpr int HidConnectRetryInterval = 5000;
    static constexpr int HidReadTimeout = 10;

public:

    static int init();
    static int destroy();
    static bool is_connected();
    static bool has_state();
    static State get_state();
    static bool has_event();
    static std::list<Event> get_events();

private:
    static int connect();
    static void disconnect();
    static void start_loop();
    static void stop_loop();
    static void forever_loop();
    static void process_state(bool has_new_state);
    static void push_event(const Event &event);

private:
    static bool initialized_;
    static hid_device *device_;
    static State pre_state_;
    static State state_;
    static std::thread loop_thread_;
    static bool terminate_loop_thread_;
    static std::condition_variable terminate_loop_thread_cv_;
    static std::mutex lock_;
    static bool has_state_;
    static std::vector<KeyState> keystates_;
    static std::list<Event> events_;
};

}

#endif
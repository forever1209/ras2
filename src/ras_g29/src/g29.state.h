#ifndef _G29_STATE_H_
#define _G29_STATE_H_

#include <cstdint>
#include <chrono>
#include <vector>

#include "g29.key.h"

namespace logitechg29 {

    struct State {
    private:
        static constexpr uint8_t kMaskDpad = 0x0f;
        static constexpr uint8_t kMaskX = 0x10;
        static constexpr uint8_t kMaskSquare = 0x20;
        static constexpr uint8_t kMaskCircle = 0x40;
        static constexpr uint8_t kMaskTriangle = 0x80;

        static constexpr uint8_t kShiftX = 4;
        static constexpr uint8_t kShiftSquare = 5;
        static constexpr uint8_t kShiftCircle = 6;
        static constexpr uint8_t kShiftTriangle = 7;

        static constexpr uint8_t kMaskR1 = 0x01;
        static constexpr uint8_t kMaskL1 = 0x02;
        static constexpr uint8_t kMaskR2 = 0x04;
        static constexpr uint8_t kMaskL2 = 0x08;
        static constexpr uint8_t kMaskShare = 0x10;
        static constexpr uint8_t kMaskOptions = 0x20;
        static constexpr uint8_t kMaskR3 = 0x40;
        static constexpr uint8_t kMaskL3 = 0x80;

        static constexpr uint8_t kShiftR1 = 0;
        static constexpr uint8_t kShiftL1 = 1;
        static constexpr uint8_t kShiftR2 = 2;
        static constexpr uint8_t kShiftL2 = 3;
        static constexpr uint8_t kShiftShare = 4;
        static constexpr uint8_t kShiftOptions = 5;
        static constexpr uint8_t kShiftR3 = 6;
        static constexpr uint8_t kShiftL3 = 7;

        static constexpr uint8_t kMaskGear = 0x7f;
        static constexpr uint8_t kMaskPlus = 0x80;
        static constexpr uint8_t kShiftPlus = 7;

        static constexpr uint8_t kMaskMinus = 0x01;
        static constexpr uint8_t kMaskRedRotaryRight = 0x02;
        static constexpr uint8_t kMaskRedRotaryLeft = 0x04;
        static constexpr uint8_t kMaskRedRotaryCenter = 0x08;
        static constexpr uint8_t kMaskPlaystation = 0x10;

        static constexpr uint8_t kShiftMinus = 0;
        static constexpr uint8_t kShiftRotaryRight = 1;
        static constexpr uint8_t kShiftRotaryLeft = 2;
        static constexpr uint8_t kShiftRotaryCenter = 3;
        static constexpr uint8_t kShiftPlaystation = 4;
    
    public:
        static constexpr int KeyUp = 0;
        static constexpr int KeyDown = 1;
    
        int8_t dpad = 0;
        int8_t dpad_up = 0;
        int8_t dpad_down = 0;
        int8_t dpad_left = 0;
        int8_t dpad_right = 0;

        int8_t x = 0;
        int8_t square = 0;
        int8_t circle = 0;
        int8_t triangle = 0;
        
        int8_t l1 = 0;
        int8_t l2 = 0;
        int8_t l3 = 0;
        int8_t r1 = 0;
        int8_t r2 = 0;
        int8_t r3 = 0;

        int8_t plus = 0;
        int8_t minus = 0;

        int8_t share = 0;
        int8_t options = 0;
        int8_t playstation = 0;

        int8_t rotary_left = 0;
        int8_t rotary_right = 0;
        int8_t rotary_center = 0;

        int8_t gear = 0;

        float wheel = 0.0;
        float accelerator = 0.0;
        float brake = 0.0;
        float clutch = 0.0;

        std::int64_t timestamp = 0;
        std::vector<uint8_t> raw_data;

        State() {};
        State(const std::vector<uint8_t> &data);

        int get_int_value(Key key) const;
        float get_float_value(Key key) const;
    };

};

#endif
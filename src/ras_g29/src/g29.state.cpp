#include <chrono>
#include <thread>

#include "g29.state.h"

namespace logitechg29 {


State:: State(const std::vector<uint8_t> &data) {
    timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    raw_data = data;

    dpad =       ((raw_data[0] & kMaskDpad) + 1) % 9;
    dpad_up =    (dpad == 1 || dpad == 2 || dpad == 8) ? 1 : 0;
    dpad_right = (dpad == 2 || dpad == 3 || dpad == 4) ? 1 : 0;
    dpad_down =  (dpad == 4 || dpad == 5 || dpad == 6) ? 1 : 0;
    dpad_left =  (dpad == 6 || dpad == 7 || dpad == 8) ? 1 : 0;

    x =      ((raw_data[0] & kMaskX) >> kShiftX);
    square = ((raw_data[0] & kMaskSquare) >> kShiftSquare);
    circle = ((raw_data[0] & kMaskCircle) >> kShiftCircle);
    triangle = ((raw_data[0] & kMaskTriangle) >> kShiftTriangle);

    l1 = ((raw_data[1] & kMaskL1) >> kShiftL1);
    l2 = ((raw_data[1] & kMaskL2) >> kShiftL2);
    l3 = ((raw_data[1] & kMaskL3) >> kShiftL3);
    r1 = ((raw_data[1] & kMaskR1) >> kShiftR1);
    r2 = ((raw_data[1] & kMaskR2) >> kShiftR2);
    r3 = ((raw_data[1] & kMaskR3) >> kShiftR3);

    share = ((raw_data[1] & kMaskShare) >> kShiftShare);
    options = ((raw_data[1] & kMaskOptions) >> kShiftOptions);
    playstation = ((raw_data[3] & kMaskPlaystation) >> kShiftPlaystation);
    plus = ((raw_data[2] & kMaskPlus) >> kShiftPlus);
    minus = ((raw_data[3] & kMaskMinus) >> kShiftMinus);

    rotary_right = ((raw_data[3] & kMaskRedRotaryRight) >> kShiftRotaryRight);
    rotary_left = ((raw_data[3] & kMaskRedRotaryLeft) >> kShiftRotaryLeft);
    rotary_center = ((raw_data[3] & kMaskRedRotaryCenter) >> kShiftRotaryCenter);

    switch(raw_data[2] & kMaskGear)
    {
    case 0: gear = 0; break;
    case 1: gear = 1; break;
    case 2: gear = 2; break;
    case 4: gear = 3; break;
    case 8: gear = 4; break;
    case 16: gear = 5; break;
    case 32: gear = 6; break;
    case 64: gear = 7; break;
    default: gear = 0; break;
    }
    
    wheel = ((int)raw_data[4] | ((int)raw_data[5] << 8)) / (float)0xffff;
    accelerator = (0xff - raw_data[6]) / (float)0xff;
    brake = (0xff - raw_data[7]) / (float)0xff;
    clutch = (0xff - raw_data[8]) / (float)0xff;
}

int State::get_int_value(Key key) const { 
    switch (key)
    {
    case Key::DpadUp: return dpad_up;
    case Key::DpadDown: return dpad_down;
    case Key::DpadLeft: return dpad_left;
    case Key::DpadRight: return dpad_right;

    case Key::X: return x;
    case Key::Square: return square;
    case Key::Circle: return circle;
    case Key::Triangle: return triangle;

    case Key::L1: return l1;
    case Key::L2: return l2;
    case Key::L3: return l3;
    case Key::R1: return r1;
    case Key::R2: return r2;
    case Key::R3: return r3;

    case Key::Plus: return plus;
    case Key::Minus: return minus;
    case Key::Share: return share;
    case Key::Options: return options;
    case Key::Playstation: return playstation;

    case Key::RotaryLeft: return rotary_left;
    case Key::RotaryRight: return rotary_right;
    case Key::RotaryCenter: return rotary_center;

    case Key::Gear: return gear;
    default: return 0;
    }

}

float State::get_float_value(Key key) const  {
    switch (key)
    {
    case Key::Wheel: return wheel;
    case Key::Accelerator: return accelerator;
    case Key::Brake: return brake;
    case Key::Clutch: return clutch;
    default: return 0.0;
    }
}

}
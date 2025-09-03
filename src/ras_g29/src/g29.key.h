#ifndef _G29_KEY_H_
#define _G29_KEY_H_

namespace logitechg29 {

enum class Key:int {
    DpadUp,
    DpadDown,
    DpadLeft,
    DpadRight,

    X,
    Square,
    Circle,
    Triangle,

    L1,
    L2,
    L3,
    R1,
    R2,
    R3,

    Plus,
    Minus,
    Share,
    Options,
    Playstation,

    RotaryLeft,
    RotaryRight,
    RotaryCenter,

    Gear,
    
    Wheel,
    Accelerator,
    Brake,
    Clutch,
};


struct KeyState {
    enum class State:int {
        KeyUp = 0,
        KeyDown = 1,
        KeyHold = 2,
    };

    KeyState(Key key_) {
        key = key_;
        timestamp = 0;
        state = State::KeyUp;
    };
    
    int64_t timestamp;
    State state;
    Key key;
};

}

#endif
#ifndef _G29_EVENT_H_
#define _G29_EVENT_H_

#include <cstdint>
#include <iostream>
#include <type_traits>

#include "g29.key.h"

namespace logitechg29 {

class Event {
public:
    enum class Type:int {
        KeyUp,
        KeyDown,
    };

    Event(Type type, Key key) {
        type_ = type;
        key_ = key;
    };
    static std::string typeToString(Type type) {
        switch(type) {
            case Type::KeyUp:      return "KeyUp";
            case Type::KeyDown:    return "KeyDown";
            default:              return "Unknown";
        }
    }
    template<typename T,
        typename = std::enable_if_t<std::is_integral<T>::value || std::is_floating_point<T>::value>
    >
    Event(Type type, Key key, T value)
    {
        type_ = type;
        key_ = key;
        if(std::is_integral<T>::value) {
            int_value_ = static_cast<int>(value);
        } else {
            float_value_ = static_cast<float>(value);
        }
    }

    Type type() { return type_; };
    Key key() { return key_; };

    int int_value() { return int_value_; };
    float float_value() { return float_value_; };

private:
    Type type_;
    Key key_;
    union
    {
        int int_value_;
        float float_value_;
    };
    
};

};

#endif
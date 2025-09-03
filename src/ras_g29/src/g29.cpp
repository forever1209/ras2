#include "g29.h"

namespace logitechg29
{
    bool G29::initialized_ = false;
    hid_device *G29::device_ = nullptr;
    State G29::pre_state_;
    State G29::state_;
    std::thread G29::loop_thread_;
    bool G29::terminate_loop_thread_ = true;
    std::condition_variable G29::terminate_loop_thread_cv_;
    std::mutex G29::lock_;
    bool G29::has_state_ = false;
    std::vector<KeyState> G29::keystates_;
    std::list<Event> G29::events_;

    // public functions

    int G29::init()
    {
        std::lock_guard lg(lock_);

        if (initialized_)
        {
            return 0;
        }
        initialized_ = true;
        has_state_ = false;
        keystates_.clear();
        events_.clear();

        // buttons
        Key keys[] = {
            Key::DpadUp,
            Key::DpadDown,
            Key::DpadLeft,
            Key::DpadRight,
            Key::X,
            Key::Square,
            Key::Circle,
            Key::Triangle,
            Key::L1,
            Key::L2,
            Key::L3,
            Key::R1,
            Key::R2,
            Key::R3,
            Key::Plus,
            Key::Minus,
            Key::Share,
            Key::Options,
            Key::Playstation,
            Key::RotaryLeft,
            Key::RotaryRight,
            Key::RotaryCenter,
        };

        for (Key key : keys)
        {
            keystates_.push_back(KeyState(key));
        }

        start_loop();
        return 0;
    }

    int G29::destroy()
    {
        std::lock_guard lg(lock_);

        stop_loop();
        disconnect();

        initialized_ = false;
        has_state_ = false;
        keystates_.clear();
        events_.clear();
        return 0;
    }

    bool G29::is_connected()
    {
        std::lock_guard lg(lock_);
        return device_ != nullptr;
    }

    bool G29::has_state()
    {
        std::lock_guard lg(lock_);
        return has_state_;
    }

    State G29::get_state()
    {
        std::lock_guard lg(lock_);
        has_state_ = false;
        return state_;
    }

    bool G29::has_event()
    {
        std::lock_guard lg(lock_);
        return events_.size() > 0;
    }
    
    std::list<Event> G29::get_events()
    {
        std::lock_guard lg(lock_);
        std::list<Event> ret;
        ret.swap(events_);
        return ret;
    }

    // private functions

    int G29::connect()
    {
        if (hid_init() < 0)
        {
            std::cerr << "hid_init failed" << std::endl;
            return -1;
        }

        std::string g29_dev_path = "";
        hid_device_info *dev_info_list = hid_enumerate(VendorId, 0);
        for (hid_device_info *dev_info = dev_info_list; dev_info != nullptr; dev_info = dev_info->next)
        {
            if (dev_info->vendor_id == VendorId &&
                (dev_info->product_id == ProductId && !wcscmp(dev_info->product_string, ProductName)) &&
                (dev_info->interface_number == 0 || dev_info->usage_page == 1))
            {
                g29_dev_path = dev_info->path;
                break;
            }
        }

        hid_free_enumeration(dev_info_list);

        if (g29_dev_path == "")
        {
            std::cerr << "G29 device not found" << std::endl;
            return -1;
        }
        
        device_ = hid_open_path(g29_dev_path.c_str());
        if (device_ == nullptr)
        {
            std::cerr << "hid_open_path "<<g29_dev_path <<" failed" << std::endl;
            return -1;
        }

        return 0;
    }

    void G29::disconnect()
    {
        if (device_ != nullptr)
        {
            hid_close(device_);
        }
        device_ = nullptr;
    }

    // a infinite loop that reads input report from the device
    void G29::forever_loop()
    {
        // read_buffer is used to read input reports from the device
        std::vector<uint8_t> read_buffer(MaxInputReportSize);
        while (true)
        {
            lock_.lock();
            // terminate_loop_thread_ is set to true when destroy() is called
            if (terminate_loop_thread_)
            {
                lock_.unlock();
                break;
            }

            // connect() is called when device_ is nullptr
            if (device_ == nullptr)
            {
                // wait for ConnectionRetryInterval milliseconds before retrying
                if (connect() < 0)
                {
                    lock_.unlock();
                    
                    std::unique_lock ul(lock_);
                    // terminate_loop_thread_cv_ is notified when destroy() is called
                    terminate_loop_thread_cv_.wait_for(ul, std::chrono::milliseconds(HidConnectRetryInterval));
                    continue;
                }
            }

            // copy device_ to a local variable so that it can be used without holding the lock
            hid_device *device = device_;
            lock_.unlock();

            // blocking read
            int length = hid_read_timeout(device, read_buffer.data(), read_buffer.size(), HidReadTimeout);

            lock_.lock();
            // device_ may have changed while we were reading
            if (device != device_)
            {
                lock_.unlock();
                continue;
            }

            // length is the number of bytes read
            if (length >= 0)
            {
                if (length > 0)
                {
                    State new_state = State(read_buffer);
                    has_state_ = true;
                    pre_state_ = state_;
                    state_ = new_state;
                    process_state(true);
                }
                else
                {
                    process_state(false);
                }
            }
            else
            {
                std::cerr << "hid_read_timeout failed" << std::endl;
                disconnect();
            }
            lock_.unlock();
        }
    }

    void G29::start_loop()
    {
        terminate_loop_thread_ = false;
        loop_thread_ = std::thread(G29::forever_loop);
        loop_thread_.detach();
    }

    void G29::stop_loop()
    {
        terminate_loop_thread_ = true;
        terminate_loop_thread_cv_.notify_all();
        if (loop_thread_.get_id() != std::this_thread::get_id() && loop_thread_.joinable())
        {
            loop_thread_.join();
        }
        loop_thread_ = std::thread();
    }

    void G29::push_event(const Event &event)
    {
        if (events_.size() > MaxEventSize)
        {
            events_.erase(events_.begin());
        }
        events_.push_back(event);
    }

    void G29::process_state(bool has_new_state)
    {
        // process butons
        int64_t timestamp;
        if (has_new_state)
        {
            timestamp = state_.timestamp;

            if (pre_state_.gear != state_.gear)
            {
                auto event = Event(Event::Type::KeyDown, Key::Gear, state_.gear);
                push_event(event);
            }

            Key keys[] = {
                Key::Wheel,
                Key::Accelerator,
                Key::Brake,
                Key::Clutch,
            };
            for (Key key: keys)
            {
                float pre_value = pre_state_.get_float_value(key);
                float value = state_.get_float_value(key);
                if (pre_value != value)
                {
                    auto event = Event(Event::Type::KeyDown, key, value);
                    push_event(event);
                }
            }
        }
        else
        {
            timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        }

        for (KeyState &keystate : keystates_)
        {
            int new_value = state_.get_int_value(keystate.key);
            auto time_diff = timestamp - keystate.timestamp;
            switch (keystate.state)
            {
            case KeyState::State::KeyUp:
                if (new_value == State::KeyDown)
                {
                    keystate.timestamp = timestamp;
                    keystate.state = KeyState::State::KeyDown;
                    auto event = Event(Event::Type::KeyDown, keystate.key);
                    push_event(event);
                }
                break;
            case KeyState::State::KeyDown:
                if (new_value == State::KeyDown)
                {
                    if (time_diff > KeyHoldInterval)
                    {
                        keystate.timestamp = timestamp;
                        keystate.state = KeyState::State::KeyHold;
                    }
                }
                else
                {
                    keystate.state = KeyState::State::KeyUp;
                    auto event = Event(Event::Type::KeyUp, keystate.key);
                    push_event(event);
                }
                break;
            case KeyState::State::KeyHold:
                if (new_value == State::KeyDown)
                {
                    if (time_diff > KeyDownInterval)
                    {
                        keystate.timestamp = timestamp;
                        auto event = Event(Event::Type::KeyDown, keystate.key);
                        push_event(event);
                    }
                }
                else
                {
                    keystate.state = KeyState::State::KeyUp;
                    auto event = Event(Event::Type::KeyUp, keystate.key);
                    push_event(event);
                }
                break;
            default:
                break;
            }
        }
    }

}
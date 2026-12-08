// SPDX-License-Identifier: MIT
// Front-panel LED control through a SAA7164 GPIO line.
#pragma once

#include "led_config.h"
#include "saa7164.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace gvmvphz {

struct LedConfig {
    LedMode mode = LedMode::Off;
    int unit = -1;          // extension unit that owns the GPIO (see docs)
    int pin = -1;           // GPIO number
    bool active_low = false;
    bool Usable() const { return mode != LedMode::Off && unit >= 0 && pin >= 0; }
};

class LedController {
public:
    LedController() = default;
    ~LedController() { Detach(); }
    LedController(const LedController &) = delete;
    LedController &operator=(const LedController &) = delete;

    // Starts the LED worker for an opened device. No-op when the config is not usable.
    void Attach(saa7164::Client *client, const LedConfig &cfg);
    // Stops the worker and turns the LED off.
    void Detach();

    void SetStreaming(bool streaming) { streaming_.store(streaming); Wake(); }
    void SetLocked(bool locked) { locked_.store(locked); Wake(); }
    bool active() const { return active_; }

private:
    void Loop();
    void Write(bool on);
    void Wake();

    saa7164::Client *client_ = nullptr;
    LedConfig cfg_;
    bool active_ = false;
    std::atomic<bool> running_{false};
    std::atomic<bool> streaming_{false};
    std::atomic<bool> locked_{false};
    std::mutex mu_;
    std::condition_variable cv_;
    std::thread thread_;
    int last_state_ = -1;
};

} // namespace gvmvphz

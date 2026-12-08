// SPDX-License-Identifier: MIT
#include "led.h"

#include <chrono>

namespace gvmvphz {

void LedController::Attach(saa7164::Client *client, const LedConfig &cfg) {
    Detach();
    if (!client || !cfg.Usable()) return;
    client_ = client;
    cfg_ = cfg;
    last_state_ = -1;
    active_ = true;
    running_.store(true);
    thread_ = std::thread([this]() { Loop(); });
}

void LedController::Detach() {
    if (!active_) return;
    running_.store(false);
    Wake();
    if (thread_.joinable()) thread_.join();
    Write(false);
    active_ = false;
    client_ = nullptr;
}

void LedController::Wake() {
    std::lock_guard<std::mutex> lk(mu_);
    cv_.notify_all();
}

void LedController::Write(bool on) {
    if (!client_) return;
    const int want = on ? 1 : 0;
    if (want == last_state_) return;
    const uint8_t level = (on != cfg_.active_low) ? 1 : 0;
    client_->SetGPIO(static_cast<uint8_t>(cfg_.unit), static_cast<uint32_t>(cfg_.pin), level);
    last_state_ = want;
}

void LedController::Loop() {
    bool blink_phase = false;
    while (running_.load()) {
        bool on = false;
        switch (cfg_.mode) {
        case LedMode::Open:
            on = true;
            break;
        case LedMode::Lock:
            if (streaming_.load()) {
                if (locked_.load()) {
                    on = true;
                } else {
                    blink_phase = !blink_phase; // searching: blink
                    on = blink_phase;
                }
            }
            break;
        case LedMode::Stream:
            on = streaming_.load();
            break;
        case LedMode::Off:
            break;
        }
        Write(on);

        std::unique_lock<std::mutex> lk(mu_);
        cv_.wait_for(lk, std::chrono::milliseconds(400), [this]() { return !running_.load(); });
    }
}

} // namespace gvmvphz

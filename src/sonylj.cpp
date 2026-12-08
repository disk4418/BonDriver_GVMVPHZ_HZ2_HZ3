// SPDX-License-Identifier: MIT
#include "sonylj.h"
#include "sonylj_math.h"
#include "sonylj_tables.h"

#include <chrono>
#include <thread>
#include <vector>

namespace gvmvphz {
namespace sonylj {

namespace {

void SleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

using tables::kDemodInitLJ;
using tables::kDemodInitMJ;
using tables::kTunerInit0;
using tables::kTunerInit1;
using tables::kTunerInit2;
using tables::kTunerInit3;
using RegVal = tables::RegVal;

constexpr uint32_t kMinFreq = 90000000u;   // 0x055d4a80
constexpr uint32_t kMaxFreq = 770000000u;  // 0x2e130b40
constexpr uint32_t kDefaultFreq = 473142857u;

} // namespace

bool Tuner::WriteDemod(saa7164::Client *c, uint8_t reg, uint8_t val) {
    if (c->I2CWrite(cfg_.demod_unit, reg, {val})) return true;
    last_error_ = "demodulator I2C write rejected (wrong Hz3DemodUnit?)";
    last_error_reg_ = reg;
    return false;
}

// The tuner is reached through the demodulator: write 0xfe 0xc0 <reg> <val> to the demodulator's address.
bool Tuner::WriteTuner(saa7164::Client *c, uint8_t reg, uint8_t val) {
    if (c->I2CWrite(cfg_.demod_unit, 0xfe, {0xc0, reg, val})) return true;
    last_error_ = "tuner I2C write (through the demodulator) rejected";
    last_error_reg_ = reg;
    return false;
}

bool Tuner::ReadLock(saa7164::Client *c, uint8_t *r80, uint8_t *rb0, bool *locked) {
    if (locked) *locked = false;
    std::vector<uint8_t> v1, v2;
    if (!c->I2CRead(cfg_.demod_unit, 0x80, 1, &v1) || v1.empty()) return false;
    if (r80) *r80 = v1[0];
    if ((v1[0] & 0x28) != 0) {
        if (rb0) *rb0 = 0;
        return true;
    }
    if (!c->I2CRead(cfg_.demod_unit, 0xb0, 1, &v2) || v2.empty()) return false;
    if (rb0) *rb0 = v2[0];
    if (locked) *locked = (v2[0] & 0x0f) >= 8;
    return true;
}

bool Tuner::ReadSignalStrength(saa7164::Client *c, int *percent_out) {
    std::vector<uint8_t> v;
    if (!c->I2CRead(cfg_.demod_unit, 0x8b, 3, &v) || v.size() < 3) return false;
    const uint32_t raw = static_cast<uint32_t>(v[2]) | (static_cast<uint32_t>(v[1]) << 8) |
                         (static_cast<uint32_t>(v[0]) << 16);
    if (percent_out) *percent_out = StrengthFromRaw(raw);
    return true;
}

bool Tuner::Reset(saa7164::Client *c) {
    if (!c->SetGPIO(cfg_.gpio_unit, 0, 0)) {
        last_error_ = "GPIO write rejected (wrong Hz3GpioUnit?)";
        last_error_reg_ = 0;
        return false;
    }
    SleepMs(10);
    SleepMs(50);
    if (!c->SetGPIO(cfg_.gpio_unit, 0, 1)) {
        last_error_ = "GPIO write rejected (wrong Hz3GpioUnit?)";
        last_error_reg_ = 0;
        return false;
    }
    // The vendor driver waits 1 s here; poll for the demodulator answering on I2C instead.
    SleepMs(100);
    for (int waited = 100; waited < 1000; waited += 20) {
        uint8_t r80 = 0, rb0 = 0;
        bool locked = false;
        if (ReadLock(c, &r80, &rb0, &locked)) break;
        SleepMs(20);
    }
    c->SetGPIO(cfg_.gpio_unit, 0x16, 1); // set by the vendor driver at the end of reset (power LED)
    return true;
}

bool Tuner::InitDemod(saa7164::Client *c) {
    if (type_ == 2 || type_ == 3) {
        for (const auto &rv : kDemodInitMJ) {
            if (!WriteDemod(c, rv.reg, rv.val)) return false;
        }
        return true;
    }
    for (const auto &rv : kDemodInitLJ) {
        if (!WriteDemod(c, rv.reg, rv.val)) return false;
    }
    return true;
}

bool Tuner::InitTuner(saa7164::Client *c) {
    const RegVal *tbl = nullptr;
    size_t n = 0;
    switch (type_) {
    case 0: tbl = kTunerInit0; n = sizeof(kTunerInit0) / sizeof(RegVal); break;
    case 1: tbl = kTunerInit1; n = sizeof(kTunerInit1) / sizeof(RegVal); break;
    case 2: tbl = kTunerInit2; n = sizeof(kTunerInit2) / sizeof(RegVal); break;
    default: tbl = kTunerInit3; n = sizeof(kTunerInit3) / sizeof(RegVal); break;
    }
    for (size_t i = 0; i < n; ++i) {
        if (!WriteTuner(c, tbl[i].reg, tbl[i].val)) return false;
    }
    return true;
}

bool Tuner::SetFrequency(saa7164::Client *c, uint32_t freq_hz) {
    if (freq_hz < kMinFreq || freq_hz > kMaxFreq) return false;
    const uint32_t n = PllDivider(freq_hz);
    const uint8_t lo = static_cast<uint8_t>(n & 0xff);
    const uint8_t hi = static_cast<uint8_t>((n >> 8) & 0xff);
    if (!WriteDemod(c, 0x25, 0x00)) return false;
    if (!WriteDemod(c, 0x23, 0x4d)) return false;
    if (type_ == 0 || type_ == 2) {
        if (!WriteTuner(c, 0x11, 0x00)) return false;
        if (!WriteTuner(c, 0x13, 0x15)) return false;
        if (!WriteTuner(c, 0x14, lo)) return false;
        if (!WriteTuner(c, 0x15, hi)) return false;
        if (!WriteTuner(c, 0x11, 0x02)) return false;
    } else {
        if (!WriteTuner(c, 0x0f, 0x00)) return false;
        if (!WriteTuner(c, 0x0c, 0x15)) return false;
        if (!WriteTuner(c, 0x0d, lo)) return false;
        if (!WriteTuner(c, 0x0e, hi)) return false;
        if (!WriteTuner(c, 0x1f, 0x87)) return false;
        if (!WriteTuner(c, 0x20, 0x1f)) return false;
        if (!WriteTuner(c, 0x21, 0x87)) return false;
        if (!WriteTuner(c, 0x22, 0x1f)) return false;
        if (!WriteTuner(c, 0x80, freq_hz >= 333000000u ? 0x41 : 0x01)) return false;
        if (!WriteTuner(c, 0x0f, 0x01)) return false;
    }
    if (!WriteDemod(c, 0x01, 0x40)) return false;
    if (!WriteDemod(c, 0x23, 0x4c)) return false;
    return true;
}

bool Tuner::Init(saa7164::Client *c) {
    if (cfg_.tuner_type >= 0 && cfg_.tuner_type <= 3) {
        type_ = cfg_.tuner_type;
        confirmed_ = true;
    } else if (!confirmed_) {
        static const int kOrder[] = {3, 2, 0, 1}; // type 3 (SMT-MJ111) is what the HZ3 reported
        type_ = kOrder[auto_index_ % 4];
    }
    if (!Reset(c)) return false;
    if (!InitDemod(c)) return false;
    if (!InitTuner(c)) return false;
    if (!SetFrequency(c, kDefaultFreq)) return false;
    if (type_ == 0 || type_ == 1) {
        // Extra steps of the vendor driver for the LJ boards.
        if (!WriteDemod(c, 0x03, 0x90)) return false;
        if (type_ == 1 && !WriteTuner(c, 0x0f, 0x00)) return false;
        if (!WriteTuner(c, type_ == 1 ? 0x01 : 0x05, 0x00)) return false;
    }
    return true;
}

bool Tuner::WaitLock(saa7164::Client *c, int timeout_ms) {
    for (int waited = 0; waited < timeout_ms; waited += 20) {
        SleepMs(20);
        uint8_t r80 = 0, rb0 = 0;
        bool locked = false;
        if (ReadLock(c, &r80, &rb0, &locked) && locked) return true;
    }
    return false;
}

bool Tuner::TuneISDBT(saa7164::Client *c, uint32_t freq_hz, bool *locked_out) {
    if (locked_out) *locked_out = false;
    if (!SetFrequency(c, freq_hz)) return false;
    if (WaitLock(c, 1000)) {
        confirmed_ = true;
        if (locked_out) *locked_out = true;
        return true;
    }
    // Board variant not known yet: try the next one (full re-initialisation) until something locks.
    if (!confirmed_) {
        for (int k = 0; k < 3; ++k) {
            ++auto_index_;
            if (!Init(c)) return false;
            if (!SetFrequency(c, freq_hz)) return false;
            if (WaitLock(c, 1000)) {
                confirmed_ = true;
                if (locked_out) *locked_out = true;
                return true;
            }
        }
        auto_index_ = 0; // nothing locked (no signal on this channel?): start over next time
    }
    return true;
}

} // namespace sonylj
} // namespace gvmvphz

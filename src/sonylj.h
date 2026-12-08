// SPDX-License-Identifier: MIT
// Tuner / demodulator control for the GV-MVP/HZ3 (Sony SMT-LJ100/101, SMT-MJ110/111 module).
// The register sequences were taken from the vendor driver (ChannelDecoder_SonyLJxxx).
#pragma once

#include "saa7164.h"

#include <cstdint>

namespace gvmvphz {
namespace sonylj {

struct Config {
    uint8_t demod_unit = 5;  // extension unit of the I2C device that holds the demodulator (tuner sits behind it)
    uint8_t gpio_unit = 2;   // extension unit used for the reset / power GPIO lines (unit 2, as on the GV-MVP/VZ)
    int tuner_type = -1;     // -1 = try 3, 2, 0, 1 until a channel locks; 0..3 = fixed
};

class Tuner {
public:
    explicit Tuner(const Config &cfg) : cfg_(cfg) {}

    bool Init(saa7164::Client *c);
    bool TuneISDBT(saa7164::Client *c, uint32_t freq_hz, bool *locked_out);
    bool ReadLock(saa7164::Client *c, uint8_t *r80, uint8_t *rb0, bool *locked);
    // 0..100, higher is better.
    bool ReadSignalStrength(saa7164::Client *c, int *percent_out);
    int tuner_type() const { return type_; }
    // Where the last command was rejected (for the log); empty when everything worked.
    const char *last_error() const { return last_error_; }
    unsigned last_error_reg() const { return last_error_reg_; }

private:
    bool WriteDemod(saa7164::Client *c, uint8_t reg, uint8_t val);
    bool WriteTuner(saa7164::Client *c, uint8_t reg, uint8_t val);
    bool Reset(saa7164::Client *c);
    bool InitDemod(saa7164::Client *c);
    bool InitTuner(saa7164::Client *c);
    bool SetFrequency(saa7164::Client *c, uint32_t freq_hz);
    bool WaitLock(saa7164::Client *c, int timeout_ms);

    Config cfg_;
    const char *last_error_ = "";
    unsigned last_error_reg_ = 0;
    int type_ = 2;
    bool confirmed_ = false;
    int auto_index_ = 0;
};

} // namespace sonylj
} // namespace gvmvphz

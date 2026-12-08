// SPDX-License-Identifier: MIT
// Pure arithmetic of the GV-MVP/HZ3 tuner control (no hardware access; unit-tested).
#pragma once

#include <cstdint>

namespace gvmvphz {
namespace sonylj {

// Table of the vendor driver: raw value -> strength. strength = 100 - (number of entries <= raw).
inline constexpr uint32_t kStrengthTable[100] = {
    22, 23, 24, 25, 26, 27, 28, 29, 31, 32, 33, 35, 36, 38, 40, 42, 44, 46, 48, 50, 53, 56, 59, 62, 65, 69, 72, 77, 81,
    86, 91, 97, 103, 109, 116, 124, 132, 142, 152, 163, 175, 188, 203, 219, 237, 257, 280, 305, 333, 364, 400, 440,
    486, 539, 599, 668, 748, 840, 949, 1076, 1226, 1404, 1616, 1871, 2179, 2553, 3010, 3572, 4268, 5133, 6215, 7574,
    9288, 11456, 14205, 17697, 22134, 27774, 34938, 44027, 55546, 70126, 88557, 111834, 141220, 178318, 225192,
    284517, 359803, 455723, 578602, 737185, 943867, 1216799, 1583680, 2089200, 2811329, 3903296, 5735416, 9778432,
};


// PLL divider for a centre frequency in Hz, exactly as the vendor driver computes it
// (x * 0x10624dd3 >> 32 is x * 64 / 1000 in its integer arithmetic).
inline uint32_t PllDivider(uint32_t freq_hz) {
    constexpr uint64_t kMul = 0x10624dd3ull;
    uint32_t t = static_cast<uint32_t>((static_cast<uint64_t>(freq_hz) * kMul) >> 32);
    t &= 0xffffffc0u;
    t += 0x1f4u;
    const uint32_t u = static_cast<uint32_t>((static_cast<uint64_t>(t) * kMul) >> 32);
    return u >> 6;
}

// Signal strength 0..100 from the 24-bit value of the demodulator's reg 0x8b..0x8d:
// 100 minus the number of table entries that are <= raw (smaller raw = better).
inline int StrengthFromRaw(uint32_t raw) {
    int count = 0;
    for (uint32_t v : kStrengthTable) {
        if (v <= raw) ++count;
        else break;
    }
    return 100 - count;
}

} // namespace sonylj
} // namespace gvmvphz

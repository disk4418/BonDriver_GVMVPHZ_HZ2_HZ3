// SPDX-License-Identifier: MIT
// INI parsing helpers for the front LED / B-CAS options. Platform independent.
#pragma once

#include <cwchar>
#include <cwctype>
#include <string>

namespace gvmvphz {

enum class LedMode { Off, Open, Lock, Stream };

inline std::wstring LowerTrim(const wchar_t *s) {
    std::wstring r = s ? s : L"";
    size_t b = 0, e = r.size();
    while (b < e && iswspace(r[b])) ++b;
    while (e > b && iswspace(r[e - 1])) --e;
    r = r.substr(b, e - b);
    for (auto &c : r) c = static_cast<wchar_t>(towlower(c));
    return r;
}

// off | open (on while the tuner is open) | lock (on when locked, blinks while searching)
inline LedMode ParseLedMode(const wchar_t *s, LedMode fallback = LedMode::Off) {
    const std::wstring v = LowerTrim(s);
    if (v == L"off" || v == L"0" || v == L"none") return LedMode::Off;
    if (v == L"open" || v == L"on" || v == L"1") return LedMode::Open;
    if (v == L"stream" || v == L"rec") return LedMode::Stream;
    if (v == L"lock" || v == L"signal" || v == L"2") return LedMode::Lock;
    return fallback;
}

// Parses a small non-negative integer; -1 for empty/invalid input.
inline int ParseOptionalIndex(const wchar_t *s, int max_value) {
    const std::wstring v = LowerTrim(s);
    if (v.empty()) return -1;
    wchar_t *end = nullptr;
    long n = std::wcstol(v.c_str(), &end, 0);
    if (!end || *end != L'\0' || n < 0 || n > max_value) return -1;
    return static_cast<int>(n);
}

} // namespace gvmvphz

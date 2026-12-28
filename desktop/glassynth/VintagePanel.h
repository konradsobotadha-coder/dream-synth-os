// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <algorithm>
namespace vintage {
constexpr unsigned lcd=0xffb9c68e, ink=0xff303d28, track=0xff9fae78,
                   graphite=0xff282b2c, amber=0xffdda65b, key=0xffc9c8b9;
// -60 dBFS to 0 dBFS, one segment per 3.75 dB.
inline int segments(float peak) {
    if (!std::isfinite(peak) || peak<=0.001f) return 0;
    return std::clamp((int)std::ceil((60.f+20.f*std::log10(peak))/3.75f),0,16);
}
inline float decay(float held,float peak) { return std::max(peak,held*0.88f); }
}

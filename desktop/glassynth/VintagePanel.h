// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <algorithm>
namespace vintage {
constexpr unsigned lcd=0xffd7e74e, ink=0xff131709, track=0xff86902d,
                   graphite=0xff202222, amber=0xffd7e74e, key=0xffd7e74e;
constexpr int sasWidth=82, sasHeight=51, sasTop=12;
constexpr int sasX(int editorWidth) { return (editorWidth-sasWidth)/2; }
// -60 dBFS to 0 dBFS, one segment per 3.75 dB.
inline int segments(float peak) {
    if (!std::isfinite(peak) || peak<=0.001f) return 0;
    return std::clamp((int)std::ceil((60.f+20.f*std::log10(peak))/3.75f),0,16);
}
inline float decay(float held,float peak) { return std::max(peak,held*0.88f); }
}

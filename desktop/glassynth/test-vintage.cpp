// SPDX-License-Identifier: GPL-3.0-only
#include "VintagePanel.h"
#include <cassert>
#include <limits>
#include <cstdio>
int main(){
    using namespace vintage;
    static_assert(sasX(920)*2+sasWidth==920, "SAS must be horizontally centered");
    static_assert(sasX(920)>=389 && sasX(920)+sasWidth<=584, "SAS overlaps header controls");
    static_assert(sasTop>=8 && sasTop+sasHeight<64, "SAS overlaps the LCD separator");
    assert(segments(0)==0&&segments(.001f)==0&&segments(1)==16&&segments(10)==16);
    assert(segments(std::numeric_limits<float>::quiet_NaN())==0);
    int last=0;
    for(int i=1;i<=10000;i++){int n=segments(i*.0001f);assert(n>=last&&n<=16);last=n;}
    assert(decay(.4f,.9f)==.9f);
    float v=1;for(int i=0;i<120;i++)v=decay(v,0);
    assert(segments(v)==0);
    puts("PASS vintage meter endpoints, monotonicity, attack and release");
}

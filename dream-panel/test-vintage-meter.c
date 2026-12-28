// SPDX-License-Identifier: GPL-3.0-only
#include "vintage_meter.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    assert(dream_magnitude(-8388608)==8388608u);
    assert(dream_magnitude(0)==0);
    assert(dream_meter_segments(0)==0&&dream_meter_segments(8388607)==16);
    unsigned last=0;
    for(unsigned x=0;x<8388608;x+=137){unsigned n=dream_meter_segments(x);assert(n>=last&&n<=16);last=n;}
    assert(dream_meter_decay(100,300)==300);
    unsigned peak=8388608;for(int i=0;i<100;i++)peak=dream_meter_decay(peak,0);
    assert(peak==0);
    puts("PASS PCM magnitude, 16 monotonic segments, no unsigned decay underflow");
}

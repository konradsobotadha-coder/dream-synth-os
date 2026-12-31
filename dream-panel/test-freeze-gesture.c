// SPDX-License-Identifier: GPL-3.0-only
#include "freeze_gesture.h"
#include <assert.h>
#include <stdio.h>
#define EVENT(feet,now,eligible) dream_freeze_gesture(&g,feet,3,now,350,eligible)
int main(void){
    DreamFreezeGesture g={0};
    assert(EVENT(1,0,1)==DREAM_FEET_NONE);
    assert(EVENT(0,20,1)==DREAM_FEET_NONE);
    assert(EVENT(3,100,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,449,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,450,1)==DREAM_FEET_TOGGLE);
    assert(EVENT(3,5000,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(1,5010,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,6000,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(0,6100,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,6200,0)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,7000,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(0,7100,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,7200,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(1,7210,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,8000,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(0,8100,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,UINT32_MAX-100,1)==DREAM_FEET_CONSUMED);
    assert(EVENT(3,249,1)==DREAM_FEET_TOGGLE);
    assert(EVENT(0,250,1)==DREAM_FEET_CONSUMED);
    puts("PASS freeze chord, solo, timeout, cancellation, rearming, tick wrap");
}

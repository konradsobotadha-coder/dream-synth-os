// SPDX-License-Identifier: GPL-3.0-only
#include "tuner_gesture.h"
#include <assert.h>
#include <stdio.h>
#define EVENT(keys,now) dream_tuner_gesture(&g,keys,3,now,350)
int main(void){
    DreamTunerGesture g={0};
    assert(EVENT(1,0)==DREAM_TUNER_NONE);
    assert(EVENT(2,20)==DREAM_TUNER_NONE);
    assert(EVENT(0,40)==DREAM_TUNER_NONE);
    assert(EVENT(3,100)==DREAM_TUNER_CONSUMED);
    assert(EVENT(0,449)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,500)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,849)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,850)==DREAM_TUNER_TOGGLE);
    assert(EVENT(3,1000)==DREAM_TUNER_CONSUMED);
    assert(EVENT(1,4000)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,4001)==DREAM_TUNER_CONSUMED);
    assert(EVENT(0,4002)==DREAM_TUNER_CONSUMED);
    assert(EVENT(7,8000)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,8400)==DREAM_TUNER_CONSUMED);
    assert(EVENT(0,8500)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,UINT32_MAX-200)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,149)==DREAM_TUNER_TOGGLE);
    assert(EVENT(0,150)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,200)==DREAM_TUNER_CONSUMED);
    assert(EVENT(3,550)==DREAM_TUNER_TOGGLE);
    puts("PASS FX+AMP tuner, one toggle, solo keys, drain, extra key and tick wrap");
}

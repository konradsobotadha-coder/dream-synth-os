// SPDX-License-Identifier: GPL-3.0-only
#ifndef DREAM_TUNER_GESTURE_H
#define DREAM_TUNER_GESTURE_H
#include <stdint.h>
enum {DREAM_TUNER_IDLE,DREAM_TUNER_ARMED,DREAM_TUNER_DRAIN};
enum {DREAM_TUNER_NONE,DREAM_TUNER_CONSUMED,DREAM_TUNER_TOGGLE};
typedef struct {uint32_t since; unsigned state;} DreamTunerGesture;
static inline unsigned dream_tuner_gesture(DreamTunerGesture *g,
        unsigned keys,unsigned both,uint32_t now,uint32_t hold)
{
    const unsigned contacts=keys&both;
    if(g->state==DREAM_TUNER_IDLE){
        if(contacts!=both)return DREAM_TUNER_NONE;
        g->since=now;
        g->state=keys==both?DREAM_TUNER_ARMED:DREAM_TUNER_DRAIN;
    }
    if(!contacts){g->state=DREAM_TUNER_IDLE;return DREAM_TUNER_CONSUMED;}
    if(keys!=both)g->state=DREAM_TUNER_DRAIN;
    if(g->state==DREAM_TUNER_ARMED && now-g->since>=hold){
        g->state=DREAM_TUNER_DRAIN;return DREAM_TUNER_TOGGLE;
    }
    return DREAM_TUNER_CONSUMED;
}
#endif

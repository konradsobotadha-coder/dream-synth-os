// SPDX-License-Identifier: GPL-3.0-only
#ifndef DREAM_FREEZE_GESTURE_H
#define DREAM_FREEZE_GESTURE_H
#include <stdint.h>
enum {DREAM_FEET_IDLE,DREAM_FEET_ARMED,DREAM_FEET_DRAIN};
enum {DREAM_FEET_NONE,DREAM_FEET_CONSUMED,DREAM_FEET_TOGGLE};
typedef struct {uint32_t since; unsigned state;} DreamFreezeGesture;
static inline unsigned dream_freeze_gesture(DreamFreezeGesture *g,unsigned feet,
    unsigned both,uint32_t now,uint32_t hold,int eligible)
{
    if(g->state==DREAM_FEET_IDLE){
        if(feet!=both)return DREAM_FEET_NONE;
        g->since=now;
        g->state=eligible?DREAM_FEET_ARMED:DREAM_FEET_DRAIN;
    }
    if(!feet){g->state=DREAM_FEET_IDLE;return DREAM_FEET_CONSUMED;}
    if(feet!=both || !eligible)g->state=DREAM_FEET_DRAIN;
    if(g->state==DREAM_FEET_ARMED && now-g->since>=hold){
        g->state=DREAM_FEET_DRAIN;
        return DREAM_FEET_TOGGLE;
    }
    return DREAM_FEET_CONSUMED;
}
#endif

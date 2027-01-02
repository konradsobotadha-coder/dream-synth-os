// SPDX-License-Identifier: GPL-3.0-only
#ifndef DREAM_FOOTSWITCH_H
#define DREAM_FOOTSWITCH_H
#include <stdint.h>
enum { DF_NONE, DF_CONSUMED, DF_PREV, DF_NEXT, DF_TUNER };
enum { DF_IDLE, DF_LEFT, DF_RIGHT, DF_BOTH, DF_DRAIN };
typedef struct { uint32_t since; unsigned state; } DreamFootswitch;
// Inputs are debounced and raw contact masks, normalized to left=1, right=2.
// A solo gesture commits once at release, irrespective of how long it was held.
// Overlapping contacts reserve the tuner chord and never emit solo steps.
static inline unsigned dream_footswitch(DreamFootswitch *g,unsigned feet,
        unsigned raw,uint32_t now,uint32_t hold,int eligible)
{
    if(g->state==DF_IDLE){
        if(!feet && !raw)return DF_NONE;
        if(!eligible){g->state=DF_DRAIN;return DF_CONSUMED;}
        if(!feet)return DF_CONSUMED;
        g->state=feet==3?DF_BOTH:feet==1?DF_LEFT:DF_RIGHT;
        g->since=now;
    }
    if(!eligible)g->state=DF_DRAIN;
    if(g->state==DF_LEFT || g->state==DF_RIGHT){
        if(feet==3){g->state=DF_BOTH;g->since=now;}
        else if((feet && feet!=(g->state==DF_LEFT?1u:2u)) || (!feet&&raw))g->state=DF_DRAIN;
        else if(!feet&&!raw){unsigned event=g->state==DF_LEFT?DF_PREV:DF_NEXT;g->state=DF_IDLE;return event;}
    }
    if(g->state==DF_BOTH){
        if(feet!=3 || raw!=3)g->state=DF_DRAIN;
        else if(now-g->since>=hold){g->state=DF_DRAIN;return DF_TUNER;}
    }
    if(!feet&&!raw)g->state=DF_IDLE;
    return DF_CONSUMED;
}
#endif

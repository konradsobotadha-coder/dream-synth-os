// SPDX-License-Identifier: GPL-3.0-only
// Bounded stereo sample hold: fixed 240 ms history, 30 ms crossfade.
// A captured window is never serialized. Direct audio has zero added latency.
#pragma once
#include "bowed-fx.h"
enum { BF_N=BFX_MAX_RATE*240/1000, BF_ON=0, BF_MIX=1, BF_COUNT=2 };
typedef struct {
    int16_t ring[2][BF_N];
    unsigned write,filled,origin,read,length,overlap,held;
    float mix,step,presence,presenceA,invOverlap,rate;
} BowFreeze;
GS_INLINE unsigned bf_wrap(unsigned n,unsigned size){return n>=size?n-size:n;}
GS_INLINE void bow_freeze(BowFreeze*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    if(s->rate!=rate){
        s->rate=rate;s->length=(unsigned)(rate*.240f);s->overlap=(unsigned)(rate*.030f);
        s->write=s->filled=s->origin=s->read=s->held=0;
        s->mix=s->presence=0.f;s->step=gs_ms(25.f,rate);
        s->presenceA=gs_ms(160.f,rate);s->invOverlap=1.f/(s->overlap-1);
    }
    const unsigned on=p[BF_ON]!=0;
    // Do not latch silence or a partially filled buffer. While armed we wait
    // for a valid window, without delaying the live signal.
    if(!s->held && on && s->filled==s->length && s->presence>.0006f){
        s->origin=s->write;s->read=0;s->held=1;
    }
    if(!s->held){
        float peak=gs_abs(*l)>gs_abs(*r)?gs_abs(*l):gs_abs(*r);
        s->presence+=(peak-s->presence)*(peak>s->presence?.01f:s->presenceA);
        s->ring[0][s->write]=bfx_pack(*l);s->ring[1][s->write]=bfx_pack(*r);
        if(++s->write==s->length)s->write=0;
        if(s->filled<s->length)++s->filled;
        return;
    }
    const float target=on?gs_clip(p[BF_MIX]*.01f,0.f,1.f):0.f;
    s->mix+=s->step*(target-s->mix);
    if(!on && s->mix<.00001f){
        s->held=s->filled=s->write=0;s->mix=s->presence=0.f;
        return;
    }
    const unsigned pos=bf_wrap(s->origin+s->read,s->length);
    float a=bfx_unpack(s->ring[0][pos]),b=bfx_unpack(s->ring[1][pos]);
    const unsigned seam=s->length-s->overlap;
    if(s->read>=seam){
        const unsigned n=s->read-seam,j=bf_wrap(s->origin+n,s->length);
        float t=n*s->invOverlap;t=t*t*(3.f-2.f*t);
        a+=t*(bfx_unpack(s->ring[0][j])-a);
        b+=t*(bfx_unpack(s->ring[1][j])-b);
    }
    // Last crossfaded sample is head[overlap-1]; resume at head[overlap].
    if(++s->read==s->length)s->read=s->overlap;
    *l=gs_clip(*l+s->mix*(a-*l),-1.f,1.f);
    *r=gs_clip(*r+s->mix*(b-*r),-1.f,1.f);
}

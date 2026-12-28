// SPDX-License-Identifier: GPL-3.0-only
// Compact shared effects; wet delay is intentional, direct path is unbuffered.
#pragma once
#include "glassynth-core.h"
#ifndef BFX_MAX_RATE
#define BFX_MAX_RATE 48000
#endif
enum { BC_N=(BFX_MAX_RATE*24/1000+4), BR_N=(BFX_MAX_RATE*40/1000+4) };
enum { BFX_ON, BFX_MIX, BFX_A, BFX_B, BFX_COUNT };
typedef struct { int16_t ring[2][BC_N]; unsigned pos; float phase, mix, depth, speed; } BowChorus;
typedef struct { int16_t ring[4][BR_N]; unsigned pos[4]; float damp[4], mix, feedback, color; } BowReverb;
GS_INLINE int16_t bfx_pack(float x){return (int16_t)(gs_clip(x,-1.f,.99996f)*32768.f);}
GS_INLINE float bfx_unpack(int16_t x){return x*(1.f/32768.f);}
GS_INLINE float bfx_wave(float phase){return 1.f-4.f*gs_abs(phase-.5f);}
GS_INLINE float bfx_read(const int16_t* ring,unsigned n,unsigned pos,float d){
    unsigned k=(unsigned)d; float a=d-k;
    unsigned i=pos>=k?pos-k:pos+n-k;
    unsigned j=i?i-1:n-1;
    return bfx_unpack(ring[i])+(bfx_unpack(ring[j])-bfx_unpack(ring[i]))*a;
}
GS_INLINE void bow_chorus(BowChorus*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    const float smooth=gs_ms(10.f,rate);
    s->mix+=smooth*((p[BFX_ON]?p[BFX_MIX]*.01f:0.f)-s->mix);
    s->depth+=smooth*(p[BFX_B]*.01f-s->depth);
    s->speed+=smooth*(p[BFX_A]*.01f-s->speed);
    const float phase2=s->phase<.5f?s->phase+.5f:s->phase-.5f;
    const float d0=rate*(.013f+.008f*s->depth*bfx_wave(s->phase));
    const float d1=rate*(.016f+.007f*s->depth*bfx_wave(phase2));
    float a=bfx_read(s->ring[0],BC_N,s->pos,d0),b=bfx_read(s->ring[1],BC_N,s->pos,d1);
    s->ring[0][s->pos]=bfx_pack(*l);s->ring[1][s->pos]=bfx_pack(*r);
    if(++s->pos==BC_N)s->pos=0;
    s->phase+=(.10f+2.3f*s->speed*s->speed)/rate;if(s->phase>=1.f)s->phase-=1.f;
    float m=s->mix; *l=*l*(1.f-.5f*m)+a*m*.5f;*r=*r*(1.f-.5f*m)+b*m*.5f;
}
GS_INLINE void bow_reverb(BowReverb*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    const float smooth=gs_ms(12.f,rate);
    s->mix+=smooth*((p[BFX_ON]?p[BFX_MIX]*.01f:0.f)-s->mix);
    s->feedback+=smooth*((.38f+.52f*p[BFX_A]*.01f)-s->feedback);
    s->color+=smooth*((.10f+.75f*(1.f-p[BFX_B]*.01f))-s->color);
    float v[4];unsigned len[4];const float ms[4]={.02933f,.03271f,.03619f,.03917f};
    for(unsigned i=0;i<4;i++){len[i]=(unsigned)(rate*ms[i]);if(s->pos[i]>=len[i])s->pos[i]=0;v[i]=bfx_unpack(s->ring[i][s->pos[i]]);s->damp[i]+=s->color*(v[i]-s->damp[i]);}
    const float a=s->damp[0],b=s->damp[1],c=s->damp[2],d=s->damp[3];
    const float h[4]={a+b+c+d,a-b+c-d,a+b-c-d,a-b-c+d};
    const float input[4]={*l,*r,*r,*l};
    for(unsigned i=0;i<4;i++){s->ring[i][s->pos[i]]=bfx_pack(input[i]*.32f+h[i]*.5f*s->feedback);if(++s->pos[i]>=len[i])s->pos[i]=0;}
    const float m=s->mix,wl=(v[0]+v[1]-v[2]+v[3])*.5f,wr=(v[0]-v[1]+v[2]+v[3])*.5f;
    *l=gs_clip(*l*(1.f-.6f*m)+wl*m,-1.f,1.f);*r=gs_clip(*r*(1.f-.6f*m)+wr*m,-1.f,1.f);
}

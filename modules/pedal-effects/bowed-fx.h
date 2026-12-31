// SPDX-License-Identifier: GPL-3.0-only
// Compact shared effects; wet delay is intentional, direct path is unbuffered.
#pragma once
#include "glassynth-core.h"
#ifndef BFX_MAX_RATE
#define BFX_MAX_RATE 48000
#endif
enum { BC_N=(BFX_MAX_RATE*24/1000+4), BR_N=(BFX_MAX_RATE*40/1000+4) };
enum { BFX_ON, BFX_MIX, BFX_A, BFX_B, BFX_COUNT };
enum { BC_VINTAGE=BFX_COUNT, BC_COUNT };
typedef struct { int16_t ring[2][BC_N]; unsigned pos; float phase, mix, depth, speed, wet[2], vintage, driftPhase; } BowChorus;
typedef struct { int16_t ring[4][BR_N]; unsigned pos[4]; float damp[4], mix, feedback, color; } BowReverb;
GS_INLINE int16_t bfx_pack(float x){const float q=gs_clip(x,-1.f,.99996f)*32768.f;return (int16_t)(q+(q>=0.f?.5f:-.5f));}
GS_INLINE int16_t bfx_feedback_pack(float x){return (int16_t)(gs_clip(x,-1.f,.99996f)*32768.f);}
GS_INLINE float bfx_unpack(int16_t x){return x*(1.f/32768.f);}
GS_INLINE float bfx_wave(float phase){float x=1.f-4.f*gs_abs(phase-.5f);return x*(1.5f-.5f*x*x);}
GS_INLINE float bfx_read(const int16_t* ring,unsigned n,unsigned pos,float d){
    unsigned k=(unsigned)d; float a=d-(float)(int)k;
    unsigned i=pos>=k?pos-k:pos+n-k;
    unsigned j=i?i-1:n-1;
    const float first=bfx_unpack(ring[i]);return first+(bfx_unpack(ring[j])-first)*a;
}
GS_INLINE void bow_chorus(BowChorus*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    const float smooth=gs_ms(10.f,rate);
    s->mix+=smooth*((p[BFX_ON]?p[BFX_MIX]*.01f:0.f)-s->mix);
    s->depth+=smooth*(p[BFX_B]*.01f-s->depth);
    s->speed+=smooth*(p[BFX_A]*.01f-s->speed);
    s->vintage+=smooth*((p[BC_VINTAGE]?1.f:0.f)-s->vintage);
    s->driftPhase+=.071f/rate;if(s->driftPhase>=1.f)s->driftPhase-=1.f;
    const float drift=.00045f*s->vintage*bfx_wave(s->driftPhase);
    const float phase2=s->phase<.5f?s->phase+.5f:s->phase-.5f;
    const float d0=rate*(.014f+drift+.0045f*s->depth*bfx_wave(s->phase));
    const float d1=rate*(.0145f-drift+.0045f*s->depth*bfx_wave(phase2));
    float a=bfx_read(s->ring[0],BC_N,s->pos,d0),b=bfx_read(s->ring[1],BC_N,s->pos,d1);
    if(s->vintage>.00001f){
        float p3=s->phase+.25f;if(p3>=1.f)p3-=1.f;
        float p4=p3<.5f?p3+.5f:p3-.5f;
        float d2=rate*(.010f+.0030f*s->depth*bfx_wave(p3));
        float d3=rate*(.017f+.0030f*s->depth*bfx_wave(p4));
        float c=bfx_read(s->ring[1],BC_N,s->pos,d2),d=bfx_read(s->ring[0],BC_N,s->pos,d3);
        a+=s->vintage*.48f*(c-a);b+=s->vintage*.48f*(d-b);
        // Wet-only soft tape compression; no extra buffer, dry delay or free-running sound.
        a-=s->vintage*.10f*a*gs_abs(a);b-=s->vintage*.10f*b*gs_abs(b);
    }
    s->ring[0][s->pos]=bfx_pack(*l);s->ring[1][s->pos]=bfx_pack(*r);
    if(++s->pos==BC_N)s->pos=0;
    s->phase+=(.22f+1.05f*s->speed)/rate;if(s->phase>=1.f)s->phase-=1.f;
    // Soft bandwidth limiting of the delayed voices evokes analogue chorus;
    // phase-offset stereo modulation, not a sampled or cloned Juno circuit.
    const float lp=gs_coeff(3800.f-1050.f*s->vintage,rate);
    s->wet[0]+=lp*(a-s->wet[0]);s->wet[1]+=lp*(b-s->wet[1]);
    float m=s->mix; *l=*l*(1.f-.5f*m)+s->wet[0]*m*.65f;*r=*r*(1.f-.5f*m)+s->wet[1]*m*.65f;
}
GS_INLINE float bfx_rv_read(BowReverb*s,unsigned i,unsigned n){
    if(s->pos[i]>=n)s->pos[i]=0;
    float v=bfx_unpack(s->ring[i][s->pos[i]]);
    s->damp[i]+=s->color*(v-s->damp[i]);return v;
}
GS_INLINE void bfx_rv_write(BowReverb*s,unsigned i,unsigned n,float x,float h){
    s->ring[i][s->pos[i]]=bfx_feedback_pack(x*.24f+h*.5f*s->feedback);
    if(++s->pos[i]>=n)s->pos[i]=0;
}
GS_INLINE void bow_reverb(BowReverb*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    const float smooth=gs_ms(12.f,rate);
    s->mix+=smooth*((p[BFX_ON]?p[BFX_MIX]*.01f:0.f)-s->mix);
    s->feedback+=smooth*((.48f+.505f*p[BFX_A]*.01f)-s->feedback);
    s->color+=smooth*((.10f+.75f*(1.f-p[BFX_B]*.01f))-s->color);
    const unsigned n0=(unsigned)(rate*.02933f),n1=(unsigned)(rate*.03271f),n2=(unsigned)(rate*.03619f),n3=(unsigned)(rate*.03917f);
    const float v0=bfx_rv_read(s,0,n0),v1=bfx_rv_read(s,1,n1),v2=bfx_rv_read(s,2,n2),v3=bfx_rv_read(s,3,n3);
    const float a=s->damp[0],b=s->damp[1],c=s->damp[2],d=s->damp[3];
    bfx_rv_write(s,0,n0,*l,a+b+c+d);
    bfx_rv_write(s,1,n1,*r,a-b+c-d);
    bfx_rv_write(s,2,n2,*r,a+b-c-d);
    bfx_rv_write(s,3,n3,*l,a-b-c+d);
    const float m=s->mix,wl=(v0+v1-v2+v3)*.5f,wr=(v0-v1+v2+v3)*.5f;
    *l=gs_clip(*l*(1.f-.6f*m)+wl*m,-1.f,1.f);*r=gs_clip(*r*(1.f-.6f*m)+wr*m,-1.f,1.f);
}

// A bandwidth-limited delay line at one quarter of the sample rate.
// Direct stereo signal is unbuffered; only repeats are downsampled.
enum { BD_N=(BFX_MAX_RATE*650/4000+8) };
typedef struct {
    int16_t ring[BD_N];unsigned pos,phase;
    float input1,input2,wetL,wetR,targetL,targetR,mix,time,feedback;
} BowDelay;
GS_INLINE float bfx_delay_ms(float p){return 40.f+610.f*gs_clip(p,0.f,1.f);}
GS_INLINE void bow_delay(BowDelay*s,float*l,float*r,const uint8_t*p,float rate){
    if(rate<8000.f||rate>BFX_MAX_RATE)return;
    float smooth=gs_ms(18.f,rate);
    s->mix+=smooth*((p[BFX_ON]?p[BFX_MIX]*.01f:0.f)-s->mix);
    if(s->time==0.f)s->time=bfx_delay_ms(p[BFX_A]*.01f);
    s->time+=gs_ms(65.f,rate)*(bfx_delay_ms(p[BFX_A]*.01f)-s->time);
    s->feedback+=smooth*(.84f*p[BFX_B]*.01f-s->feedback);
    float lp=gs_coeff(gs_clip(rate*.035f,700.f,2200.f),rate);
    const float input=p[BFX_ON]?(*l+*r)*.5f:0.f;
    s->input1+=lp*(input-s->input1);s->input2+=lp*(s->input1-s->input2);
    if(++s->phase==4){
        s->phase=0;float d=gs_clip(s->time*rate*.00025f,1.f,BD_N-2.f);
        s->targetL=bfx_read(s->ring,BD_N,s->pos,d*.78f);
        s->targetR=bfx_read(s->ring,BD_N,s->pos,d);
        s->ring[s->pos]=bfx_feedback_pack(s->input2*.85f+s->wetR*s->feedback);
        if(++s->pos==BD_N)s->pos=0;
    }
    s->wetL+=lp*(s->targetL-s->wetL);s->wetR+=lp*(s->targetR-s->wetR);
    float m=s->mix;
    *l=gs_clip(*l*(1.f-.35f*m)+s->wetL*m,-1.f,1.f);
    *r=gs_clip(*r*(1.f-.35f*m)+s->wetR*m,-1.f,1.f);
}

// SPDX-License-Identifier: GPL-3.0-only
// Dream Synth — guitar driven three-band waveshaping, independent of OS.
#pragma once
#include <stdint.h>
enum { GS_COUNT=9, GS_MIX=0, GS_DRIVE, GS_OCTAVE, GS_TONE, GS_SWEEP, GS_ATTACK, GS_RELEASE, GS_LEVEL, GS_RESONANCE };
enum { GS_CONTROL_INTERVAL=16 };
typedef struct {
    float splitLow, splitHigh, inputDC, wetDC, env, ic1, ic2;
    float bandEnv[3], pole[GS_COUNT];
    float dcIn, dcWet, low, high, atk, rel, drive, odd, even, a1, a2, a3;
    uint32_t initialized, tick;
} GlassState;
#if defined(_MSC_VER)
#define GS_INLINE static __forceinline
#else
#define GS_INLINE static inline __attribute__((always_inline))
#endif
GS_INLINE float gs_abs(float x) { return x < 0.f ? -x : x; }
GS_INLINE float gs_clip(float x,float lo,float hi) { return x<lo?lo:x>hi?hi:x; }
GS_INLINE float gs_coeff(float hz,float sr) { float n=6.2831853f*hz; return n/(sr+n); }
GS_INLINE float gs_ms(float ms,float sr) { return 1000.f/(1000.f+ms*sr); }
GS_INLINE void gs_control(GlassState *s,const uint8_t *raw,float sr)
{
    // Bounded control-rate work; smoothing coefficient includes the 16-frame interval.
    const float smooth=gs_ms(10.f,sr/(float)GS_CONTROL_INTERVAL);
    for(unsigned i=0;i<GS_COUNT;i++) {
        float v=gs_clip(raw[i]*.01f,0.f,1.f);
        if(!s->initialized)s->pole[i]=v;
        else s->pole[i]+=smooth*(v-s->pole[i]);
    }
    if(!s->initialized) {
        s->dcIn=gs_coeff(30.f,sr);s->dcWet=gs_coeff(23.f,sr);
        s->low=gs_coeff(250.f,sr);s->high=gs_coeff(1250.f,sr);
    }
    s->initialized=1;
    const float *p=s->pole;
    s->atk=gs_ms(1.f+35.f*p[GS_ATTACK]*p[GS_ATTACK],sr);
    s->rel=gs_ms(20.f+350.f*p[GS_RELEASE]*p[GS_RELEASE],sr);
    s->drive=2.f+24.f*p[GS_DRIVE];s->odd=1.f-.55f*p[GS_OCTAVE];s->even=p[GS_OCTAVE];
    float tone=p[GS_TONE];
    float cutoff=200.f+4500.f*tone*tone+3200.f*p[GS_SWEEP]*gs_clip(5.f*s->env,0.f,1.f);
    cutoff=gs_clip(cutoff,150.f,sr*.19f);
    // TPT SVF: tan(pi*f/fs) polynomial in bounded range, Q 0.6–3.2.
    float x=3.14159265f*cutoff/sr, x2=x*x;
    float g=x*(1.f+x2*(.33333333f+x2*.13333333f));
    float q=.6f+2.6f*p[GS_RESONANCE]*p[GS_RESONANCE], k=1.f/q;
    s->a1=1.f/(1.f+g*(g+k));s->a2=g*s->a1;s->a3=g*s->a2;
}
GS_INLINE float gs_sample(GlassState *s,float x,const uint8_t *raw,float sr)
{
    if(!s->tick){gs_control(s,raw,sr);s->tick=GS_CONTROL_INTERVAL;}
    --s->tick;
    x=gs_clip(x,-4.f,4.f);
    s->inputDC+=s->dcIn*(x-s->inputDC);
    float h=x-s->inputDC;
    s->splitLow+=s->low*(h-s->splitLow);
    s->splitHigh+=s->high*(h-s->splitHigh);
    float level=gs_abs(h);
    s->env+=(level-s->env)*(level>s->env?s->atk:s->rel);
    float acc=0.f;
    for(unsigned b=0;b<3;b++) {
        float v=b==0?s->splitLow:b==1?s->splitHigh-s->splitLow:h-s->splitHigh;
        float m=gs_abs(v);
        s->bandEnv[b]+=(m-s->bandEnv[b])*(m>s->bandEnv[b]?s->atk:s->rel);
        float a=s->bandEnv[b], d=v*s->drive;
        // Algebraically combines envelope normalization and soft clipping into one division.
        float shaped=d/(.035f+2.f*a+gs_abs(d));
        acc+=(s->odd*shaped+s->even*gs_abs(shaped))*a*(b==0?1.8f:b==1?1.5f:.9f);
    }
    s->wetDC+=s->dcWet*(acc-s->wetDC);
    float wet=acc-s->wetDC;
    const float v3=wet-s->ic2;
    const float v1=s->a1*s->ic1+s->a2*v3;
    const float v2=s->ic2+s->a2*s->ic1+s->a3*v3;
    s->ic1=2.f*v1-s->ic1;s->ic2=2.f*v2-s->ic2;
    // A very small zero-state cleanup keeps long silence free of denormal CPU penalties.
    if(gs_abs(s->ic1)<1.e-18f)s->ic1=0.f;
    if(gs_abs(s->ic2)<1.e-18f)s->ic2=0.f;
    const float mix=s->pole[GS_MIX];
    const float y=(x*(1.f-mix)+v2*mix*1.35f)*(s->pole[GS_LEVEL]*2.f);
    return gs_clip(y,-1.f,1.f);
}

// SPDX-License-Identifier: GPL-3.0-only
// Sample-by-sample guitar articulation. No FFT, pitch tracking or lookahead.
#pragma once
#include "glassynth-core.h"
enum { SX_SENS=GS_COUNT,SX_VELVET,SX_BALANCE,SX_LEGATO,SX_SUSTAIN,SX_COUNT };
typedef struct {
    float fast,slow,gate,amp,attack,release,fastA,slowA,openA,closeA,resetA;
    float threshold,velvet,odd,even,sustain,gateScale;
    unsigned cooldown,reset,retriggerCount;
    unsigned legato,initialized;
} DreamEnvelope;
// Preserve the previous fast range up to 75%, extend the upper quarter for swell.
GS_INLINE float sx_attack_ms(float p){
    p=gs_clip(p,0.f,1.f);
    if(p<=.75f)return 2.f+92.f*p*p;
    float u=(p-.75f)*4.f;return 53.75f+1446.25f*u*u;
}
GS_INLINE float sx_release_ms(float p){
    p=gs_clip(p,0.f,1.f);
    if(p<=.80f)return 20.f+350.f*p*p;
    float u=(p-.80f)*5.f;return 244.f+1756.f*u*u;
}
GS_INLINE void sx_control(DreamEnvelope*s,const uint8_t*p,float sr,float attack,float release){
    const float smooth=s->initialized?gs_ms(14.f,sr/16.f):1.f;
    if(!s->initialized){
        s->fastA=gs_ms(5.f,sr);s->slowA=gs_ms(58.f,sr);
        s->openA=gs_ms(2.f,sr);s->closeA=gs_ms(35.f,sr);s->resetA=gs_ms(2.5f,sr);
        s->initialized=1;
    }
    s->attack=gs_ms(sx_attack_ms(attack),sr);
    s->release=gs_ms(sx_release_ms(release),sr);
    float sens=p[SX_SENS]*.01f,bal=p[SX_BALANCE]*.01f;
    s->threshold+=smooth*(.00004f+.00160f*(1.f-sens)*(1.f-sens)-s->threshold);
    s->gateScale=1.f/(.0012f+s->threshold);
    s->velvet+=smooth*(p[SX_VELVET]*.01f-s->velvet);
    s->odd+=smooth*(2.f*(1.f-bal)-s->odd);s->even+=smooth*(2.f*bal-s->even);
    s->sustain+=smooth*(p[SX_SUSTAIN]*.01f-s->sustain);
    s->legato=p[SX_LEGATO]!=0;
}
GS_INLINE float sx_step(DreamEnvelope*s,float x,float sr){
    float m=gs_abs(x);
    s->fast+=s->fastA*(m-s->fast);s->slow+=s->slowA*(m-s->slow);
    float threshold=s->threshold;
    float target=gs_clip((s->fast-threshold)*s->gateScale,0.f,1.f);
    // A refractory period and filtered transient detector prevent the lowest
    // Bass VI string from repeatedly resetting the envelope each cycle.
    if(s->cooldown)--s->cooldown;
    if(!s->legato&&!s->cooldown){
        const unsigned opening=target>.35f&&s->gate<.12f;
        const unsigned accent=s->gate>.20f&&s->fast>s->slow*1.65f+.002f;
        // A fresh onset after a quiet gap can retrigger even while the old
        // amplitude envelope is still high from a long release.
        if(opening|| (accent&&s->amp>.12f)){
            s->cooldown=(unsigned)(sr*.14f);
            if(s->amp>.12f){s->reset=(unsigned)(sr*.010f);++s->retriggerCount;}
        }
    }
    if(s->legato)s->reset=0;
    s->gate+=(target-s->gate)*(target>s->gate?s->openA:s->closeA);
    if(s->reset){--s->reset;s->amp+=s->resetA*(0.f-s->amp);}
    else s->amp+=(s->gate-s->amp)*(s->gate>s->amp?s->attack:s->release);
    if(s->fast<1.e-18f)s->fast=0.f;
    if(s->slow<1.e-18f)s->slow=0.f;
    if(s->amp<1.e-18f)s->amp=0.f;
    float transient=gs_clip((s->fast-s->slow)/(.008f+s->fast),0.f,.85f);
    return s->amp*(1.f-.92f*s->velvet*transient);
}

// SPDX-License-Identifier: GPL-3.0-only
// Sample-by-sample guitar articulation. No FFT, pitch tracking or lookahead.
#pragma once
#include "glassynth-core.h"
enum { SX_SENS=GS_COUNT,SX_VELVET,SX_BALANCE,SX_LEGATO,SX_SUSTAIN,SX_FOCUS,SX_BODY,SX_SHAPE,SX_COUNT };
typedef struct {
    float fast,slow,gate,amp,attack,release,fastA,slowA,openA,closeA,longAttack;
    float threshold,velvet,odd,even,sustain,gateScale;
    unsigned cooldown,reset,retriggerCount;
    unsigned legato,initialized;
    float focus, shape, bodyMix, bodyF[2], bodyQ[2], bodyInvQ[2], bodyA1[2], bodyA2[2], bodyA3[2], bodyZ1[2], bodyZ2[2];
    float resetA;
    unsigned resetFrames, cooldownFrames;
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
        s->fastA=gs_ms(7.f,sr);s->slowA=gs_ms(85.f,sr);
        s->openA=gs_ms(3.f,sr);s->closeA=gs_ms(55.f,sr);
        s->initialized=1;
    }
    const float attackMs=sx_attack_ms(attack);
    s->attack=gs_ms(attackMs,sr);
    s->longAttack=gs_clip(attackMs/200.f-.25f,0.f,1.f);
    s->release=gs_ms(sx_release_ms(release),sr);
    float sens=p[SX_SENS]*.01f,bal=p[SX_BALANCE]*.01f;
    s->threshold+=smooth*(.00004f+.00160f*(1.f-sens)*(1.f-sens)-s->threshold);
    s->gateScale=1.f/(.0012f+s->threshold);
    s->velvet+=smooth*(p[SX_VELVET]*.01f-s->velvet);
    s->odd+=smooth*(2.f*(1.f-bal)-s->odd);s->even+=smooth*(2.f*bal-s->even);
    s->sustain+=smooth*(p[SX_SUSTAIN]*.01f-s->sustain);
    s->legato=p[SX_LEGATO]!=0;
    // Adaptive articulation: slow attacks need a softer rearticulation and a
    // longer refractory period; a quiet gap can still open the next note.
    s->resetA=gs_ms(7.f+8.f*s->longAttack,sr);
    s->resetFrames=(unsigned)(sr*(.025f+.020f*s->longAttack));
    s->cooldownFrames=(unsigned)(sr*(.14f+.065f*s->longAttack));
    s->focus+=smooth*(gs_clip(p[SX_FOCUS]*.01f,0.f,1.f)-s->focus);
    s->shape+=smooth*(gs_clip(p[SX_SHAPE]*(1.f/63.f),0.f,1.f)-s->shape);
    // Original instrument-inspired formants, no measured/claimed VG8 match.
    // Frequencies and Q are interpolated at control rate; bounded TPT SVFs.
    // LLFX accepts a single relocation-free text section. On JieLi,
    // a non-volatile model dispatch is converted to four .Lswitch.table
    // constants in .rodata even with -fno-jump-tables. Keep selector
    // loads explicit (same model values, no new DSP operation).
    volatile unsigned kind=p[SX_BODY]<=4?p[SX_BODY]:0;
    float f1=310.f,f2=990.f,q1=1.6f,q2=2.1f;
    if(kind==2){f1=740.f;f2=1850.f;q1=2.5f;q2=2.6f;}
    else if(kind==3){f1=460.f;f2=1350.f;q1=2.3f;q2=2.8f;}
    else if(kind==4){f1=180.f;f2=620.f;q1=1.2f;q2=1.5f;}
    s->bodyMix+=smooth*((kind?1.f:0.f)-s->bodyMix);
    if(!kind && s->bodyMix<.00001f)return;
    for(unsigned i=0;i<2;++i){
        float f=i?f2:f1,q=i?q2:q1;
        if(!s->bodyF[i]){s->bodyF[i]=f;s->bodyQ[i]=q;}
        else {s->bodyF[i]+=smooth*(f-s->bodyF[i]);s->bodyQ[i]+=smooth*(q-s->bodyQ[i]);}
        float x=3.14159265f*gs_clip(s->bodyF[i],40.f,sr*.19f)/sr,z=x*x;
        float g=x*(1.f+z*(.33333333f+z*.13333333f));
        s->bodyInvQ[i]=1.f/s->bodyQ[i];
        s->bodyA1[i]=1.f/(1.f+g*(g+s->bodyInvQ[i]));
        s->bodyA2[i]=g*s->bodyA1[i];s->bodyA3[i]=g*s->bodyA2[i];
    }
}
GS_INLINE float sx_step(DreamEnvelope*s,float x,float sr){
    (void)sr;
    float m=gs_abs(x);
    // Peak-follow with a slower fall: avoid gain pumping at Bass VI fundamentals.
    s->fast+=(m-s->fast)*(m>s->fast?s->fastA:s->closeA);
    s->slow+=s->slowA*(s->fast-s->slow);
    float threshold=s->threshold;
    float target=gs_clip((s->fast-threshold)*s->gateScale,0.f,1.f);
    // A refractory period and filtered transient detector prevent the lowest
    // Bass VI string from repeatedly resetting the envelope each cycle.
    if(s->cooldown)--s->cooldown;
    if(!s->legato&&!s->cooldown){
        const unsigned opening=target>.35f&&s->gate<.12f;
        const unsigned accent=s->gate>.20f&&s->fast>s->slow*(1.85f+.30f*s->longAttack)+.003f;
        // A fresh onset after a quiet gap can retrigger even while the old
        // amplitude envelope is still high from a long release.
        if(opening|| (accent&&s->amp>.12f)){
            s->cooldown=s->cooldownFrames;
            if(s->amp>.12f){s->reset=s->resetFrames;++s->retriggerCount;}
        }
    }
    if(s->legato)s->reset=0;
    s->gate+=(target-s->gate)*(target>s->gate?s->openA:s->closeA);
    if(s->reset){--s->reset;s->amp+=s->resetA*(0.f-s->amp);}
    else s->amp+=(s->gate-s->amp)*(s->gate>s->amp?s->attack:s->release);
    if(s->fast<1.e-18f)s->fast=0.f;
    if(s->slow<1.e-18f)s->slow=0.f;
    if(s->amp<1.e-18f)s->amp=0.f;
    // Slow swells use a soft-knee amplitude curve and automatic pick rejection.
    // The control is continuous and never switches the audio waveform abruptly.
    const float longAttack=s->longAttack;
    float transient=gs_clip((s->fast-s->slow)/(.008f+s->fast),0.f,.92f);
    float velvet=s->velvet+(1.f-s->velvet)*longAttack*.85f;
    return s->amp*(1.f-longAttack*(1.f-s->amp))*(1.f-.92f*velvet*transient);
}

// Parallel resonant contribution, applied exclusively to synthesized signal.
GS_INLINE float sx_body_step(DreamEnvelope*s,float x){
    if(s->bodyMix<.00001f){s->bodyZ1[0]=s->bodyZ1[1]=s->bodyZ2[0]=s->bodyZ2[1]=0.f;return x;}
    float sum=0.f;
    for(unsigned i=0;i<2;++i){
        float v3=x-s->bodyZ2[i];
        float bp=s->bodyA1[i]*s->bodyZ1[i]+s->bodyA2[i]*v3;
        float lp=s->bodyZ2[i]+s->bodyA2[i]*s->bodyZ1[i]+s->bodyA3[i]*v3;
        s->bodyZ1[i]=2.f*bp-s->bodyZ1[i];s->bodyZ2[i]=2.f*lp-s->bodyZ2[i];
        if(gs_abs(s->bodyZ1[i])<1.e-18f)s->bodyZ1[i]=0.f;
        if(gs_abs(s->bodyZ2[i])<1.e-18f)s->bodyZ2[i]=0.f;
        sum+=bp*s->bodyInvQ[i];
    }
    return x+s->bodyMix*.48f*sum;
}

GS_INLINE void sx_decode_native(const uint8_t*p,uint8_t*raw){
    for(unsigned i=0;i<SX_FOCUS;++i)raw[i]=p[i];
    raw[SX_FOCUS]=p[14]&127u;
    raw[SX_BODY]=(uint8_t)(((p[14]>>7)|(p[15]<<1))&7u);
    raw[SX_SHAPE]=p[15]>>2;
}
GS_INLINE void sx_encode_native(const uint8_t*raw,uint8_t*p){
    for(unsigned i=0;i<SX_FOCUS;++i)p[i]=raw[i];
    p[14]=(uint8_t)((raw[SX_FOCUS]&127u)|((raw[SX_BODY]&1u)<<7));
    p[15]=(uint8_t)(((raw[SX_BODY]>>1)&3u)|((raw[SX_SHAPE]&63u)<<2));
}

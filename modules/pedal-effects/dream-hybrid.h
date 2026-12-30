// SPDX-License-Identifier: GPL-3.0-only
// Dream Synth OS 0.7.1 single-path guitar-driven models.
// Converter bend adapted from auxdealer VG-8 core/analog.h (GPLv3),
// revision of README sha 094aa6d2d52a335181c2a0282cdb90814952e6e5.
// Source: https://github.com/1red-ryu/vg-8/blob/main/core/analog.h
// No Roland images, coefficients fitted to Roland patches, or note detector.
#pragma once
#include "bowed-core.h"
#include "bowed-harmonic-core.h"
#ifdef __cplusplus
#include <new>
#endif
enum { DH_REED, DH_GLASS, DH_DEEP, DH_POLY, DH_MODELS };
typedef struct {
    union { BowState bow; HarmonicState harmonic; } core; // one model per instance; reset on model change
    float low,high,post,fast,slow,loA,hiA,postA,fastA,slowA,mix,level,smooth,focus,shape,drive;
    float inputDC, inputLP, dcA, inputA;
    unsigned initialized;
} DreamHybrid;
GS_INLINE float dh_converter_bend(float x) {
    x=gs_clip(x,-1.2f,1.2f);
    return x+2.8e-4f*x*x+5.6e-4f*x*x*x;
}
// Control projection preserves every exposed parameter. The dry path bypasses
// the model's voicing; the shared engines run wet at a fixed unity level.
GS_INLINE void dh_params(const uint8_t*raw,uint8_t*p) {
    for(unsigned i=0;i<SX_COUNT;i++)p[i]=raw[i];
    p[GS_MIX]=100;p[GS_LEVEL]=50;
}
GS_INLINE float dh_sample(DreamHybrid*s,float x,const uint8_t*raw,const uint8_t*wetp,float sr,unsigned mode) {
    if(!s->initialized) {
#ifdef __cplusplus
        // Explicitly begin the selected trivial union member's lifetime.
        if(mode==DH_REED||mode==DH_GLASS) new (&s->core.harmonic) HarmonicState{};
        else new (&s->core.bow) BowState{};
#endif
        // VG-8 analog.h InputFilter uses AC coupling and an input low-pass.
        // Original bounded single-pole approximation for mono DI at native rate.
        s->dcA=gs_coeff(8.f,sr);s->inputA=gs_coeff(12500.f,sr);
        s->loA=gs_coeff(mode==DH_DEEP?100.f:190.f,sr);
        s->hiA=gs_coeff(mode==DH_GLASS?2700.f:1500.f,sr);
        s->postA=gs_coeff(mode==DH_GLASS?5450.f:mode==DH_DEEP?1900.f:mode==DH_REED?2700.f:3900.f,sr);
        s->fastA=gs_ms(3.f,sr);s->slowA=gs_ms(65.f,sr);s->smooth=gs_ms(12.f,sr);
        s->mix=raw[GS_MIX]*.01f;s->level=raw[GS_LEVEL]*.02f;
        s->focus=raw[SX_FOCUS]*.01f;s->shape=raw[SX_SHAPE]*(1.f/63.f);s->drive=raw[GS_DRIVE]*.01f;s->initialized=1;
    }
    x=gs_clip(x,-4.f,4.f);
    s->mix+=s->smooth*(raw[GS_MIX]*.01f-s->mix);
    s->level+=s->smooth*(raw[GS_LEVEL]*.02f-s->level);
    // Keep the dry path unchanged; condition only the nonlinear wet path.
    s->inputDC+=s->dcA*(x-s->inputDC);
    s->inputLP+=s->inputA*((x-s->inputDC)-s->inputLP);
    float h=s->inputLP;
    s->low+=s->loA*(h-s->low);s->high+=s->hiA*(h-s->high);
    float m=gs_abs(h);
    s->fast+=s->fastA*(m-s->fast);s->slow+=s->slowA*(m-s->slow);
    // Inspired by the upstream Tone Match approach, but tuned to mono DI
    // rather than inversely matching a particular hexaphonic pickup.
    s->focus+=s->smooth*(raw[SX_FOCUS]*.01f-s->focus);
    s->shape+=s->smooth*(raw[SX_SHAPE]*(1.f/63.f)-s->shape);
    s->drive+=s->smooth*(raw[GS_DRIVE]*.01f-s->drive);
    float focus=s->focus,shape=s->shape;
    float accent=s->fast>s->slow?gs_clip((s->fast-s->slow)/(.012f+s->fast),0.f,.85f):0.f;
    float t=h;
    if(mode==DH_REED)t=h+.32f*(s->high-s->low)-.24f*(h-s->high);
    else if(mode==DH_GLASS)t=h+(.38f+.45f*shape)*(h-s->high)-.16f*s->low;
    else if(mode==DH_DEEP)t=h+(.35f+.5f*focus)*s->low-.22f*(h-s->high);
    else t=h+.27f*(s->high-s->low)+.18f*(h-s->high);
    // Bounded input-driven asymmetric soft compression, not an oscillator.
    float drive=s->drive;
    t=t*(1.f+.35f*drive)/(1.f+(.3f+.55f*drive)*gs_abs(t));
    t=dh_converter_bend(t);
    float wet=(mode==DH_REED||mode==DH_GLASS)?hs_sample(&s->core.harmonic,t,wetp,sr):
              bow_sample(&s->core.bow,t,wetp,sr);
    s->post+=s->postA*(wet-s->post);
    float color=mode==DH_GLASS?.25f:mode==DH_DEEP?.65f:.45f;
    wet+=color*(s->post-wet);
    // Suppress pick overshoot; do not generate or delay notes.
    wet*=1.f-(mode==DH_REED?.15f:mode==DH_GLASS?.05f:.24f)*accent;
    float y=(x*(1.f-s->mix)+wet*s->mix)*s->level;
    if(y>.8f)y=.8f+(y-.8f)/(1.f+5.f*(y-.8f));
    if(y<-.8f)y=-.8f+(y+.8f)/(1.f-5.f*(y+.8f));
    return gs_clip(y,-1.f,1.f);
}

// SPDX-License-Identifier: GPL-3.0-only
// Experimental input-driven bowed timbre, not a reconstruction of Roland HRM.
// No pitch detector, voice allocation, free-running oscillator or hard clipping
// in the synthesis path. The guitar itself supplies the phase and articulation.
#pragma once
#include "bowed-envelope.h"
enum { BOW_BANDS=6, BOW_CONTROL=16 };
typedef struct { float ic1,ic2; } BowFilter;
typedef struct {
    BowFilter bands[BOW_BANDS], color;
    float bandEnv[BOW_BANDS], sideDC[BOW_BANDS], g[BOW_BANDS], a1[BOW_BANDS], a2[BOW_BANDS], a3[BOW_BANDS];
    float p[GS_COUNT], dc, fast, slow, onset, gate, sustain, wetDC, outputEnv;
    float dcA,fastA,slowA,riseA,fallA,sideA,gateOpenA,gateCloseA,holdA,c1,c2,c3;
    uint32_t initialized,tick;
    DreamEnvelope envelope;
} BowState;
GS_INLINE void bow_coeff(float f,float sr,float q,float *g,float *a1,float *a2,float *a3) {
    float x=3.14159265f*gs_clip(f,12.f,sr*.19f)/sr,z=x*x;
    *g=x*(1.f+z*(.33333333f+z*.13333333f));
    *a1=1.f/(1.f+(*g)*(*g+1.f/q));*a2=*g**a1;*a3=*g**a2;
}
GS_INLINE void bow_svf(BowFilter *s,float x,float a1,float a2,float a3,float *bp,float *lp) {
    float v3=x-s->ic2;
    *bp=a1*s->ic1+a2*v3;*lp=s->ic2+a2*s->ic1+a3*v3;
    s->ic1=2.f**bp-s->ic1;s->ic2=2.f**lp-s->ic2;
    if(gs_abs(s->ic1)<1.e-18f)s->ic1=0.f;
    if(gs_abs(s->ic2)<1.e-18f)s->ic2=0.f;
}
GS_INLINE void bow_control(BowState *s,const uint8_t *raw,float sr) {
    float smooth=gs_ms(14.f,sr/BOW_CONTROL);
    for(unsigned i=0;i<GS_COUNT;i++){
        float v=gs_clip(raw[i]*.01f,0.f,1.f);
        if(!s->initialized)s->p[i]=v;else s->p[i]+=smooth*(v-s->p[i]);
    }
    const float *p=s->p;
    if(!s->initialized){
        // Explicit constants avoid compiler-generated lookup tables/relocations
        // in the native LLFX text-only ABI.
        bow_coeff(42.f,sr,1.35f,&s->g[0],&s->a1[0],&s->a2[0],&s->a3[0]);
        bow_coeff(110.f,sr,1.35f,&s->g[1],&s->a1[1],&s->a2[1],&s->a3[1]);
        bow_coeff(220.f,sr,1.35f,&s->g[2],&s->a1[2],&s->a2[2],&s->a3[2]);
        bow_coeff(440.f,sr,1.35f,&s->g[3],&s->a1[3],&s->a2[3],&s->a3[3]);
        bow_coeff(880.f,sr,1.35f,&s->g[4],&s->a1[4],&s->a2[4],&s->a3[4]);
        bow_coeff(1760.f,sr,1.35f,&s->g[5],&s->a1[5],&s->a2[5],&s->a3[5]);
        s->dcA=gs_coeff(13.f,sr);s->sideA=gs_coeff(17.f,sr);
        s->fastA=gs_ms(12.f,sr);s->slowA=gs_ms(65.f,sr);
        s->gateOpenA=gs_ms(2.f,sr);s->gateCloseA=gs_ms(80.f,sr);
        s->holdA=gs_ms(45.f,sr);
    }
    sx_control(&s->envelope,raw,sr,p[GS_ATTACK],p[GS_RELEASE]);
    s->riseA=s->envelope.attack;
    s->fallA=gs_ms(40.f+330.f*p[GS_RELEASE]*p[GS_RELEASE],sr);
    // Touch moves the low-pass cutoff; the lower end remains intact for Bass VI.
    float cutoff=420.f+3100.f*p[GS_TONE]*p[GS_TONE]+2600.f*p[GS_SWEEP]*gs_clip(s->slow*8.f,0.f,1.f);
    float g;
    bow_coeff(cutoff,sr,.67f+1.15f*p[GS_RESONANCE]*p[GS_RESONANCE],&g,&s->c1,&s->c2,&s->c3);
    s->initialized=1;
}
GS_INLINE void bow_band(BowState*s,unsigned b,float h,float weight,float ow,float*f,float*oct){
    const float*p=s->p;
        float bp,lp;bow_svf(&s->bands[b],h,s->a1[b],s->a2[b],s->a3[b],&bp,&lp);
        // Narrow-band energy normalization retains notes and reduces interaction
        // between bass/mid/treble components. Octave enrichment is restricted
        // to these bands rather than distorting the complete guitar signal.
        float v=bp*(1.f/1.35f),absV=gs_abs(v);
        s->bandEnv[b]+=(absV-s->bandEnv[b])*(absV>s->bandEnv[b]?s->fastA:s->fallA);
        float env=s->bandEnv[b];
        // Soft, envelope-referenced waveshaping. This replaces the previous
        // mostly-linear filtered DI with independently generated even/odd
        // harmonic components. No pitch tracking or full-band hard clipping.
        const float z=v/(.003f+.75f*env+.48f*absV);
        const float z2=z*z;
        // Protect low fundamentals from nonlinear intermodulation while
        // retaining texture and independent even/odd harmonic shaping.
        const float focus=s->envelope.focus*(b==0?1.f:b==1?.72f:b==2?.20f:0.f);
        const float shape=s->envelope.shape;
        // Warm harmonic tilt: emphasize mid odd components, soften the
        // highest nonlinear components instead of a broadband treble boost.
        const float odd=v*(z2-.95f)*(1.f-.75f*focus)*(1.f+shape*(b==2||b==3?.45f:b>=4?-.48f:0.f));
        const float texture=p[GS_DRIVE];
        *f+=weight*((.52f-.36f*texture+.28f*focus)*v+(.12f+.85f*texture)*odd*s->envelope.odd);
        const float q2=v*z;
        s->sideDC[b]+=(q2-s->sideDC[b])*s->sideA;
        *oct+=(q2-s->sideDC[b])*ow*(1.f-.86f*focus)*(1.f-shape*(b>=4?.65f:b<=1?.25f:0.f));

}
GS_INLINE float bow_sample(BowState *s,float x,const uint8_t *raw,float sr) {
    if(!s->tick){bow_control(s,raw,sr);s->tick=BOW_CONTROL;}--s->tick;
    x=gs_clip(x,-4.f,4.f);
    s->dc+=s->dcA*(x-s->dc);float h=x-s->dc;
    float m=gs_abs(h);
    s->fast+=(m-s->fast)*s->fastA;
    s->slow+=(m-s->slow)*s->slowA;
    const float swell=sx_step(&s->envelope,h,sr);
    float leveling=1.f/(.016f+s->slow);
    // Soft compression of the envelope, not of individual waveform samples.
    float target=gs_clip(.055f*leveling,.65f,3.8f);
    target=1.f+(target-1.f)*2.f*s->envelope.sustain;
    target=gs_clip(target,.35f,5.f);
    s->sustain+=(target-s->sustain)*s->holdA;
    const float *p=s->p;
    float f=0.f,oct=0.f;
    bow_band(s,0,h,.95f,.72f,&f,&oct);
    bow_band(s,1,h,1.05f,.85f,&f,&oct);
    bow_band(s,2,h,1.f,1.f,&f,&oct);
    bow_band(s,3,h,1.15f,1.f,&f,&oct);
    bow_band(s,4,h,1.05f,.35f,&f,&oct);
    bow_band(s,5,h,.65f,.35f,&f,&oct);
    float wet=(.47f*f+(.12f+3.6f*p[GS_OCTAVE]*(.45f+.55f*p[GS_OCTAVE]))*oct*s->envelope.even)*s->sustain;
    float bp,lp;bow_svf(&s->color,wet,s->c1,s->c2,s->c3,&bp,&lp);
    wet=sx_body_step(&s->envelope,lp);
    s->wetDC+=(wet-s->wetDC)*s->dcA;wet-=s->wetDC;
    // Slow Gear-like final VCA: also masks filter and waveshaper onset.
    wet*=swell;
    // Keep headroom from the low-level DI through to the DAW. Transparent
    // normal-level output; safety clamp acts only on excursions above full scale.
    float y=(x*(1.f-p[GS_MIX])+wet*p[GS_MIX]*1.50f)*p[GS_LEVEL]*2.f;
    if(y>.8f)y=.8f+(y-.8f)/(1.f+5.f*(y-.8f));
    if(y<-.8f)y=-.8f+(y+.8f)/(1.f-5.f*(y+.8f));
    return gs_clip(y,-1.f,1.f);
}

// SPDX-License-Identifier: GPL-3.0-only
// Enhanced version of original three-band Dream Synth algorithm.
// The dry signal is included only by the explicit mix control.
#pragma once
#include "bowed-envelope.h"
typedef struct { GlassState core; DreamEnvelope envelope; } HarmonicState;
GS_INLINE float hs_band(GlassState*s,const DreamEnvelope*e1,unsigned i,float v,float weight){
    const float m=gs_abs(v);
    s->bandEnv[i]+=(m-s->bandEnv[i])*(m>s->bandEnv[i]?s->atk:s->rel);
    const float e=s->bandEnv[i],drive=s->pole[GS_DRIVE],oct=s->pole[GS_OCTAVE];
    // Envelope-followed, polarity-preserving saturation and strong full-wave
    // octave synthesis. Distinct from the bowed engine's six narrow bands.
    const float z=v/(.0035f+e*.72f+gs_abs(v)*(.28f+.50f*(1.f-drive)));
    const float reed=z/(1.f+gs_abs(z)*.4f);
    const float amplitude=e+.18f*m;
    const float focus=e1->focus*(i==0?1.f:i==1?.25f:0.f);
    const float shape=e1->shape;
    return weight*(amplitude*((.95f-.60f*oct)*reed*e1->odd*(1.f-.55f*focus)*(1.f+shape*(i==1?.4f:i==2?-.5f:0.f))+(1.4f+6.6f*oct)*gs_abs(reed)*e1->even*(1.f-.85f*focus)*(1.f-shape*(i==2?.65f:i==0?.25f:0.f)))+.45f*focus*v);
}
GS_INLINE float hs_sample(HarmonicState*state,float x,const uint8_t*p,float sr){
    GlassState*s=&state->core;DreamEnvelope*e=&state->envelope;
    if(!s->tick){const unsigned init=!s->initialized;gs_control(s,p,sr);sx_control(e,p,sr,s->pole[GS_ATTACK],s->pole[GS_RELEASE]);s->tick=GS_CONTROL_INTERVAL;if(init){s->low=gs_coeff(125.f,sr);s->high=gs_coeff(900.f,sr);s->dcIn=gs_coeff(12.f,sr);s->dcWet=gs_coeff(18.f,sr);}}--s->tick;
    x=gs_clip(x,-4.f,4.f);
    s->inputDC+=s->dcIn*(x-s->inputDC);float h=x-s->inputDC;
    s->splitLow+=s->low*(h-s->splitLow);s->splitHigh+=s->high*(h-s->splitHigh);
    float m=gs_abs(h);s->env+=(m-s->env)*(m>s->env?s->atk:s->rel);
    float swell=sx_step(e,h,sr);
    float acc=hs_band(s,e,0,s->splitLow,1.15f)+hs_band(s,e,1,s->splitHigh-s->splitLow,1.75f)+hs_band(s,e,2,h-s->splitHigh,.85f);
    s->wetDC+=s->dcWet*(acc-s->wetDC);float wet=acc-s->wetDC;
    float v3=wet-s->ic2,v1=s->a1*s->ic1+s->a2*v3,v2=s->ic2+s->a2*s->ic1+s->a3*v3;
    s->ic1=2.f*v1-s->ic1;s->ic2=2.f*v2-s->ic2;
    if(gs_abs(s->ic1)<1.e-18f)s->ic1=0.f;
    if(gs_abs(s->ic2)<1.e-18f)s->ic2=0.f;
    float support=gs_clip(1.f+(e->sustain-.5f)*(.06f/(.02f+e->slow)-1.f),.55f,1.8f);
    float mix=s->pole[GS_MIX],y=(x*(1.f-mix)+sx_body_step(e,v2)*mix*1.15f*swell*support)*s->pole[GS_LEVEL]*2.f;
    if(y>.8f)y=.8f+(y-.8f)/(1.f+5.f*(y-.8f));
    if(y<-.8f)y=-.8f+(y+.8f)/(1.f-5.f*(y+.8f));
    return gs_clip(y,-1.f,1.f);
}

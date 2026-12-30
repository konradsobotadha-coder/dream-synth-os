// SPDX-License-Identifier: GPL-3.0-only
// Test the production five-block native pipeline against the desktop DSP, including HOLD.
#include "../modules/pedal-effects/bowed-core.h"
#include "../modules/pedal-effects/bowed-harmonic-core.h"
#include "../modules/pedal-effects/bowed-params.h"
#include "../modules/pedal-effects/bowed-fx.h"
#include "../modules/pedal-effects/bowed-freeze.h"
#include "llfx.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
void pad_process(void*,const uint8_t*,int32_t*,unsigned);
void harmonic_process(void*,const uint8_t*,int32_t*,unsigned);
void freeze_process(void*,const uint8_t*,int32_t*,unsigned);
void chorus_process(void*,const uint8_t*,int32_t*,unsigned);
void delay_process(void*,const uint8_t*,int32_t*,unsigned);
void reverb_process(void*,const uint8_t*,int32_t*,unsigned);
typedef struct {BowState b[2];HarmonicState h[2];BowFreeze f;BowChorus c;BowDelay d;BowReverb r;} Chain;
static Chain native,small,desktop;
static void run(Chain*s,int32_t*p,unsigned n,const uint8_t*v,const uint8_t*packed,const uint8_t*ch){
  if(v[BP_MODE]) harmonic_process(s->h,packed,p,n);else pad_process(s->b,packed,p,n);
  freeze_process(&s->f,v+BP_FREEZE_ON,p,n);
  chorus_process(&s->c,ch,p,n);delay_process(&s->d,v+BP_DL_ON,p,n);reverb_process(&s->r,v+BP_RV_ON,p,n);
}
int main(void){
  for(int program=0;program<BP_PROGRAMS;program++){
    memset(&native,0,sizeof native);memset(&small,0,sizeof small);memset(&desktop,0,sizeof desktop);
    uint8_t v[BP_COUNT],synth[SX_COUNT],packed[16],ch[BC_COUNT];memcpy(v,bp_presets[program],sizeof v);
    v[BP_DL_ON]=1;bp_synth_values(v,synth);sx_encode_native(synth,packed);bp_chorus_values(v,ch);
    float maxerr=0;
    for(unsigned n=0;n<48000*3;n+=16){
      int32_t p[32],q[32];float expected[32];
      v[BP_FREEZE_ON]=n>=48000&&n<96000;
      for(unsigned j=0;j<16;j++){
        unsigned k=n+j;float l=k<48000?.09f*sinf(k*.0144f)+.03f*sinf(k*.042f):0.f;
        float r=k<48000?.08f*sinf(k*.0152f):0.f;
        p[2*j]=(int32_t)(l*LLFX_FS);p[2*j+1]=(int32_t)(r*LLFX_FS);
        l=p[2*j]*(1.f/LLFX_FS);r=p[2*j+1]*(1.f/LLFX_FS);
        if(v[BP_MODE]){l=hs_sample(&desktop.h[0],l,synth,48000);r=hs_sample(&desktop.h[1],r,synth,48000);}
        else {l=bow_sample(&desktop.b[0],l,synth,48000);r=bow_sample(&desktop.b[1],r,synth,48000);}
        bow_freeze(&desktop.f,&l,&r,v+BP_FREEZE_ON,48000);bow_chorus(&desktop.c,&l,&r,ch,48000);
        bow_delay(&desktop.d,&l,&r,v+BP_DL_ON,48000);bow_reverb(&desktop.r,&l,&r,v+BP_RV_ON,48000);
        expected[2*j]=l;expected[2*j+1]=r;
      }
      memcpy(q,p,sizeof p);run(&native,p,16,v,packed,ch);run(&small,q,8,v,packed,ch);run(&small,q+16,8,v,packed,ch);
      CHECK(!memcmp(p,q,sizeof p));
      for(unsigned j=0;j<32;j++){CHECK(isfinite(expected[j]));maxerr=fmaxf(maxerr,fabsf(expected[j]-p[j]*(1.f/LLFX_FS)));}
    }
    printf("program %d full-chain 8/16 exact, peak float/native difference %.7f FS\n",program,maxerr);
    CHECK(maxerr<.005f);
  }
  return 0;
}

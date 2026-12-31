// SPDX-License-Identifier: GPL-3.0-only
// Stress both engines and FX with parameter automation and sample rate changes.
#define BFX_MAX_RATE 192000
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-freeze.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static uint32_t rng=12345;
static unsigned random_value(void){rng=rng*1664525u+1013904223u;return (rng>>16);}
int main(void){
    static BowState b[2];static HarmonicState h[2];static BowDelay dl;static BowChorus ch;static BowReverb rv;static BowFreeze fr;
    const float rates[]={44100.f,48000.f,96000.f,192000.f};
    for(unsigned r=0;r<4;r++)for(unsigned mode=0;mode<2;mode++){
        float rate=rates[r];uint8_t p[BP_COUNT],s[SX_COUNT];memcpy(p,bp_presets[mode?2:4],sizeof p);bp_synth_values(p,s);
        memset(b,0,sizeof b);memset(h,0,sizeof h);memset(&dl,0,sizeof dl);memset(&ch,0,sizeof ch);memset(&rv,0,sizeof rv);memset(&fr,0,sizeof fr);
        // Initial silence is exact; then random controls (including endpoints)
        // change every 257 frames, before returning to silence.
        for(unsigned n=0;n<(unsigned)(rate*2);n++){
            if(n>=512&&n%257==0){
                for(unsigned i=0;i<BP_COUNT;i++)p[i]=(uint8_t)(random_value()%101);
                p[BP_MODE]=(uint8_t)mode;p[BP_CH_ON]=random_value()%2;p[BP_DL_ON]=random_value()%2;p[BP_RV_ON]=random_value()%2;p[BP_LEGATO]=random_value()%2;p[BP_BODY]=random_value()%5;p[BP_SHAPE]=random_value()%64;p[BP_VINTAGE]=random_value()%2;p[BP_FREEZE_ON]=random_value()%2;
                bp_synth_values(p,s);
            }
            float x=n<512?0.f:.1f*sinf(n*(6.2831853f*46.25f/rate))+.03f*((float)(int)(random_value()%201)-100.f)*.01f;
            float l=mode?hs_sample(&h[0],x,s,rate):bow_sample(&b[0],x,s,rate);
            float rr=mode?hs_sample(&h[1],x*.8f,s,rate):bow_sample(&b[1],x*.8f,s,rate);
            uint8_t chp[BC_COUNT];bp_chorus_values(p,chp);bow_freeze(&fr,&l,&rr,p+BP_FREEZE_ON,rate);bow_chorus(&ch,&l,&rr,chp,rate);bow_delay(&dl,&l,&rr,p+BP_DL_ON,rate);bow_reverb(&rv,&l,&rr,p+BP_RV_ON,rate);
            CHECK(isfinite(l)&&isfinite(rr)&&fabsf(l)<=1&&fabsf(rr)<=1);
            if(n<512)CHECK(l==0.f&&rr==0.f);
        }
        printf("PASS stress mode %u at %.0f Hz\n",mode,rate);
    }
    return 0;
}

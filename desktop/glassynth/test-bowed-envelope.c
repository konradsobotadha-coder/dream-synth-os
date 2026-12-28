// SPDX-License-Identifier: GPL-3.0-only
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static float envelope(int atk,int rel,int sens,int vel,int legato,float level,unsigned n){
    uint8_t p[SX_COUNT];bp_synth_values(bp_presets[4],p);
    p[SX_SENS]=sens;p[SX_VELVET]=vel;p[SX_LEGATO]=legato;
    DreamEnvelope e={0};sx_control(&e,p,48000,atk*.01f,rel*.01f);
    float v=0.f;
    for(unsigned i=0;i<n;i++)v=sx_step(&e,level*sinf(i*.0144f),48000);
    return v;
}
int main(void){
    CHECK(sx_attack_ms(0.f)==2.f&&sx_attack_ms(1.f)==1500.f);
    CHECK(sx_release_ms(0.f)==20.f&&fabsf(sx_release_ms(1.f)-2000.f)<.01f);
    float quick=envelope(5,70,50,0,1,.08f,4800),slow=envelope(100,70,50,0,1,.08f,4800);
    printf("attack envelope at 100ms: quick %.4f, slow %.4f\n",quick,slow);
    CHECK(quick>.85f&&slow<.15f&&slow<quick*.3f);
    float low=envelope(5,70,0,0,1,.001f,48000),hi=envelope(5,70,100,0,1,.001f,48000);
    printf("quiet input sensitivity: low %.4f high %.4f\n",low,hi);CHECK(hi>low+.15f);
    uint8_t relp[SX_COUNT];bp_synth_values(bp_presets[4],relp);
    DreamEnvelope shortrel={0},longrel={0};
    sx_control(&shortrel,relp,48000,.05f,0.f);sx_control(&longrel,relp,48000,.05f,1.f);
    for(int n=0;n<48000;n++){float x=n<24000?.08f*sinf(n*.0144f):0.f;sx_step(&shortrel,x,48000);sx_step(&longrel,x,48000);}
    CHECK(shortrel.amp<.05f&&longrel.amp>.5f);
    printf("release envelope 500ms after silence: short %.4f, long %.4f\n",shortrel.amp,longrel.amp);
    // Compare smooth vs ordinary picking and note rearticulation on sustained input.
    float velvet0=envelope(5,70,50,0,1,.08f,400),velvet100=envelope(5,70,50,100,1,.08f,400);
    CHECK(velvet100<velvet0*.85f);
    uint8_t p[SX_COUNT];bp_synth_values(bp_presets[4],p);
    DreamEnvelope leg={0},retrigger={0};
    p[SX_LEGATO]=1;sx_control(&leg,p,48000,.12f,.8f);
    p[SX_LEGATO]=0;sx_control(&retrigger,p,48000,.12f,.8f);
    for(int n=0;n<48000;n++){
        const float x=(n<24000?.016f:.14f)*sinf(n*.0144f);
        sx_step(&leg,x,48000);sx_step(&retrigger,x,48000);
    }
    printf("legato/retrigger count %u/%u\n",leg.retriggerCount,retrigger.retriggerCount);
    CHECK(leg.retriggerCount==0&&retrigger.retriggerCount>0&&retrigger.retriggerCount<6);
    // A new strum after a short gap must reset an envelope still held up
    // by a long release, even though the input gate has fully closed.
    DreamEnvelope gapLeg={0},gapRetrig={0};p[SX_LEGATO]=1;sx_control(&gapLeg,p,48000,.05f,1.f);
    p[SX_LEGATO]=0;sx_control(&gapRetrig,p,48000,.05f,1.f);
    for(int n=0;n<48000;n++){
        float x=n<24000?.08f*sinf(n*.0144f):n<34000?0.f:.08f*sinf(n*.0144f);
        sx_step(&gapLeg,x,48000);sx_step(&gapRetrig,x,48000);
    }
    printf("gap legato/retrigger count %u/%u\n",gapLeg.retriggerCount,gapRetrig.retriggerCount);
    CHECK(gapLeg.retriggerCount==0&&gapRetrig.retriggerCount==1);
    // Measure both harmonic-balance endpoints using a 110 Hz input.
    double ratios[2];
    for(int i=0;i<2;i++){
        BowState b={0};bp_synth_values(bp_presets[0],p);p[SX_BALANCE]=i?100:0;p[GS_ATTACK]=10;
        double a=0,c=0,d=0,f=0;
        for(int n=0;n<96000;n++){double w=6.28318530718*110*n/48000;float y=bow_sample(&b,.08f*sinf((float)w),p,48000);if(n>=48000){a+=y*sin(w);c+=y*cos(w);d+=y*sin(2*w);f+=y*cos(2*w);}}
        ratios[i]=10*log10((d*d+f*f+1.e-12)/(a*a+c*c+1.e-12));
    }
    printf("balance odd/even endpoint H2/H1 %.1f / %.1f dB\n",ratios[0],ratios[1]);CHECK(ratios[1]>ratios[0]+10);
    // Delay on: expect an audible reflection at the configured 345 ms tap.
    static BowDelay dl;uint8_t dp[]={1,100,50,35};double early=0,late=0;
    for(int i=0;i<48000;i++){
        float l=i<480?.12f:0.f,r=l;bow_delay(&dl,&l,&r,dp,48000);
        if(i>1000&&i<11000)early+=l*l+r*r;
        if(i>12000&&i<18000)late+=l*l+r*r;
        CHECK(isfinite(l)&&isfinite(r)&&fabsf(l)<=1&&fabsf(r)<=1);
    }
    printf("delay repeat energy %g (pre-repeat %g)\n",late,early);CHECK(late>.01&&early<.0001);
    // Factory swell is fully wet synthesis without any spatial effects.
    CHECK(bp_presets[4][GS_MIX]==100&&bp_presets[4][BP_MODE]==BP_BOWED&&bp_presets[4][BP_CH_ON]==0&&bp_presets[4][BP_DL_ON]==0&&bp_presets[4][BP_RV_ON]==0);
    puts("PASS attack, release ranges, sensitivity, velvet, legato, even/odd balance, delay and swell factory preset");
    return 0;
}

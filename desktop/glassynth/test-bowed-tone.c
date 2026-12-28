// SPDX-License-Identifier: GPL-3.0-only
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <stdio.h>
#include <math.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
    const double w=6.283185307179586*110./48000.;
    double hratio[BP_PROGRAMS];
    for(int p=0;p<BP_PROGRAMS;p++){
        BowState b={0};HarmonicState h={0};uint8_t synth[SX_COUNT];bp_synth_values(bp_presets[p],synth);double s1=0,c1=0,s2=0,c2=0,peak=0;
        for(int i=0;i<144000;i++){
            float x=.08f*sinf((float)(w*i));
            float y=bp_presets[p][BP_MODE]?hs_sample(&h,x,synth,48000):bow_sample(&b,x,synth,48000);
            CHECK(isfinite(y)&&fabsf(y)<1.f);peak=fmax(peak,fabs(y));
            if(i>=96000){s1+=y*sin(w*i);c1+=y*cos(w*i);s2+=y*sin(2*w*i);c2+=y*cos(2*w*i);}
        }
        hratio[p]=10*log10((s2*s2+c2*c2)/(s1*s1+c1*c1));
        printf("preset %d: second harmonic relative to fundamental %.1f dB; peak %.3f\n",p,hratio[p],peak);
        CHECK(peak>.005);
    }
    CHECK(hratio[0]>3&&hratio[0]-hratio[1]>8&&hratio[2]>0&&fabs(hratio[2]-hratio[0])>3);
    static BowReverb r;double late=0,early=0;
    for(int n=0;n<48000*7;n++){
        float l=n<48000?.12f*sinf((float)(w*n)):0.f,rr=l;
        bow_reverb(&r,&l,&rr,bp_presets[0]+BP_RV_ON,48000);
        if(n>=48000&&n<96000)early+=l*l+rr*rr;
        if(n>=48000*4&&n<48000*5)late+=l*l+rr*rr;
    }
    printf("reverb: 3–4 sec after input stop relative to first sec %.1f dB\n",10*log10(late/early));
    CHECK(late>1.e-7&&late/early>1.e-6);
    puts("PASS distinct synthesis harmonics, five presets, extended tail.");
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-only
#define BFX_MAX_RATE 192000
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-freeze.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static double body_energy(unsigned model,float hz){
    DreamEnvelope e={0};uint8_t p[SX_COUNT]={0};p[SX_BODY]=model;sx_control(&e,p,48000,.5f,.5f);
    double sum=0;
    for(unsigned n=0;n<24000;n++){float x=.1f*sinf(n*(6.2831853f*hz/48000));float y=sx_body_step(&e,x);if(n>=12000)sum+=y*y;}
    return sum;
}
static BowFreeze fr;
static BowChorus ch[2];
int main(void){
    // Isolate resonators from preset level/envelope differences.
    const float freqs[]={310,1850,1350,180};
    for(unsigned m=1;m<=4;m++){
        double e=body_energy(m,freqs[m-1]),flat=body_energy(0,freqs[m-1]);
        printf("body %u center %.0f Hz gain %.2f dB\n",m,freqs[m-1],10*log10(e/flat));
        CHECK(e>flat*1.6);
    }
    for(unsigned a=1;a<=4;a++)for(unsigned b=a+1;b<=4;b++){
        double diff=0;for(unsigned i=0;i<4;i++)diff+=fabs(log(body_energy(a,freqs[i])/body_energy(b,freqs[i])));
        CHECK(diff>.10);
    }
    // Focus controls the octave-to-fundamental balance of a very low note.
    for(unsigned mode=0;mode<2;mode++){
        double ratio[2];
        for(unsigned focus=0;focus<2;focus++){
            BowState b={0};HarmonicState h={0};uint8_t p[SX_COUNT];bp_synth_values(bp_presets[0],p);
            p[SX_FOCUS]=focus?100:0;p[GS_ATTACK]=5;double s1=0,c1=0,s2=0,c2=0;
            for(unsigned n=0;n<144000;n++){double w=n*(6.28318530718*23.125/48000.);float x=.08f*sinf((float)w);
                float y=mode?hs_sample(&h,x,p,48000):bow_sample(&b,x,p,48000);
                if(n>=96000){s1+=y*sin(w);c1+=y*cos(w);s2+=y*sin(2*w);c2+=y*cos(2*w);}
            }
            ratio[focus]=10*log10((s2*s2+c2*c2)/(s1*s1+c1*c1));
        }
        printf("mode %u low H2/H1: %.1f -> %.1f dB\n",mode,ratio[0],ratio[1]);CHECK(ratio[1]<ratio[0]-3);
    }
    // Hold captures actual processed history, sustains on silence, then fades.
    const float rates[]={44100,48000,96000,192000};
    for(unsigned k=0;k<4;k++){
        memset(&fr,0,sizeof fr);float rate=rates[k];uint8_t p[]={0,100};double held=0;float maxJump=0,last=0;
        for(unsigned n=0;n<(unsigned)(rate*5);n++){
            float x=n<rate?.10f*sinf(n*(6.2831853f*110.f/rate)):0.f,l=x,r=x;
            p[0]=n>=rate && n<rate*4;
            bow_freeze(&fr,&l,&r,p,rate);
            CHECK(isfinite(l)&&isfinite(r));
            if(n<rate)CHECK(l==x&&r==x);
            if(n>=rate*2&&n<rate*4){held+=l*l;maxJump=fmaxf(maxJump,fabsf(l-last));}
            if(n>=rate*4.5f)CHECK(fabsf(l)<.0001f);
            last=l;
        }
        CHECK(held/rate>.004&&maxJump<.025f);
        printf("freeze %.0f Hz sustained energy %.5f, max sample step %.5f\n",rate,held/rate,maxJump);
    }
    memset(&fr,0,sizeof fr);uint8_t hold[]={1,100};
    for(unsigned i=0;i<48000;i++){float l=0,r=0;bow_freeze(&fr,&l,&r,hold,48000);CHECK(l==0&&r==0&&!fr.held);}
    // Vintage mode must make a different stereo signal from legacy mode.
    double diff=0;
    for(unsigned n=0;n<48000;n++){
        float l=.1f*sinf(n*.04f),r=l,x=l,y=r;
        uint8_t p[]={1,80,40,65,0},q[]={1,80,40,65,1};
        bow_chorus(&ch[0],&l,&r,p,48000);bow_chorus(&ch[1],&x,&y,q,48000);
        if(n>10000)diff+=fabs(l-x)+fabs(r-y);
    }
    CHECK(diff>10);
    puts("PASS distinct body models, Bass VI focus, freeze bypass/silence/hold/release, vintage chorus");
}

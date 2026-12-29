// SPDX-License-Identifier: GPL-3.0-only
#include "../../modules/pedal-effects/bowed-core.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-fx.h"
#include "../../modules/pedal-effects/bowed-freeze.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include "llfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
void harmonic_process(void*,const uint8_t*,int32_t*,unsigned);
void pad_process(void*,const uint8_t*,int32_t*,unsigned);
void chorus_process(void*,const uint8_t*,int32_t*,unsigned);
void delay_process(void*,const uint8_t*,int32_t*,unsigned);
void reverb_process(void*,const uint8_t*,int32_t*,unsigned);
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct {BowState l,r;BowChorus ch;BowDelay dl;BowReverb rv;} Chain;
static void process(Chain*s,float*l,float*r,const uint8_t*p,float rate){
    uint8_t synth[SX_COUNT],chp[BC_COUNT];bp_synth_values(p,synth);bp_chorus_values(p,chp);
    *l=bow_sample(&s->l,*l,synth,rate);*r=bow_sample(&s->r,*r,synth,rate);
    bow_chorus(&s->ch,l,r,chp,rate);bow_delay(&s->dl,l,r,p+BP_DL_ON,rate);bow_reverb(&s->rv,l,r,p+BP_RV_ON,rate);
}
int main(void){
    static Chain a,b,off;
    static BowChorus c;static BowDelay d;static BowReverb r;
    uint8_t active[BP_COUNT],nofx[BP_COUNT],ps[SX_COUNT],hs[SX_COUNT];memcpy(active,bp_presets[5],BP_COUNT);active[BP_DL_ON]=1;memcpy(nofx,active,BP_COUNT);nofx[BP_CH_ON]=nofx[BP_RV_ON]=nofx[BP_DL_ON]=0;bp_synth_values(active,ps);bp_synth_values(bp_presets[7],hs);
    uint8_t packed[16],hpacked[16],chp[BC_COUNT],offch[BC_COUNT];sx_encode_native(ps,packed);sx_encode_native(hs,hpacked);bp_chorus_values(active,chp);bp_chorus_values(nofx,offch);
    for(int i=0;i<96000;i++){float l=.1f*sinf(i*.03f),rr=l;float x=l,y=rr;
        bow_chorus(&c,&x,&y,offch,48000);bow_delay(&d,&x,&y,nofx+BP_DL_ON,48000);bow_reverb(&r,&x,&y,nofx+BP_RV_ON,48000);
        CHECK(x==l&&y==rr);
    }
    double wetdiff=0,stereodiff=0,peak=0;float err=0;
    for(unsigned n=0;n<96000;n+=16){
        int32_t pcm[32],eight[32];float expected[32];
        for(unsigned j=0;j<16;j++){unsigned k=n+j;float x=k<72000?.04f*sinf(k*.00605f)+.09f*sinf(k*.0241f)+.02f*sinf(k*.041f):0;
            int32_t quant=(int32_t)(x*LLFX_FS);pcm[2*j]=pcm[2*j+1]=quant;float l=quant*(1.f/LLFX_FS),rr=l,u=l,v=l;
            process(&a,&l,&rr,active,48000);process(&off,&u,&v,nofx,48000);
            expected[2*j]=l;expected[2*j+1]=rr;
            CHECK(isfinite(l)&&isfinite(rr)&&fabsf(l)<=1&&fabsf(rr)<=1);
            peak=fmax(peak,fmax(fabs(l),fabs(rr)));wetdiff+=fabs(l-u);stereodiff+=fabs(l-rr);
        }
        memcpy(eight,pcm,sizeof pcm);
        pad_process(&b.l,packed,pcm,16);chorus_process(&b.ch,chp,pcm,16);delay_process(&b.dl,active+BP_DL_ON,pcm,16);reverb_process(&b.rv,active+BP_RV_ON,pcm,16);
        static Chain eight_state;
        for(unsigned j=0;j<16;j+=8){pad_process(&eight_state.l,packed,eight+2*j,8);chorus_process(&eight_state.ch,chp,eight+2*j,8);delay_process(&eight_state.dl,active+BP_DL_ON,eight+2*j,8);reverb_process(&eight_state.rv,active+BP_RV_ON,eight+2*j,8);}
        CHECK(!memcmp(pcm,eight,sizeof pcm));
        for(unsigned j=0;j<32;j++)err=fmaxf(err,fabsf(expected[j]-pcm[j]*(1.f/LLFX_FS)));
    }
    CHECK(peak>.005&&wetdiff>10&&stereodiff>10&&err<.005f);
    HarmonicState harmonics[2]={0},h8[2]={0},reference[2]={0};float herr=0;
    for(unsigned n=0;n<48000;n+=16){
        int32_t x[32],y[32];float expected[32];
        for(unsigned j=0;j<16;j++)for(unsigned c=0;c<2;c++){
            x[2*j+c]=(int32_t)(.07f*sinf((float)(n+j)*.0144f)*LLFX_FS);
            expected[2*j+c]=hs_sample(&reference[c],x[2*j+c]*(1.f/LLFX_FS),hs,48000);
        }
        memcpy(y,x,sizeof x);
        harmonic_process(harmonics,hpacked,x,16);
        harmonic_process(h8,hpacked,y,8);harmonic_process(h8,hpacked,y+16,8);
        CHECK(!memcmp(x,y,sizeof x));
        for(unsigned j=0;j<32;j++)herr=fmaxf(herr,fabsf(expected[j]-x[j]*(1.f/LLFX_FS)));
    }
    CHECK(herr<.000001f);
    printf("PASS harmonic native 8/16 frame exact PCM, float parity %.7f FS\n",herr);
    CHECK(sizeof(Chain)==36752);
    printf("PASS: native 8/16 frame exact PCM, VST float parity max %.6f FS, bypass unity, stereo FX, state %zu B, peak %.3f\n",err,sizeof(Chain),peak);
    return 0;
}

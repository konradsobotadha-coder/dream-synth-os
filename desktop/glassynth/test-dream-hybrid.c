// SPDX-License-Identifier: GPL-3.0-only
#include "../../modules/pedal-effects/dream-hybrid.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define CHECK(v) do {if(!(v)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#v);return 1;}}while(0)
int main(void){
    const float rates[]={44100.f,48000.f,96000.f,192000.f};
    double signature[DH_MODELS]={0};
    for(unsigned m=0;m<DH_MODELS;m++)for(unsigned j=0;j<4;j++){
        DreamHybrid a={0},b={0};uint8_t raw[SX_COUNT],wet[SX_COUNT];
        bp_synth_values(bp_presets[0],raw);raw[GS_ATTACK]=10;raw[GS_RELEASE]=35;raw[GS_MIX]=100;raw[GS_LEVEL]=70;dh_params(raw,wet);
        const float sr=rates[j];double energy=0,tail=0;unsigned nmax=(unsigned)(2*sr);
        for(unsigned n=0;n<nmax;n++){
            float x=n<512?0.f:n<sr?.08f*sinf(n*(6.2831853f*82.41f/sr))+.045f*sinf(n*(6.2831853f*123.47f/sr))+.027f*sinf(n*(6.2831853f*196.f/sr)):0.f;
            if(n>=512&&n%257==0){raw[GS_TONE]=n%101;raw[GS_DRIVE]=(n*3)%101;raw[SX_SHAPE]=n%64;dh_params(raw,wet);}
            float y=dh_sample(&a,x,raw,wet,sr,m),z=dh_sample(&b,x,raw,wet,sr,m);
            CHECK(isfinite(y)&&fabsf(y)<=1.f&&y==z);
            if(n<512)CHECK(y==0.f);
            if(n<sr)energy+=y*y;else tail+=y*y;
            if(j==1)signature[m]+=y*sinf(n*.021f);
        }
        CHECK(energy>.001&&tail<energy);
        printf("PASS mode %u rate %.0f energy %.4f tail %.4f\n",m,sr,energy,tail);
        DreamHybrid dry={0};raw[GS_MIX]=0;raw[GS_LEVEL]=50;dh_params(raw,wet);
        for(unsigned n=0;n<1000;n++){float x=.1f*sinf(n*.01f);CHECK(fabsf(dh_sample(&dry,x,raw,wet,sr,m)-x)<1.e-6f);}
    }
    for(unsigned a=0;a<DH_MODELS;a++)for(unsigned b=a+1;b<DH_MODELS;b++)CHECK(fabs(signature[a]-signature[b])>1.e-5);
    puts("PASS four distinct models, silence, automation, bounds, dry unity, deterministic stereo state.");
}

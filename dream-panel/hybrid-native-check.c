// SPDX-License-Identifier: GPL-3.0-only
#include "../modules/pedal-effects/dream-hybrid.h"
#include "../modules/pedal-effects/bowed-params.h"
#include "llfx.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(v) do{if(!(v)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
typedef void (*process)(void*,const uint8_t*,int32_t*,unsigned);
void reed(void*,const uint8_t*,int32_t*,unsigned);
void glass(void*,const uint8_t*,int32_t*,unsigned);
void deep(void*,const uint8_t*,int32_t*,unsigned);
void poly(void*,const uint8_t*,int32_t*,unsigned);
int main(void){
    process fn[]={reed,glass,deep,poly};
    for(unsigned m=0;m<4;m++){
        DreamHybrid a[2]={0},b[2]={0},ref[2]={0};uint8_t raw[SX_COUNT],wet[SX_COUNT],pack[16];
        bp_synth_values(bp_hybrid_presets[m],raw);float error=0;
        for(unsigned n=0;n<96000;n+=16){
            if(n%256==0){raw[GS_DRIVE]=n%512?100:0;raw[SX_SHAPE]=n%512?63:0;raw[SX_FOCUS]=n%512?100:0;}
            sx_encode_native(raw,pack);dh_params(raw,wet);
            int32_t p[32],q[32];float expected[32];
            for(unsigned i=0;i<32;i++){
                unsigned k=n+i/2;float x=k<48000?.12f*sinf(k*.0144f)+.05f*sinf(k*.0241f):0.f;
                p[i]=(int32_t)(x*LLFX_FS);expected[i]=dh_sample(&ref[i&1],p[i]*(1.f/LLFX_FS),raw,wet,48000,m);
            }
            memcpy(q,p,sizeof p);fn[m](a,pack,p,16);fn[m](b,pack,q,8);fn[m](b,pack,q+16,8);
            CHECK(!memcmp(p,q,sizeof p));
            for(unsigned i=0;i<32;i++)error=fmaxf(error,fabsf(expected[i]-p[i]*(1.f/LLFX_FS)));
        }
        CHECK(error<.00001f);printf("PASS new engine %u native 8 / 16 exact, desktop max error %.8f FS\n",m,error);
    }
}

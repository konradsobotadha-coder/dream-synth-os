// SPDX-License-Identifier: GPL-3.0-only
#include "llfx.h"
#include "bowed-fx.h"
_Static_assert(sizeof(BowReverb)==15436,"state_bytes");
void llfx_process(void *memory,const uint8_t*p,int32_t*pcm,unsigned frames){
    for(unsigned i=0;i<frames;i++){
        float l=pcm[2*i]*(1.f/LLFX_FS),r=pcm[2*i+1]*(1.f/LLFX_FS);
        bow_reverb(memory,&l,&r,p,48000.f);
        pcm[2*i]=llfx_audio_sample(l*LLFX_FS);pcm[2*i+1]=llfx_audio_sample(r*LLFX_FS);
    }
}

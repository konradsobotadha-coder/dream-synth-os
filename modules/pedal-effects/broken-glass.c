// SPDX-License-Identifier: GPL-3.0-only
#include "llfx.h"
#include "dream-hybrid.h"
typedef struct { DreamHybrid l,r; } State;
_Static_assert(sizeof(State)==1168,"state_bytes");
void llfx_process(void*memory,const uint8_t*p,int32_t*pcm,unsigned frames) {
    State*s=memory;uint8_t raw[SX_COUNT],wet[SX_COUNT];sx_decode_native(p,raw);dh_params(raw,wet);
    for(unsigned i=0;i<frames;i++){
        pcm[2*i]=llfx_audio_sample(dh_sample(&s->l,pcm[2*i]*(1.f/LLFX_FS),raw,wet,48000.f,DH_GLASS)*LLFX_FS);
        pcm[2*i+1]=llfx_audio_sample(dh_sample(&s->r,pcm[2*i+1]*(1.f/LLFX_FS),raw,wet,48000.f,DH_GLASS)*LLFX_FS);
    }
}

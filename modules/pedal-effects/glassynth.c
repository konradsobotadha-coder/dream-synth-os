// SPDX-License-Identifier: GPL-3.0-only
#include "llfx.h"
#include "glassynth-core.h"
typedef struct { GlassState left,right; } GlassStereo;
_Static_assert(sizeof(GlassStereo)==264,"state_bytes");
void llfx_process(void *memory,const uint8_t *p,int32_t *pcm,unsigned frames) {
    GlassStereo *s=memory;
    for(unsigned i=0;i<frames;i++) {
        float l=gs_sample(&s->left,pcm[2*i]*(1.f/LLFX_FS),p,48000.f);
        float r=gs_sample(&s->right,pcm[2*i+1]*(1.f/LLFX_FS),p,48000.f);
        pcm[2*i]=llfx_audio_sample(l*LLFX_FS);
        pcm[2*i+1]=llfx_audio_sample(r*LLFX_FS);
    }
}

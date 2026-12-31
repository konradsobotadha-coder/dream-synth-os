// SPDX-License-Identifier: GPL-3.0-only
#include "../../modules/pedal-effects/bowed-core.h"
#include "presets.generated.h"
#include "../../modules/pedal-effects/bowed-harmonic-core.h"
#include "../../modules/pedal-effects/bowed-params.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
    if(argc!=4)return 2;
    int preset=atoi(argv[1]);if(preset<0||preset>=BP_PROGRAMS)return 2;
    FILE *in=fopen(argv[2],"rb"),*out=fopen(argv[3],"wb");
    if(!in||!out)return 3;
    BowState s={0};GlassState old={0};HarmonicState hs={0};uint8_t synth[SX_COUNT];bp_synth_values(bp_presets[preset],synth);
    float x;
    while(fread(&x,sizeof x,1,in)==1){
        float ys[2]={gs_sample(&old,x,ds_presets[preset%3],48000.f),(bp_presets[preset][BP_MODE]?hs_sample(&hs,x,synth,48000.f):bow_sample(&s,x,synth,48000.f))};
        if(fwrite(ys,sizeof(float),2,out)!=2)return 4;
    }
    fclose(in);fclose(out);return 0;
}

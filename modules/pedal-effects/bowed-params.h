// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "bowed-envelope.h"
enum { BP_CH_ON=GS_COUNT, BP_CH_MIX, BP_CH_RATE, BP_CH_DEPTH, BP_RV_ON, BP_RV_MIX, BP_RV_DECAY, BP_RV_DAMP, BP_MODE,
       BP_DL_ON,BP_DL_MIX,BP_DL_TIME,BP_DL_FEEDBACK,BP_SENS,BP_VELVET,BP_BALANCE,BP_LEGATO,BP_SUSTAIN,BP_COUNT };
enum { BP_BOWED=0,BP_HARMONIC=1,BP_PROGRAMS=5 };
static const unsigned char bp_presets[BP_PROGRAMS][BP_COUNT]={
    {100,84,78,42,44,73,82,72,63, 1,62,27,73, 1,43,95,48, BP_BOWED, 0,28,52,43, 50,70,50,1,50},
    {100,48,30,28,24,21,52,84,34, 1,44,38,53, 1,25,83,60, BP_BOWED, 0,24,37,35, 54,30,50,1,50},
    {100,95,96,81,73,39,65,58,73, 1,58,56,65, 1,36,92,42, BP_HARMONIC, 0,23,60,45, 50,35,50,1,50},
    {100,80,30,50,45,18,47,65,41, 1,49,35,60, 1,27,88,49, BP_HARMONIC, 0,20,45,40, 50,20,50,1,50},
    {100,73,65,38,32,93,95,81,54, 0,55,26,70, 0,43,95,48, BP_BOWED, 0,30,54,46, 70,95,55,1,65}
};
GS_INLINE void bp_synth_values(const uint8_t*src,uint8_t*dst){
    for(unsigned i=0;i<GS_COUNT;i++)dst[i]=src[i];
    for(unsigned i=0;i<SX_COUNT-GS_COUNT;i++)dst[GS_COUNT+i]=src[BP_SENS+i];
}

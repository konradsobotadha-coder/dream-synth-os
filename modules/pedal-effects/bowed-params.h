// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "bowed-envelope.h"
enum { BP_CH_ON=GS_COUNT, BP_CH_MIX, BP_CH_RATE, BP_CH_DEPTH, BP_RV_ON, BP_RV_MIX, BP_RV_DECAY, BP_RV_DAMP, BP_MODE,
       BP_DL_ON,BP_DL_MIX,BP_DL_TIME,BP_DL_FEEDBACK,BP_SENS,BP_VELVET,BP_BALANCE,BP_LEGATO,BP_SUSTAIN,BP_FOCUS,BP_BODY,BP_SHAPE,BP_VINTAGE,BP_FREEZE_ON,BP_FREEZE_MIX,BP_COUNT };
enum { BP_BOWED=0,BP_HARMONIC=1,BP_PROGRAMS=9, BP_TOTAL_PROGRAMS=13, BP_MODEL_COUNT=6 };
static const unsigned char bp_presets[BP_PROGRAMS][BP_COUNT]={
    {100,84,78,42,44,73,82,72,63, 1,62,27,73, 1,43,95,48, BP_BOWED, 0,28,52,43, 50,70,50,1,50, 0,0,0,0,0,100},
    {100,48,30,28,24,21,52,84,34, 1,44,38,53, 1,25,83,60, BP_BOWED, 0,24,37,35, 54,30,50,1,50, 0,0,0,0,0,100},
    {100,95,96,81,73,39,65,58,73, 1,58,56,65, 1,36,92,42, BP_HARMONIC, 0,23,60,45, 50,35,50,1,50, 0,0,0,0,0,100},
    {100,80,30,50,45,18,47,65,41, 1,49,35,60, 1,27,88,49, BP_HARMONIC, 0,20,45,40, 50,20,50,1,50, 0,0,0,0,0,100},
    {100,73,65,38,32,93,95,81,54, 0,55,26,70, 0,43,95,48, BP_BOWED, 0,30,54,46, 70,95,55,1,65, 0,0,0,0,0,100},
    {100,78,62,47,38,86,88,78,50, 1,62,27,73, 1,35,90,52, BP_BOWED, 0,28,52,43, 62,86,49,1,65, 68,1,35,1,0,100},
    {100,68,76,72,48,68,84,66,55, 1,65,30,66, 1,35,92,42, BP_BOWED, 0,25,48,35, 57,70,62,1,58, 60,2,18,1,0,100},
    {100,83,42,58,42,45,65,58,61, 1,39,39,55, 1,23,75,63, BP_HARMONIC, 0,20,45,40, 55,46,36,1,58, 65,3,44,1,0,100},
    {100,58,46,31,26,94,96,81,35, 1,56,22,72, 1,45,96,63, BP_BOWED, 0,30,54,46, 70,95,45,1,70, 76,4,50,1,0,100}
};
static const unsigned char bp_hybrid_presets[4][BP_COUNT]={
    {100,72,48,48,40,25,66,72,53,1,45,33,54,1,29,79,56,2,0,27,46,36,62,55,40,1,65,56,3,37,1,0,100},
    {100,82,73,71,55,18,57,65,56,1,54,41,69,1,25,85,42,3,0,27,46,36,55,25,58,1,55,26,2,43,1,0,100},
    {100,65,22,32,28,34,72,76,45,1,32,22,44,1,18,70,65,4,0,27,46,36,65,50,32,1,70,88,4,36,1,0,100},
    {100,72,56,45,48,62,85,72,51,1,65,26,70,1,38,95,54,5,0,27,46,36,60,78,50,1,67,48,1,42,1,0,100}
};
GS_INLINE const unsigned char* bp_program_values(unsigned i){return i<BP_PROGRAMS?bp_presets[i]:bp_hybrid_presets[i-BP_PROGRAMS];}
GS_INLINE void bp_synth_values(const uint8_t*src,uint8_t*dst){
    for(unsigned i=0;i<GS_COUNT;i++)dst[i]=src[i];
    for(unsigned i=0;i<SX_COUNT-GS_COUNT;i++)dst[GS_COUNT+i]=src[BP_SENS+i];
}

// The appended chorus and Freeze controls are not contiguous with the legacy
// fields. Explicit projection protects the old DAW automation indices.
GS_INLINE void bp_chorus_values(const uint8_t*src,uint8_t*dst){
    for(unsigned i=0;i<4;i++)dst[i]=src[BP_CH_ON+i];
    dst[4]=src[BP_VINTAGE];
}

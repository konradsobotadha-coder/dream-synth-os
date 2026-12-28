// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "glassynth-core.h"
enum { BP_CH_ON=GS_COUNT, BP_CH_MIX, BP_CH_RATE, BP_CH_DEPTH, BP_RV_ON, BP_RV_MIX, BP_RV_DECAY, BP_RV_DAMP, BP_COUNT };
static const unsigned char bp_presets[3][BP_COUNT]={
    {96,72,48,57,45,63,72,76,45, 1,58,25,62, 1,33,73,53},
    {88,60,28,49,32,31,53,72,30, 1,42,30,44, 1,21,53,58},
    {96,78,59,64,56,48,64,74,50, 1,48,31,49, 1,28,64,48}
};

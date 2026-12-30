// SPDX-License-Identifier: GPL-3.0-only
// Original 5x8 square-pixel Dream Synth wordmark; shared by desktop and pedal.
#pragma once
#include <stdint.h>
enum { DREAM_GLYPH_W=5, DREAM_GLYPH_H=8, DREAM_GLYPH_STEP=6,
       DREAM_LOGO_WORD_W=29, DREAM_LOGO_FULL_W=65, DREAM_LOGO_LETTERS=11 };
static const uint8_t dream_logo_rows[DREAM_LOGO_LETTERS][DREAM_GLYPH_H]={
    {30,17,17,17,17,17,30,0}, // D
    {0,0,22,25,16,16,16,0}, // r
    {0,0,14,17,31,16,15,0}, // e
    {0,0,14,1,15,17,15,0}, // a
    {0,0,26,21,21,21,21,0}, // m
    {0,0,0,0,0,0,0,0}, // space
    {15,16,16,14,1,1,30,0}, // S
    {0,0,17,17,17,15,1,14}, // y
    {0,0,30,17,17,17,17,0}, // n
    {4,4,31,4,4,4,3,0}, // t
    {16,16,30,17,17,17,17,0} // h
};
static inline unsigned dream_logo_pixel(unsigned letter,unsigned x,unsigned y)
{
    return letter<DREAM_LOGO_LETTERS && x<DREAM_GLYPH_W && y<DREAM_GLYPH_H
        && (dream_logo_rows[letter][y] & (16u>>x))!=0;
}
static inline unsigned dream_logo_word_pixel(unsigned word,unsigned x,unsigned y)
{
    if(word>1 || x>=DREAM_LOGO_WORD_W)return 0;
    return dream_logo_pixel((word?6u:0u)+x/DREAM_GLYPH_STEP,x%DREAM_GLYPH_STEP,y);
}

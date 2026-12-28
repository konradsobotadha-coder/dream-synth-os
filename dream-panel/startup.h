// SPDX-License-Identifier: GPL-3.0-only
// Dream Synth OS boot panel. Runs only within COMPUTE's existing splash window.
// No delays, heap allocations, audio operations or frame buffer.
#pragma once
#include "dream_vintage_meter.h"
enum { DREAM_BOOT_STEPS=8, DREAM_BOOT_MS=160 };
static const unsigned char dream_boot_height[DREAM_BOOT_STEPS]={8,14,24,32,28,18,10,8};
static inline void dream_boot_bar(unsigned i,uint16_t color)
{
    unsigned h=dream_boot_height[i];
    lcd_rect(42+22*i,126-h/2,12,h,color);
    lcd_rect(39+22*i,175,18,3,color);
}
static inline void dream_boot_begin(void)
{
    ft_box(0,40,240,"DREAM",&FT_NM,DREAM_LCD,BLK,1);
    ft_box(0,75,240,"SYNTH OS",&FT_MD,DREAM_LCD,BLK,1);
    lcd_rect(32,106,176,1,DREAM_INK);
    for(unsigned i=0;i<DREAM_BOOT_STEPS;++i)dream_boot_bar(i,DREAM_INK);
    ft_box(0,151,240,"STARTUP",&FT_SM,DREAM_LCD,BLK,1);
}
// Previous=8 means the first frame; catch up if foreground skips any tick.
static inline unsigned dream_boot_step(unsigned elapsed,unsigned previous)
{
    unsigned phase=elapsed/DREAM_BOOT_MS;
    if(phase>=DREAM_BOOT_STEPS)phase=DREAM_BOOT_STEPS-1;
    if(phase==previous)return phase;
    // The usual tick touches at most two bars; an entire skipped animation
    // touches <= 2,304 pixels (the existing splash's two-glyph redraw budget).
    if(previous<DREAM_BOOT_STEPS && previous<phase){
        dream_boot_bar(previous,DREAM_LCD);
        for(unsigned i=previous+1;i<phase;++i)dream_boot_bar(i,DREAM_LCD);
    }else{
        for(unsigned i=0;i<phase;++i)dream_boot_bar(i,DREAM_LCD);
        if(previous<DREAM_BOOT_STEPS)
            for(unsigned i=phase+1;i<=previous;++i)dream_boot_bar(i,DREAM_INK);
    }
    dream_boot_bar(phase,phase==DREAM_BOOT_STEPS-1?DREAM_LCD:DREAM_AMBER);
    leds_write((uint8_t)~(phase<7?1u<<phase:127u));
    return phase;
}

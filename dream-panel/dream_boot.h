// SPDX-License-Identifier: GPL-3.0-only
// Only the boot UI, no change to the audio engine or OTA/recovery screens.
#pragma once
#include "dream_logo.h"
#include "vintage_meter.h"
static void dream_boot_logo(void)
{
    enum { scale=5, width=DREAM_LOGO_WORD_W*scale, height=DREAM_GLYPH_H*scale };
    for(unsigned w=0;w<2;++w) {
        lcd_win((240-width)/2,56+w*47,width,height);
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x)
            lcd_px((x%scale<scale-1 && y%scale<scale-1 && dream_logo_word_pixel(w,x/scale,y/scale)) ? DREAM_LCD : BLK);
        lcd_end();
    }
    // Draw progress rail once, subsequently only update the tiny segments.
    lcd_rect(36,163,168,2,DREAM_LCD);
    lcd_rect(36,177,168,2,DREAM_LCD);
    lcd_rect(36,163,2,16,DREAM_LCD);
    lcd_rect(202,163,2,16,DREAM_LCD);
}
static unsigned dream_startup_step(unsigned elapsed,unsigned previous)
{
    unsigned phase=elapsed/160;
    if(phase>7)phase=7;
    if(phase==previous)return phase;
    // At most eight 18x8 rectangles during the original, bounded splash timer.
    for(unsigned i=0;i<8;i++)lcd_rect(40+20*i,167,18,8,i<=phase?DREAM_LCD:DREAM_INK);
    leds_write((uint8_t)~(phase<7 ? 1u<<phase : 127u));
    return phase;
}

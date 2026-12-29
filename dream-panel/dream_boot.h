// SPDX-License-Identifier: GPL-3.0-only
// Only the boot UI, no change to the audio engine or OTA/recovery screens.
#pragma once
#include "dream_logo.h"
#include "sas_logo.h"
#include "vintage_meter.h"
static void dream_boot_logo(void)
{
    enum { scale=4, width=DREAM_LOGO_WORD_W*scale, height=DREAM_GLYPH_H*scale };
    for(unsigned w=0;w<2;++w) {
        lcd_win((240-width)/2,23+w*36,width,height);
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x)
            lcd_px((x%scale<scale-1 && y%scale<scale-1 && dream_logo_word_pixel(w,x/scale,y/scale)) ? DREAM_LCD : BLK);
        lcd_end();
    }
    // The supplied SAS mark is rendered once from a packed 966-byte bitmap.
    lcd_win((240-SAS_LOGO_W)/2,106,SAS_LOGO_W,SAS_LOGO_H);
    for(unsigned y=0;y<SAS_LOGO_H;++y)for(unsigned x=0;x<SAS_LOGO_W;++x)
        lcd_px(sas_logo_pixel(x,y) ? 0xff7a : BLK);
    lcd_end();
    // Draw progress rail once, subsequently only update the tiny segments.
    lcd_rect(36,197,168,2,DREAM_LCD);
    lcd_rect(36,211,168,2,DREAM_LCD);
    lcd_rect(36,197,2,16,DREAM_LCD);
    lcd_rect(202,197,2,16,DREAM_LCD);
}
static unsigned dream_startup_step(unsigned elapsed,unsigned previous)
{
    unsigned phase=elapsed/160;
    if(phase>7)phase=7;
    if(phase==previous)return phase;
    // At most eight 18x8 rectangles during the original, bounded splash timer.
    for(unsigned i=0;i<8;i++)lcd_rect(40+20*i,201,18,8,i<=phase?DREAM_LCD:DREAM_INK);
    leds_write((uint8_t)~(phase<7 ? 1u<<phase : 127u));
    return phase;
}

// SPDX-License-Identifier: GPL-3.0-only
// Only the boot UI, no change to the audio engine or OTA/recovery screens.
#pragma once
#include "dream_logo.h"
#include "sas_logo.h"
#include "dream_vintage_meter.h"
static void dream_boot_logo(void)
{
    // 12 actual letters, 2 compact word gaps. Enlarge vertically to 32px,
    // retaining enough clearance above the original SAS mark at y=49.
    enum { width=216, height=32, step=17 };
    static const uint8_t capital_o[8]={14,17,17,17,17,17,14,0};
    lcd_win((240-width)/2,8,width,height);
    for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x){
        unsigned at=x,letter=0,on=0;
        if(x<85){letter=at/step;}
        else if(x>=92&&x<177){at=x-92;letter=6+at/step;}
        else if(x>=184){at=x-184;letter=11+at/step;}
        else {lcd_px(BLK);continue;}
        unsigned col=at%step;
        if(col<15 && col%3<2 && y%4<3){
            if(letter==11)on=(capital_o[y/4]>>(4-col/3))&1u;
            else on=dream_logo_pixel(letter==12?6:letter,col/3,y/4);
        }
        lcd_px(on?DREAM_LCD:BLK);
    }
    lcd_end();
    // Larger supersampled logo, including the original lower wordmark.
    // 2-bit coverage against black; static image only, in small row strips.
    static const uint16_t sas_cream[4]={BLK,0x52a9,0xad34,0xff7a};
    for(unsigned row=0;row<SAS_LOGO_H;row+=16){
        unsigned h=SAS_LOGO_H-row<16?SAS_LOGO_H-row:16;
        lcd_win((240-SAS_LOGO_W)/2,49+row,SAS_LOGO_W,h);
        for(unsigned y=row;y<row+h;++y)for(unsigned x=0;x<SAS_LOGO_W;++x)
            lcd_px(sas_cream[sas_logo_pixel(x,y)]);
        lcd_end();
    }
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

// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define BLK 0
static unsigned windows, pixels, remaining, ink, rects, led, cream;
static const unsigned expected[3][4]={{62,23,116,32},{62,59,116,32},{64,106,112,69}};
static void lcd_win(unsigned x,unsigned y,unsigned w,unsigned h){assert(x+w<=240 && y+h<=240 && !remaining);assert(windows<3);assert(x==expected[windows][0]&&y==expected[windows][1]&&w==expected[windows][2]&&h==expected[windows][3]);remaining=w*h;windows++;}
static void lcd_px(uint16_t c){assert(remaining);remaining--;pixels++;ink+=c!=0;cream+=c==0xff7a;}
static void lcd_end(void){assert(!remaining);}
static void lcd_rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){assert(x+w<=240&&y+h<=240&&c);rects++;}
static void leds_write(uint8_t n){led=n;}
#include "dream_boot.h"
int main(void){
    dream_boot_logo();
    assert(windows==3&&pixels==2*116*32+SAS_LOGO_W*SAS_LOGO_H&&ink>2000&&rects==4);
    unsigned brand=0;
    for(unsigned y=0;y<SAS_LOGO_H;++y)for(unsigned x=0;x<SAS_LOGO_W;++x)brand+=sas_logo_pixel(x,y);
    assert(brand>800&&brand<SAS_LOGO_W*SAS_LOGO_H/2&&cream==brand);
    assert(!sas_logo_pixel(SAS_LOGO_W,0)&&!sas_logo_pixel(0,SAS_LOGO_H));
    unsigned phase=99;
    for(unsigned i=0;i<8;i++){phase=dream_startup_step(i*160,phase);assert(phase==i);}
    assert(rects==4+8*8&&led==(uint8_t)~127u);
    unsigned count=rects;
    assert(dream_startup_step(1249,phase)==7&&rects==count);
    puts("PASS boot pixel windows, animation bounds, phase and LED progression");
}

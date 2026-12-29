// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define BLK 0
static unsigned windows, pixels, remaining, ink, rects, led;
static void lcd_win(unsigned x,unsigned y,unsigned w,unsigned h){assert(x+w<=240 && y+h<=240 && !remaining);remaining=w*h;windows++;}
static void lcd_px(uint16_t c){assert(remaining);remaining--;pixels++;ink+=c!=0;}
static void lcd_end(void){assert(!remaining);}
static void lcd_rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){assert(x+w<=240&&y+h<=240&&c);rects++;}
static void leds_write(uint8_t n){led=n;}
#include "dream_boot.h"
int main(void){
    dream_boot_logo();
    assert(windows==2&&pixels==2*145*40&&ink>2000&&rects==4);
    unsigned phase=99;
    for(unsigned i=0;i<8;i++){phase=dream_startup_step(i*160,phase);assert(phase==i);}
    assert(rects==4+8*8&&led==(uint8_t)~127u);
    unsigned count=rects;
    assert(dream_startup_step(1249,phase)==7&&rects==count);
    puts("PASS boot pixel windows, animation bounds, phase and LED progression");
}

// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define BLK 0u
static uint16_t screen[240][240];
static unsigned pixels,edges;
static uint8_t led;
typedef struct {unsigned h;} font;
static const font FT_NM={32},FT_MD={23},FT_SM={15};
static void lcd_rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t ink){
    assert(w&&h&&x+w<=240&&y>=24&&y+h<=240);
    pixels+=w*h;
    for(unsigned j=y;j<y+h;++j)for(unsigned i=x;i<x+w;++i)screen[j][i]=ink;
}
static void ft_box(unsigned x,unsigned y,unsigned w,const char*s,const font*f,uint16_t fg,uint16_t bg,int align){
    (void)s;(void)fg;(void)align;lcd_rect(x,y,w,f->h,bg);
}
static void leds_write(uint8_t v){led=v;++edges;}
#include "startup.h"
static void check(unsigned phase){
    for(unsigned i=0;i<8;i++){
        uint16_t expected=i<phase||phase==7?DREAM_LCD:i==phase?DREAM_AMBER:DREAM_INK;
        assert(screen[126][42+22*i]==expected);
        assert(screen[175][39+22*i]==expected);
    }
    assert(led==(uint8_t)~(phase<7?1u<<phase:127u));
}
int main(void){
    dream_boot_begin();
    unsigned phase=8;
    for(unsigned ms=0;ms<1250;ms+=10){
        unsigned old=phase,p=pixels,e=edges;
        phase=dream_boot_step(ms,phase);assert(phase==ms/160);
        assert(pixels-p<=2304);
        if(old==phase)assert(pixels==p&&edges==e);
        check(phase);
    }
    assert(phase==7);
    for(unsigned k=0;k<8;++k){
        dream_boot_begin();unsigned p=pixels;
        phase=dream_boot_step(k*160,8);assert(pixels-p<=2304);check(phase);
        p=pixels;phase=dream_boot_step(1250,phase);assert(phase==7&&pixels-p<=2304);check(phase);
    }
    puts("PASS startup bounds, phase catch-up, LED map, <=2304 pixel update and no redraw on repeated frames");
}

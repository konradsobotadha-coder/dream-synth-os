// SPDX-License-Identifier: GPL-3.0-only
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#define BLK 0
static unsigned windows,pixels,remaining,ink,rects,led,cream,partial;
static void lcd_win(unsigned x,unsigned y,unsigned w,unsigned h){
    assert(x+w<=240&&y+h<=240&&!remaining);
    if(!windows)assert(x==12&&y==8&&w==216&&h==32);
    else assert(x==12&&y==43+16*(windows-1)&&w==216&&h==(windows==9?6:16));
    remaining=w*h;windows++;
}
static void lcd_px(uint16_t c){assert(remaining);remaining--;pixels++;ink+=c!=0;cream+=c==0xff7a;partial+=c==0x52a9||c==0xad34;}
static void lcd_end(void){assert(!remaining);}
static void lcd_rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){assert(x+w<=240&&y+h<=240&&c);rects++;}
static void leds_write(uint8_t n){led=n;}
#include <dream_boot.h>
int main(void){
    dream_boot_logo();
    assert(windows==10&&pixels==216*32+SAS_LOGO_W*SAS_LOGO_H&&ink>10000&&rects==4);
    unsigned full=0,aa=0,bottom=0;
    for(unsigned y=0;y<SAS_LOGO_H;++y)for(unsigned x=0;x<SAS_LOGO_W;++x){
        unsigned p=sas_logo_pixel(x,y);full+=p==3;aa+=p==1||p==2;if(y>95)bottom+=p!=0;
    }
    assert(full==cream&&aa==partial&&bottom>1000&&aa>1000);
    assert(!sas_logo_pixel(SAS_LOGO_W,0)&&!sas_logo_pixel(0,SAS_LOGO_H));
    unsigned phase=99;
    for(unsigned i=0;i<8;i++){phase=dream_startup_step(i*160,phase);assert(phase==i);}
    assert(rects==4+8*8&&led==(uint8_t)~127u);
    unsigned count=rects;assert(dream_startup_step(1249,phase)==7&&rects==count);
    puts("PASS: larger 2-bit SAS mark, bounded windows, boot timing and LED progression");
}

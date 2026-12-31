// SPDX-License-Identifier: GPL-3.0-only
// Host framebuffer test with real firmware font renderer and drawing primitives.
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
#define BLK 0
#define YEL 0xffe0
static uint16_t screen[240*240],base[240*240];
static unsigned wx,wy,ww,wh,pos;
static void fm1_wdt_feed(void){}
static void lcd_win(unsigned x,unsigned y,unsigned w,unsigned h){assert(w&&h&&x+w<=240&&y+h<=240);wx=x;wy=y;ww=w;wh=h;pos=0;}
static void lcd_px(uint16_t c){assert(pos<ww*wh);screen[(wy+pos/ww)*240+wx+pos%ww]=c;pos++;}
static void lcd_end(void){assert(pos==ww*wh);}
static void lcd_rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t c){assert(x+w<=240&&y+h<=240);for(unsigned j=y;j<y+h;++j)for(unsigned i=x;i<x+w;++i)screen[j*240+i]=c;}
#include "ettore/ui_text.h"
#include "dream_vintage_meter.h"
#include "dark_studio.h"
static void save(const char *file){
    FILE*f=fopen(file,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(unsigned i=0;i<240*240;++i){unsigned c=screen[i];fputc(((c>>11)&31)*255/31,f);fputc(((c>>5)&63)*255/63,f);fputc((c&31)*255/31,f);}fclose(f);
}
int main(int argc,char **argv){
    lcd_rect(0,0,240,24,0xbeef);
    for(unsigned i=0;i<9;++i)ds_live_frame(i);
    for(unsigned i=0;i<240*24;++i)assert(screen[i]==0xbeef);
    assert(ft_width(&FT_XL,"09")<=78&&ft_width(&FT_XL,"G#")<=88);
    ds_live_title("05","BOWED SWELL PAD","BOWED STRINGS",0);
    assert(ft_width(&FT_SM,"HARMONIC SYNTH")<=134);
    for(unsigned a=0;a<4;++a){
        for(unsigned i=0;i<4;++i)ds_scene(i,i==a);
        for(unsigned i=0;i<4;++i)assert(screen[102*240+16+i*54]==(i==a?DREAM_LCD:DS_PANEL));
    }
    for(unsigned i=0;i<4;++i)ds_scene(i,i==1);
    for(unsigned i=0;i<4;++i)ds_fx(i,i==0);
    ds_meter(0,17,9,1);ds_meter(1,17,12,1);
    ft_box(12,213,216,"FREEZE ON",&FT_SM,DREAM_INK,DREAM_LCD,1);
    // Example status strip only; on hardware status_bar owns it.
    lcd_rect(0,0,240,24,BLK);ft_box(4,4,74,"05/B",&FT_SM,DREAM_LCD,BLK,0);ft_box(78,4,55,"DMA16",&FT_SM,DS_DIM,BLK,1);ft_box(191,4,47,"B80%",&FT_SM,DS_DIM,BLK,2);
    if(argc>1)save(argv[1]);
    if(argc>3){
        for(unsigned a=0;a<4;++a){
            char file[512],slot[]="05/A";slot[3]='A'+a;
            for(unsigned i=0;i<4;++i)ds_scene(i,i==a);
            ft_box(4,4,74,slot,&FT_SM,DREAM_LCD,BLK,0);
            snprintf(file,sizeof file,"%s-%c.ppm",argv[3],'A'+a);save(file);
        }
    }

    lcd_rect(0,0,240,240,BLK);
    for(unsigned i=0;i<6;++i)ds_arc_rows(42+i*16,16);
    ds_tuner_note("E");
    ft_box(12,8,105,"TUNER",&FT_SM,DREAM_LCD,BLK,0);ft_box(117,8,111,"440 Hz",&FT_SM,DREAM_LCD,BLK,2);
    lcd_rect(12,30,216,1,DS_EDGE);
    ds_tuner_cents(" 0 cents","IN TUNE",1,0);
    memcpy(base,screen,sizeof screen);
    for(int i=0;i<=100;++i){
        ds_arc_marker(i,1,DREAM_LCD);ds_arc_marker(i,0,DREAM_LCD);
        assert(!memcmp(base,screen,sizeof screen));
    }
    ds_arc_marker(50,1,DREAM_LCD);if(argc>2)save(argv[2]);
    puts("PASS: all four scenes, LCD bounds, 2-digit / sharp labels, every arc marker restores exact background");
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-only
#include "dream_vintage_meter.h"
static void ota_centered(const char *text,unsigned y,uint16_t fg,uint16_t bg,unsigned scale){
    unsigned w=lcd_text_width(text)*scale;
    if(w>240){scale=1;w=lcd_text_width(text);}
    if(w<=240)lcd_text((240-w)/2,y,text,fg,bg,scale);
}
static void ota_show(uint32_t step,int32_t code){
    if(step!=1 && step<9)return;
    lcd_rect(0,0,240,240,DREAM_LCD);
    lcd_rect(0,0,240,27,DREAM_INK);
    ota_centered("DREAM SYNTH OS",6,DREAM_LCD,DREAM_INK,1);
    ota_centered("FIRMWARE UPDATE",43,DREAM_INK,DREAM_LCD,1);
    lcd_rect(10,77,220,68,DREAM_INK);
    if(step==1){
        ota_centered("STAGING UPDATE",99,DREAM_LCD,DREAM_INK,1);
        ota_centered("KEEP USB CONNECTED",163,DREAM_INK,DREAM_LCD,1);
        ota_centered("DO NOT POWER OFF",190,DREAM_INK,DREAM_LCD,1);
    }else{
        ota_centered(code==1?"DRY RUN COMPLETE":"UPDATE FAILED",92,DREAM_LCD,DREAM_INK,1);
        if(code!=1){char detail[24]="Error ";char *end=detail+6;
            if(code<0)*end++='-';
            number(end,code<0?0u-(unsigned)code:(unsigned)code);
            ota_centered(detail,117,DREAM_LCD,DREAM_INK,1);
        }
    }
    lcd_rect(0,216,240,24,DREAM_INK);
    ota_centered(step==1?"UPDATE IN PROGRESS":"DREAM SYNTH OS",221,DREAM_LCD,DREAM_INK,1);
}

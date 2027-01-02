// SPDX-License-Identifier: GPL-3.0-only
// Dream Synth OS Phosphor Focus. Bounded RGB565 regions; no audio-path work.
#pragma once
enum { DS_PANEL=0xc687, DS_EDGE=0x52e4, DS_DIM=0x5283, DS_TRACK=DREAM_TRACK };
static void ds_fx(unsigned i,int on){
    static const char *const labels[]={"SYN","MOD","DLY","REV"};
    if(i>=4)return;
    unsigned x=10+55*i;
    uint16_t bg=on?DREAM_INK:DREAM_LCD,fg=on?DREAM_LCD:DREAM_INK;
    lcd_rect(x,147,52,33,DREAM_INK);
    lcd_rect(x+1,148,50,31,bg);
    ft_box(x+1,148,50,labels[i],&FT_SM,fg,bg,1);
    ft_box(x+1,163,50,on?"ON":"OFF",&FT_SM,fg,bg,1);
}
static void ds_live_frame(unsigned part){
    lcd_rect(0,24+24*part,240,24,DREAM_LCD);
}
// Paint one opaque stripe per foreground pass (<= 7,040 pixels per stripe).
static void ds_live_title(const char *num,const char *name,const char *mode,int pending,unsigned part){
    if(part==0){
        char slot[5]={'P',num[0],num[1],0,0};
        lcd_rect(10,32,4,15,DREAM_INK);
        ft_box(20,30,154,pending?"SELECT PRESET":"PRESET",&FT_SM,DREAM_INK,DREAM_LCD,0);
        ft_box(174,30,56,slot,&FT_SM,DREAM_INK,DREAM_LCD,2);
        lcd_rect(10,51,220,1,DREAM_INK);
        return;
    }
    if(part==3){ft_box(10,129,220,mode,&FT_SM,DREAM_INK,DREAM_LCD,2);return;}
    char first[17],second[17];unsigned len=0,cut=0,space=0,width=0,best=~0u;
    while(len<16 && name[len])++len;
    while(cut<len && width+FT_NM.adv[ft_glyph(&FT_NM,name[cut])]<=204){
        if(name[cut]==' '){
            unsigned rest=ft_width(&FT_NM,name+cut+1),balance=width>rest?width-rest:rest-width;
            if(rest<=204&&balance<best){best=balance;space=cut;}
        }
        width+=FT_NM.adv[ft_glyph(&FT_NM,name[cut++])];
    }
    if(space)cut=space;
    for(unsigned i=0;i<cut;++i)first[i]=name[i];
    first[cut]=0;
    unsigned pos=cut,n=0;while(pos<len&&name[pos]==' ')++pos;
    while(pos<len)second[n++]=name[pos++];second[n]=0;
    const char *text=part==1?first:second;
    const op_font *face=ft_width(&FT_NM,text)<=204?&FT_NM:ft_width(&FT_MD,text)<=204?&FT_MD:&FT_SM;
    unsigned y=part==1?58:91;
    lcd_rect(10,y,8,33,DREAM_INK);lcd_rect(222,y,8,33,DREAM_INK);
    ft_box(18,y,204,text,face,DREAM_LCD,DREAM_INK,0);
    if(face->h<33)lcd_rect(18,y+face->h,204,33-face->h,DREAM_INK);
}
static void ds_meter(unsigned channel,unsigned old,unsigned level,int fresh){
    unsigned y=channel?201:185;
    if(fresh)ft_box(10,y-2,33,channel?"OUT":"IN",&FT_SM,DREAM_INK,DREAM_LCD,0);
    for(unsigned i=0;i<16;++i)if(fresh||(i<old)!=(i<level))
        lcd_rect(44+8*i,y,6,9,i<level?DREAM_INK:DS_TRACK);
}
static void ds_volume(unsigned volume){
    char s[5];unsigned n=0;if(volume>100)volume=100;
    if(volume==100)s[n++]='1';
    if(volume>=10)s[n++]='0'+(volume/10)%10;
    s[n++]='0'+volume%10;s[n++]='%';s[n]=0;
    ft_box(174,180,56,s,&FT_MD,DREAM_INK,DREAM_LCD,2);
    ft_box(172,201,58,"MASTER",&FT_SM,DREAM_INK,DREAM_LCD,2);
}
// The linear scale is static, and only its marker is restored on pitch changes.
static void ds_arc_rows(unsigned first,unsigned count){
    // Retain the old sliced call schedule, but paint only the card and scale.
    if(first==42){
        lcd_rect(10,56,220,92,DREAM_INK);
        lcd_rect(10,154,220,20,DREAM_LCD);
    }else if(first==58){
        for(unsigned i=0;i<=20;++i){
            unsigned h=i==10?20:i%5==0?13:7;
            lcd_rect(20+10*i,183-h/2,2,h,i==10?DREAM_INK:DS_EDGE);
        }
        ft_box(10,194,52,"-50",&FT_SM,DREAM_INK,DREAM_LCD,0);
        ft_box(94,194,52,"0",&FT_SM,DREAM_INK,DREAM_LCD,1);
        ft_box(178,194,52,"+50",&FT_SM,DREAM_INK,DREAM_LCD,2);
    }
    (void)count;
}
static void ds_arc_marker(int marker,int visible,uint16_t ink){
    if(marker<0||marker>100)return;
    unsigned x=20+2*(unsigned)marker;
    for(unsigned r=0;r<7;++r)lcd_rect(x-5+r/2,157+r,11-r,1,visible?ink:DREAM_LCD);
}
static void ds_tuner_note(const char *name){
    ft_box(18,58,204,name,&FT_XL,DREAM_LCD,DREAM_INK,1);
}
static void ds_tuner_cents(const char *text,const char *status,int good,int warn){
    (void)good;(void)warn;
    ft_box(18,108,204,text,&FT_MD,DREAM_LCD,DREAM_INK,1);
    ft_box(18,132,204,status,&FT_SM,DREAM_LCD,DREAM_INK,1);
}

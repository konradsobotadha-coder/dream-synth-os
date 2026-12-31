// SPDX-License-Identifier: GPL-3.0-only
// 240x240 Dark Studio LCD. The top 24 px remain the stock status bar.
#pragma once
enum { DS_PANEL=0x2184, DS_EDGE=0x4a49, DS_DIM=0x9cae, DS_TRACK=0x31c5,
       DS_SCENE_X=12, DS_SCENE_Y=96, DS_SCENE_W=54, DS_SCENE_H=34 };
static void ds_scene(unsigned i,int active){
    unsigned x=DS_SCENE_X+i*DS_SCENE_W;
    char label[]={'A'+i,0};
    uint16_t bg=active?DREAM_LCD:DS_PANEL,fg=active?DREAM_INK:DREAM_LCD;
    lcd_rect(x,DS_SCENE_Y,52,1,DS_EDGE);
    lcd_rect(x,DS_SCENE_Y+33,52,1,DS_EDGE);
    lcd_rect(x,DS_SCENE_Y+1,1,32,DS_EDGE);
    lcd_rect(x+51,DS_SCENE_Y+1,1,32,DS_EDGE);
    lcd_rect(x+1,DS_SCENE_Y+1,50,5,bg);
    ft_box(x+1,DS_SCENE_Y+6,50,label,&FT_MD,fg,bg,1);
    lcd_rect(x+1,DS_SCENE_Y+29,50,4,bg);
}
static void ds_fx(unsigned i,int on){
    static const char *const labels[]={"SYN","MOD","DLY","REV"};
    unsigned x=12+55*i;
    uint16_t fg=on?DREAM_LCD:DS_DIM,bg=on?DS_TRACK:DS_PANEL;
    lcd_rect(x,143,51,1,on?DREAM_LCD:DS_EDGE);
    lcd_rect(x,166,51,1,on?DREAM_LCD:DS_EDGE);
    lcd_rect(x,144,1,22,DS_EDGE);lcd_rect(x+50,144,1,22,DS_EDGE);
    lcd_rect(x+1,144,49,3,bg);
    ft_box(x+1,147,49,labels[i],&FT_SM,fg,bg,1);
    lcd_rect(x+1,162,49,4,bg);
}
static void ds_live_frame(unsigned part){
    // Nine 24-row foreground strips; never clear the status bar.
    lcd_rect(0,24+24*part,240,24,BLK);
    if(!part)lcd_rect(12,30,216,1,DS_EDGE);
}
static void ds_live_title(const char *num,const char *name,const char *mode,int pending){
    uint16_t ink=pending?DS_DIM:DREAM_LCD;
    ft_box(12,34,78,num,&FT_XL,ink,BLK,0);
    ft_box(94,33,134,mode,&FT_SM,DS_DIM,BLK,0);
    char first[17],second[17];
    unsigned cut=0,len=0,space=0,width=0;
    while(len<16&&name[len])++len;
    while(cut<len && width+FT_SM.adv[ft_glyph(&FT_SM,name[cut])]<=134){
        if(name[cut]==' ')space=cut;
        width+=FT_SM.adv[ft_glyph(&FT_SM,name[cut++])];
    }
    if(cut<len && space && ft_width(&FT_SM,name+space+1)<=134)cut=space;
    for(unsigned i=0;i<cut;++i)first[i]=name[i];
    first[cut]=0;
    unsigned pos=cut;
    while(pos<len&&name[pos]==' ')++pos;
    unsigned n=0;while(pos<len)second[n++]=name[pos++];second[n]=0;
    ft_box(94,49,134,first,&FT_SM,ink,BLK,0);
    ft_box(94,65,134,second,&FT_SM,ink,BLK,0);
}
static void ds_meter(unsigned channel,unsigned old,unsigned level,int fresh){
    unsigned y=channel?193:176;
    if(fresh)ft_box(12,y-2,31,channel?"OUT":"IN",&FT_SM,DREAM_LCD,BLK,0);
    for(unsigned i=0;i<16;++i)
        if(fresh||(i<old)!=(i<level))lcd_rect(45+11*i,y,9,10,i<level?DREAM_LCD:DS_TRACK);
}
// Radius-95 arc, +/-80 degrees, center (120,145). All dynamic marker
// updates restore a tiny clipped area of the same static arc; no framebuffer.
static const uint8_t ds_arc_xy[101][2]={
{26,129},{27,126},{28,123},{28,121},{29,118},{30,116},{31,113},{31,111},{32,108},{33,106},
{35,103},{36,101},{37,99},{38,96},{40,94},{41,92},{43,90},{44,88},{46,85},{48,83},
{49,81},{51,79},{53,78},{55,76},{57,74},{59,72},{61,71},{63,69},{65,67},{67,66},
{70,64},{72,63},{74,62},{77,61},{79,59},{81,58},{84,57},{86,56},{89,55},{91,54},
{94,54},{96,53},{99,52},{102,52},{104,51},{107,51},{109,51},{112,50},{115,50},{117,50},
{120,50},{123,50},{125,50},{128,50},{131,51},{133,51},{136,51},{138,52},{141,52},{144,53},
{146,54},{149,54},{151,55},{154,56},{156,57},{159,58},{161,59},{163,61},{166,62},{168,63},
{170,64},{173,66},{175,67},{177,69},{179,71},{181,72},{183,74},{185,76},{187,78},{189,79},
{191,81},{192,83},{194,85},{196,88},{197,90},{199,92},{200,94},{202,96},{203,99},{204,101},
{205,103},{207,106},{208,108},{209,111},{209,113},{210,116},{211,118},{212,121},{212,123},{213,126},
{214,129},};
static uint16_t ds_arc_pixel(unsigned x,unsigned y){
    int dx=(int)x-120,dy=(int)y-145,d=dx*dx+dy*dy;
    if(y>137)return BLK;
    if(d>=91*91&&d<=98*98){
        for(unsigned t=0;t<=100;t+=10){
            int tx=(int)x-ds_arc_xy[t][0],ty=(int)y-ds_arc_xy[t][1];
            if(tx*tx+ty*ty<=9)return t==50?DREAM_LCD:DS_DIM;
        }
        return DS_TRACK;
    }
    return BLK;
}
static void ds_arc_rows(unsigned first,unsigned count){
    lcd_win(12,first,216,count);
    for(unsigned y=first;y<first+count;++y)for(unsigned x=12;x<228;++x)lcd_px(ds_arc_pixel(x,y));
    lcd_end();
}
static void ds_arc_marker(int marker,int visible,uint16_t ink){
    if(marker<0||marker>100)return;
    unsigned x=ds_arc_xy[marker][0],y=ds_arc_xy[marker][1];
    lcd_win(x-5,y-5,11,11);
    for(unsigned j=y-5;j<=y+5;++j)for(unsigned i=x-5;i<=x+5;++i){
        int dx=(int)i-(int)x,dy=(int)j-(int)y;
        lcd_px(visible&&dx*dx+dy*dy<=25?ink:ds_arc_pixel(i,j));
    }
    lcd_end();
}
static void ds_tuner_note(const char *label){
    // Center box is inside the arc and does not intersect the moving marker.
    ft_box(76,87,88,label,&FT_XL,DREAM_LCD,BLK,1);
}
static void ds_tuner_cents(const char *label,const char *status,int good,int warn){
    ft_box(12,144,216,label,&FT_MD,DREAM_LCD,BLK,1);
    ft_box(12,168,104,"-50",&FT_SM,DS_DIM,BLK,0);
    ft_box(116,168,112,"+50",&FT_SM,DS_DIM,BLK,2);
    ft_box(12,190,216,status,&FT_MD,good?DREAM_INK:warn?YEL:DREAM_LCD,good?DREAM_LCD:DS_PANEL,1);
    lcd_rect(12,213,216,1,DS_EDGE);
}

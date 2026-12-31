#!/usr/bin/env python3
"""Apply Dark Studio only after the standalone vintage overlay. No DSP or storage changes."""
from pathlib import Path
import sys,shutil
root=Path(sys.argv[1]);here=Path(__file__).resolve().parent
p=root/'firmware/hardware/m8_ui.h';s=p.read_text()
def replace(start,end,new):
 global s
 a=s.index(start);b=s.index(end,a);s=s[:a]+new+s[b:]
replace('static __attribute__((noinline,minsize)) void live_header(', 'static void xl_row(','''#include "dark_studio.h"
static unsigned ds_live_fx(unsigned *synth){
    unsigned status=0;*synth=0;
    for(unsigned i=0;i<FX_SLOTS;++i){
        FxInstance *inst=fx_live.slot[i];if(!inst)continue;
        unsigned id=fx_u32(inst->image+12),enabled=(fx_live.enabled>>i)&1u;
        if(id==0x42575044u||id==0x42574853u){
            *synth=id==0x42575044u?1:2;if(enabled)status|=1;
        }else if(id==0x42574348u && enabled && fx_get(inst,0))status|=2;
        else if(id==0x4257444cu && enabled && fx_get(inst,0))status|=4;
        else if(id==0x42575256u && enabled && fx_get(inst,0))status|=8;
    }
    return status;
}
static void live_header(int index,const char *name,unsigned synth){
    char num[]="--";slot_number(num,index);
    ds_live_title(num,name,live_target?"SELECT PRESET":synth==1?"BOWED STRINGS":synth==2?"HARMONIC SYNTH":"LIVE CHAIN",live_target!=0);
}

''')
# Keep existing large-number mode renderer; compact scenes use the new strip.
s=s.replace('    unsigned x=(i%2)*LIVE_TILE_W,y=LIVE_TOP+(i/2)*LIVE_TILE_H;','    if(!live_numbers){ds_scene(i,active);return;}\n    unsigned x=(i%2)*LIVE_TILE_W,y=LIVE_TOP+(i/2)*LIVE_TILE_H;',1)
replace('    if(a!=old_in||b!=old_out){','static __attribute__((noinline,minsize)) void live_view','''    if(a!=old_in||b!=old_out){
        ds_meter(0,old_in,a,fresh);ds_meter(1,old_out,b,fresh);
        old_in=a;old_out=b;
    }
}
''')
s=s.replace('    static unsigned numbers, strip;','    static unsigned numbers,strip,previous_synth,fx_state,frame_part,was_pending;\n    unsigned synth=0,fx_status=ds_live_fx(&synth);',1)
s=s.replace('    if (ui_screen!=LIVE_SCREEN || numbers!=live_numbers) valid=0;','''    if (ui_screen!=LIVE_SCREEN || numbers!=live_numbers){
        valid=0;fx_state=16;frame_part=0;
    }''',1)
s=s.replace('    panel_dirty=back_paint_pending=0;\n    char name[17];','    panel_dirty=back_paint_pending=0;\n    if(!numbers && frame_part<9){ds_live_frame(frame_part++);return;}\n    char name[17];',1)
s=s.replace('index!=preset || header_color!=ink;','index!=preset || header_color!=ink || previous_synth!=synth || was_pending!=(live_target!=0);',1)
s=s.replace('        header_color=ink;','        header_color=ink;previous_synth=synth;was_pending=live_target!=0;',1)
s=s.replace('live_header(preset,title,ink);','live_header(preset,title,synth);',1)
needle='    const char *receipt=playing_receipt();\n    if (live_target) receipt=0;'
s=s.replace(needle,'''    if(!numbers && fx_status!=fx_state){
        for(unsigned i=0;i<4;++i)if(fx_state==16||((fx_status^fx_state)&(1u<<i)))ds_fx(i,(fx_status>>i)&1);
        fx_state=fx_status;
        return;
    }
'''+needle,1)
a=s.index('    if (!(valid&32) || hint!=last_hint');b=s.index('\n}\n',a)
s=s[:a]+'''    int hold=freeze && fx_get(freeze,0);
    const char *footer=numbers||adaptive_warning||faults||receipt||freeze_notice ? hint :
          hold?"FREEZE ON":freeze?(live_preset_feet()?"PRESET / FREEZE OFF":"SCENE / FREEZE OFF"):hint;
    if (!(valid&32) || footer!=last_hint || (hint==preset_receipt && last_receipt!=preset_epoch)) {
        const int fresh=!(valid&32);
        if(numbers){
            ft_box(0,212,240,hint,&FT_SM,(adaptive_warning || faults)?YEL:UI_DIM,BLK,1);
            lcd_rect(0,227,240,13,BLK);
        }else{
            ft_box(12,213,216,footer,&FT_SM,(adaptive_warning||faults)?YEL:
                   hold?DREAM_INK:DREAM_LCD,hold&&!adaptive_warning&&!faults?DREAM_LCD:DS_PANEL,1);
            if(fresh)dream_live_meter(now,1);
        }
        last_hint=footer;last_receipt=preset_epoch;valid|=32;
    }
    if(!numbers)dream_live_meter(now,0);'''+s[b:]
replace('enum { TUNER_SCREEN=9, SCALE_LEFT=', 'enum { TAP_SCREEN=11 }', '''enum { TUNER_SCREEN=9 };
static __attribute__((noinline,minsize)) void tuner_view(void){
    static struct {
        unsigned cleared,arc;
        int ref,pitch,marker,cents,error,in_tune;
    } paint;
    static const char pitches[]="CCDDEFFGGAAB";
    if(ui_screen!=TUNER_SCREEN){
        ui_screen=TUNER_SCREEN;
        paint.cleared=paint.arc=0;paint.ref=0;
        paint.pitch=paint.marker=paint.cents=paint.error=paint.in_tune=-999;
    }
    int available=m3_available(),active=tuning&&available;
    int note=active?tuner.note:-1,cents=note<0?0:tuner.cents;
    int pitch=note<0?-1:note%12,in_tune=note>=0&&cents>-5&&cents<5;
    int error=active?0:available?1:2;
    shown_note=note;shown_cents=tuner.cents;
    if(paint.cleared<5){lcd_rect(0,48*paint.cleared++,240,48,BLK);return;}
    int ref=TUNE_A4_DEFAULT+tuner.reference_offset;
    if(paint.ref!=ref){
        char label[12];memcpy(number(label,ref)," Hz",4);
        ft_box(12,8,105,"TUNER",&FT_SM,DREAM_LCD,BLK,0);
        ft_box(117,8,111,label,&FT_SM,DREAM_LCD,BLK,2);
        lcd_rect(12,30,216,1,DS_EDGE);paint.ref=ref;return;
    }
    if(paint.arc<6){
        ds_arc_rows(42+16*paint.arc,16);++paint.arc;return;
    }
    if(paint.pitch!=pitch){
        char label[3]={pitch<0?'-':pitches[pitch],0,0};
        if(pitch>=0&&((1u<<pitch)&0x54a))label[1]='#';
        ds_tuner_note(label);paint.pitch=pitch;return;
    }
    int marker=note<0?-1:50+(cents< -50?-50:cents>50?50:cents);
    if(paint.marker!=marker){
        ds_arc_marker(paint.marker,0,DREAM_LCD);
        ds_arc_marker(marker,1,DREAM_LCD);
        paint.marker=marker;
    }
    if(paint.cents!=cents||paint.error!=error||paint.in_tune!=in_tune){
        char label[16]="";
        if(note>=0){label[0]=cents<0?'-':cents>0?'+':' ';memcpy(number(label+1,cents<0?-cents:cents)," cents",7);}
        ds_tuner_cents(label,error==1?"LOAD LIMIT":error==2?"MODE LIMIT":note<0?"NO SIGNAL":in_tune?"IN TUNE":cents<0?"FLAT":"SHARP",in_tune,error);
        paint.cents=cents;paint.error=error;paint.in_tune=in_tune;
    }
}

''')
p.write_text(s)
shutil.copyfile(here/'dark_studio.h',root/'firmware/hardware/dark_studio.h')

# Actual caller used to draw the status bar and overlapping version text on
# top of the splash; defer status until the splash exits and keep metadata
# in the safe 215..234 footer. Build ID remains available in About.
q=root/'firmware/core/compute.c';c=q.read_text()
def edit(old,new):
 global c
 assert c.count(old)==1,old
 c=c.replace(old,new,1)
edit('        lcd_text(8,193,version_text,WHT,BLK,1);\n        lcd_text(8,215,"BUILD " BUILD_ID,WHT,BLK,1);',
     '        lcd_text(8,215,"DREAM " DREAM_VERSION,WHT,BLK,1);')
edit('        status_bar(battery,active_mode,clipped,position,now);\n        if (splash) {','        if (splash) {')
edit('            splash=0;\n            panel_dirty=1;','            splash=0;\n            lcd_rect(0,0,240,24,BLK);\n            panel_dirty=1;')
edit('            panel_lights(now);\n        }\n        if ((configured || tap_mode','            panel_lights(now);\n        }\n        status_bar(battery,active_mode,clipped,position,now);\n        if ((configured || tap_mode')
q.write_text(c)

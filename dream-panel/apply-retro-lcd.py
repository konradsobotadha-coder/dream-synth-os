#!/usr/bin/env python3
"""Dream Synth OS 0.6.2 UI overlay on the tested 0.6.1 standalone tree."""
from pathlib import Path
import sys
root=Path(sys.argv[1]); here=Path(__file__).parent
p=root/'firmware/core/version.h'; p.write_text(p.read_text().replace('0.6.1','0.6.2'))
def edit(path, old, new):
 p=root/path;s=p.read_text();assert old in s,(path,old);p.write_text(s.replace(old,new,1))
def slice_edit(path,a,b,new):
 p=root/path;s=p.read_text();i=s.index(a);j=s.index(b,i);p.write_text(s[:i]+new+s[j:])
core='firmware/core/'; hw='firmware/hardware/'
# Positive RGB565 LCD matching the approved mock-up; separate black splash.
edit(hw+'dream_vintage_meter.h','DREAM_LCD=0xcea7, DREAM_INK=0x1922, DREAM_TRACK=0x8485, DREAM_AMBER=0xcea7','DREAM_LCD=0xd729, DREAM_INK=0x10c1, DREAM_TRACK=0x9d66, DREAM_AMBER=0xd729')
edit(hw+'lcd_text.h','static void lcd_text(uint32_t x,','static unsigned lcd_text_width(const char *s)\n{\n    unsigned w=0;\n    while(*s){unsigned c=(uint8_t)*s++;unsigned g=(c>=32&&c<=126?c:\'?\')-32;w+=1+(font_lookup[g]>>12);}\n    return w;\n}\n\nstatic void lcd_text(uint32_t x,')
edit(core+'compute.c','lcd_text(8,215,"DREAM " DREAM_VERSION,WHT,BLK,1);','const char *version="DREAM " DREAM_VERSION;\n        lcd_text((240-lcd_text_width(version))/2,215,version,WHT,BLK,1);')
# Keep old scene numbers and storage encodings intact, but remove their panel entry points.
p=core+'m3_panel.h'
edit(p,'ASK_NEW, ASK_SERIAL, ASK_BANK };','ASK_NEW, ASK_SERIAL, ASK_BANK, ASK_PRESET_DELETE };')
edit(p,'LLP_COPY_SCENE, LLP_BACK, LLP_MENU_COUNT,','LLP_COPY_SCENE, LLP_BACK, LLP_DELETE, LLP_MENU_COUNT,')
edit(p,'    if (live_fsw<2) return live_fsw;\n    return live_fsw==2 ? external_midi_ready() : !external_midi_ready();','    return 1; // Both foot switches select presets, never scenes.')
edit(p,'    {BUTTON_SERVICE,0,"Panel buttons"},\n','')
edit(p,'    {GLOBAL_PICK,GLOBAL_VIEW,"LIVE VIEW"},\n    {GLOBAL_PICK,GLOBAL_FSW,"LIVE FSW"},{GLOBAL_PICK,GLOBAL_RECALL,"RECALL SCENE"},\n','')
edit(p,'    {DEFAULT_PAGE_SERVICE,0,"Default Page"},{LOGO_SERVICE,0,"Startup Logo"}','    {LOGO_SERVICE,0,"Startup Logo"}')
edit(p,'static const char *const button_names[]={"FX","AMP","MOD","DLY","REV","CAB"};','static const char *const button_names[]={"SYNTH","ENVELOPE","CHORUS","DELAY","REVERB","FREEZE"};')
# The explicit IDs are used only for Dream panel routing; no DSP or ABI changes.
edit(p,'#include "effect_menu.h"','''static unsigned dream_model(unsigned id)
{
    return id==0x42575044u?1:id==0x42574853u?2:id==0x4753594eu?3:0;
}
static unsigned dream_slot_kind(unsigned id)
{
    return dream_model(id)?1:id==0x4257465au?2:id==0x42574348u?3:id==0x4257444cu?4:id==0x42575256u?5:0;
}
#include "effect_menu.h"''')
edit(p,'static DreamTunerGesture dream_tuner;','static DreamTunerGesture dream_tuner, dream_presets;')
# Existing chord FSM drains both keys including staggered release. Short chord fires on stable both-down.
edit(p,'(keys&(KEY_FX|KEY_AMP))==(KEY_FX|KEY_AMP) || dream_tuner.state;','(keys&(KEY_FX|KEY_AMP))==(KEY_FX|KEY_AMP) || dream_tuner.state ||\n        (keys&(KEY_MOD|KEY_DLY))==(KEY_MOD|KEY_DLY) || dream_presets.state;')
edit(p,'dream_tuner.state=(keys&(KEY_FX|KEY_AMP))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;','dream_tuner.state=(keys&(KEY_FX|KEY_AMP))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;\n        dream_presets.state=(keys&(KEY_MOD|KEY_DLY))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;')
# ROM priority drains any overlapping preset chord as well.
pth=root/p;s=pth.read_text();needle='dream_tuner.state=(keys&(KEY_FX|KEY_AMP))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;';pos=s.index(needle,s.index('if ((keys & ROM_KEYS) == ROM_KEYS)'));s=s[:pos+len(needle)]+'\n        dream_presets.state=(keys&(KEY_MOD|KEY_DLY))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;'+s[pos+len(needle):];pth.write_text(s)
edit(p,'    if (!tap_mode && foot.single==FOOT_DOWN','''    unsigned preset_event=dream_tuner_gesture(&dream_presets,keys,KEY_MOD|KEY_DLY,ticks,0);
    if(preset_event!=DREAM_TUNER_NONE){
        pending_tap=second_tap=push_pending=mod_replace_preview=0;
        held|=KEY_MOD|KEY_DLY;
        if(preset_event==DREAM_TUNER_TOGGLE){panel_home();llp_panel_open();}
        return 0;
    }
    if (!tap_mode && foot.single==FOOT_DOWN''')
# HOME short returns home, hold remains settings; retain double HOME only as back shortcut inside menus.
edit(p,'        if (working_screen()) live_mode^=1;\n        panel_home();','        live_mode=1; panel_home();')
edit(p,'            if (working_screen()) llp_panel_open();\n            else chain_panel_back();','            if (working_screen()) panel_home();\n            else chain_panel_back();')
edit(p,'            if (live_mode && !(page==PLAY && live_preset_feet())) { if (llp_active_for_feet()) llp_panel_foot(step); }\n            else preset_step(step);','            preset_step(step);')
# Dedicated envelope page for the two current engines, same native parameter indexes.
edit(core+'effect_menu.h','    unsigned total=inst->image[32];\n    const uint8_t *u=fx_ui(inst->image);','''    unsigned total=inst->image[32];
    unsigned model=dream_model(fx_u32(inst->image+12));
    if(direct_key==1 && (model==1||model==2) && total>=17){
        static const uint8_t env[]={5,6,13,12}; // attack, release, sustain, legato
        v->groups=NULL;fx_menu=0;v->graph=v->setup=288;v->count=4;v->cursor=0;
        for(unsigned i=0;i<4;i++){v->items[i]=env[i];if(fx_field==env[i])v->cursor=i;}
        fx_field=v->items[v->cursor];fx_window(v,v->cursor);return;
    }
    const uint8_t *u=fx_ui(inst->image);''')
p=core+'m7_panel.h'
edit(p,'"SAVE","LOAD","NEW EMPTY","SAVE AS","RENAME","COLOR","SCENE","COPY SCENE TO","BACK"','"SAVE","LOAD","NEW EMPTY","SAVE AS","RENAME","COLOR","SCENE","COPY SCENE TO","BACK","DELETE"')
slice_edit(p,'static unsigned preset_rows(void)','static void llp_panel_turn','''static const uint8_t dream_preset_actions[]={LLP_SAVE,LLP_LOAD,LLP_NEW_EMPTY,LLP_SAVE_AS,LLP_NAME,LLP_COLOR,LLP_DELETE,LLP_BACK};
static unsigned preset_rows(void){return sizeof dream_preset_actions-(llp_active<0);}
static unsigned preset_action(unsigned row){
    if(llp_active<0){if(!row)return LLP_SAVE_AS;row+=(row>=3);}
    return dream_preset_actions[row];
}
static unsigned preset_row(void){for(unsigned i=0;i<preset_rows();++i)if(preset_action(i)==llp_field)return i;return 0;}

''')
# Delete in native LIB6 bank, preserving the existing guard: active preset cannot be removed.
edit(p,'    if (llp_field==LLP_NEW_EMPTY) {','''    if (llp_field==LLP_DELETE) {
#if COMPUTE_LIB6
        if(!llp_editing){llp_value=llp_active>=0?(unsigned)llp_active:0;llp_editing=1;return FX_OK;}
        if(!llp_exists(llp_value) || (int)llp_value==llp_active){llp_message="Load another preset first";return FX_ORDER;}
        confirm_open(ASK_PRESET_DELETE,llp_value);return FX_OK;
#else
        return FX_ORDER;
#endif
    }
    if (llp_field==LLP_NEW_EMPTY) {''')
edit(p,'    live_mode=default_live;\n    panel_home();\n    chain_cursor=CH_TITLE;','    live_mode=1;\n    panel_home();\n    chain_cursor=CH_TITLE;')
edit(p,'    live_mode=default_live;\n','    live_mode=1;\n')
# Add/replace picker filters out legacy amplifier and cabinet effects.
edit(p,'unsigned add_menu_open(uint32_t exclude)','unsigned add_menu_open(uint32_t exclude,unsigned kind)')
edit(p,'        if (!library_choice(i) || entry->id==exclude) continue;\n        unsigned category=llfx_category(STORE_NAME(entry));','''        if (!library_choice(i) || entry->id==exclude) continue;
        unsigned category=llfx_category(STORE_NAME(entry));
        if(category==LLFX_CAT_AMP||category==LLFX_CAT_CAB)continue;
        if(kind && dream_slot_kind(entry->id)!=kind)continue;
        if(kind==1){if(dream_model(entry->id)>2)continue;category=LLFX_CAT_SYN;}''')
q=root/p;s=q.read_text().replace('add_menu_open(0)','add_menu_open(0,0)');q.write_text(s)
# Fixed physical keys on the dedicated synthesizer. Manual legacy assignments remain in storage.
slice_edit(p,'static int assigned_slot(unsigned key)','static void panel_slots_moved','''static int assigned_slot(unsigned key){(void)key;return -1;}
static unsigned dream_key_kind(unsigned key){static const uint8_t kinds[]={1,1,3,4,5,2};return key<6?kinds[key]:0;}
static int shortcut_match(unsigned slot,unsigned key){return fx_live.slot[slot] && dream_slot_kind(fx_u32(fx_live.slot[slot]->image+12))==dream_key_kind(key);}
static unsigned shortcut_slot(unsigned key){for(unsigned i=0;i<FX_SLOTS;++i)if(shortcut_match(i,key))return i;return FX_SLOTS;}

''')
edit(p,'    direct_key=key;\n    fx_from_chain=0;\n}\n\nstatic void panel_shortcut','    direct_key=key;\n    if(key==1 && dream_model(fx_u32(fx_live.slot[slot]->image+12))<3)fx_field=5;\n    fx_from_chain=0;\n}\n\nstatic void panel_shortcut')
edit(p,'    if (key==direct_key && (page==FX_VIEW || page==FX_EDIT)) {','    if(key==0||key==1||key==5){panel_shortcut(key);return;}\n    if (key==direct_key && (page==FX_VIEW || page==FX_EDIT)) {')
edit(p,'    direct_choice=add_menu_open(level==DIRECT_REPLACE && fx_live.slot[direct_slot] ? direct_id : 0);','''    unsigned kind=dream_key_kind(direct_key);
    direct_choice=add_menu_open(level==DIRECT_REPLACE && fx_live.slot[direct_slot] ? direct_id : 0,kind);
    if(kind && direct_choice<LLFX_CAT_COUNT){add_select_category(&direct_choice);return;}''')
# FX hold selects one of the other installed synthesis engines, not bypass.
edit(p,'    unsigned effect=(page==FX_VIEW || page==FX_EDIT) ? fx_selected : FX_SLOTS;','''    if(key==0){
        if(!released)return;
        unsigned slot=shortcut_slot(0);
        if(duration<PANEL_HOLD_TICKS){shortcut_tap(0);return;}
        if(slot<FX_SLOTS){quick_replace_open(slot,0,0);return;}
        shortcut_open(0,slot);if(page==DIRECT_VIEW)direct_library(DIRECT_ADD);return;
    }
    unsigned effect=(page==FX_VIEW || page==FX_EDIT) ? fx_selected : FX_SLOTS;''')
# Do not route category-back for dedicated picker: after back return to module/home.
edit(p,'    if ((direct_level==DIRECT_ADD || direct_level==DIRECT_REPLACE) && !picking_category) {\n        add_back_to_category(&direct_choice); panel_dirty=1;','    if ((direct_level==DIRECT_ADD || direct_level==DIRECT_REPLACE) && !picking_category && !dream_key_kind(direct_key)) {\n        add_back_to_category(&direct_choice); panel_dirty=1;')
edit(p,'    if (confirm_kind<=ASK_SAVE_AS || confirm_kind==ASK_NEW) return perform_preset','''    if(confirm_kind==ASK_PRESET_DELETE){
#if COMPUTE_LIB6
        if((int)confirm_slot==llp_active||!llp_exists(confirm_slot))return FX_ORDER;
        int mode=llp_pause();if(mode==-2)return FX_AUDIO_BUSY;
        unsigned rc=bank_replace(confirm_slot,NULL,llp_selected);
        if(!store_resume_audio(mode))rc=FX_MODE;
        llp_editing=0;llp_panel_result(rc);if(!rc)llp_message="Preset deleted";return rc;
#else
        return FX_ORDER;
#endif
    }
    if (confirm_kind<=ASK_SAVE_AS || confirm_kind==ASK_NEW) return perform_preset''')
# Rewrite positive LCD live display with five real module tiles and no scene UI.
p=hw+'m8_ui.h'
slice_edit(p,'static unsigned ds_live_fx','static void xl_row','''static unsigned ds_live_fx(unsigned *synth){
    unsigned status=0;*synth=0;
    for(unsigned i=0;i<FX_SLOTS;++i){
        FxInstance *inst=fx_live.slot[i];if(!inst)continue;
        unsigned id=fx_u32(inst->image+12),enabled=(fx_live.enabled>>i)&1u,kind=dream_slot_kind(id);
        if(kind==1){*synth=dream_model(id);if(enabled)status|=1;}
        else if(kind && enabled && fx_get(inst,0))status|=1u<<(kind-1);
    }
    return status;
}
static void live_header(int index,const char *name,unsigned synth){
    char num[]="--";slot_number(num,index);
    ds_live_title(num,name,live_target?"SELECT PRESET":synth==1?"BOWED STRINGS":synth==2?"HARMONIC SYNTH":synth==3?"DREAM SYNTH":"NO SYNTH",live_target!=0);
}

''')
slice_edit(p,'static __attribute__((noinline,minsize)) void live_view','static __attribute__((noinline,minsize)) void library_rows','''static __attribute__((noinline,minsize)) void live_view(unsigned faults,uint32_t now)
{
    static int preset;
    static char previous[17];
    static unsigned valid,previous_synth,fx_state,frame_part,was_pending,last_receipt;
    static const char *last_hint;
    unsigned synth=0,fx_status=ds_live_fx(&synth);
    if(ui_screen!=LIVE_SCREEN){valid=0;fx_state=32;frame_part=0;}
    ui_screen=LIVE_SCREEN;panel_dirty=back_paint_pending=0;
    if(frame_part<9){ds_live_frame(frame_part++);return;}
    char name[17];int index=llp_active;
    if(live_target){index=live_target-1;memcpy(name,llp_groups[index/LLP_PER_GROUP].name[index%LLP_PER_GROUP],sizeof name);}
    else preset_name(&llp_edit,name);
    if(!(valid&16)||index!=preset||previous_synth!=synth||was_pending!=(live_target!=0)||memcmp(previous,name,sizeof name)){
        previous_synth=synth;was_pending=live_target!=0;memcpy(previous,name,sizeof name);preset=index;valid|=16;
        live_header(preset,*name?name:preset==LLP_TEMP?"Unsaved":preset>=0?"Untitled":"New preset",synth);return;
    }
    if(fx_status!=fx_state){
        for(unsigned i=0;i<5;++i)if(fx_state==32||((fx_status^fx_state)&(1u<<i)))ds_fx(i,(fx_status>>i)&1);
        fx_state=fx_status;return;
    }
    const char *receipt=live_target?0:playing_receipt();
    const char *notice=panel_fx_notice&&fm1_ticks()-panel_notice_at<1800000u*FM1_TICKS_PER_US?panel_fx_notice:0;
    const char *hint=adaptive_warning?adaptive_reason:faults?dma_fault_hint():receipt?receipt:notice?notice:"PRESET  /  MOD+DLY";
    if(!(valid&32)||hint!=last_hint||(hint==preset_receipt&&last_receipt!=preset_epoch)){
        ft_box(12,213,216,hint,&FT_SM,DREAM_INK,DREAM_LCD,1);
        if(!(valid&32))dream_live_meter(now,1);
        last_hint=hint;last_receipt=preset_epoch;valid|=32;
    }
    dream_live_meter(now,0);
}

''')
# Obsolete scene renderer was referenced only by the removed performance mode.
slice_edit(p,'static void scene_letter','static const char *dma_fault_hint','')
edit(p,'    char val[18],scene[]="SCENE A";\n    scene[6]+=llp_edit.scene;','    char val[18];')
edit(p,'cell(2+i,0,122,scene,','cell(2+i,0,122,"MODULE",')
edit(p,'const char *label=setup ? "SETUP" : fx_menu ? fx_menu_name(&view,fx_menu) : llfx_categories[inst->category].name;','const char *label=direct_key==1?"ENVELOPE":setup?"SETUP":fx_menu?fx_menu_name(&view,fx_menu):dream_model(fx_u32(inst->image+12))?"SYNTH":llfx_categories[inst->category].name;')
edit(p,'foot ? "MOD + PARA: LEARN" : "All scenes"','foot ? "MOD + PARA: LEARN" : "Preset parameter"')
edit(p,'        memcpy(buf,"Scene A",8); buf[6]+=llp_edit.scene;\n        cell(1,1,76,buf,SMALL,YEL,BLK,FLAT);','        cell(1,1,76,"PRESET",SMALL,YEL,BLK,FLAT);')
edit(p,'    else line(1,llp_labels[llp_field],MEDIUM,YEL,BLK);','    else line(1,llp_labels[llp_field],MEDIUM,YEL,BLK);') if False else None
edit(p,'llp_field==LLP_LOAD || llp_field==LLP_SAVE_AS','llp_field==LLP_LOAD || llp_field==LLP_SAVE_AS') if False else None
# Add delete to the bank picker and confirmation display.
q=root/p;s=q.read_text();print('bank condition:',[line for line in s.splitlines() if 'int bank=' in line]);
s=s.replace('llp_field==LLP_LOAD || (save_as','llp_field==LLP_LOAD || llp_field==LLP_DELETE || (save_as')
s=s.replace('if (confirm_kind==ASK_NEW) memcpy(info,"New empty preset",17);','if(confirm_kind==ASK_PRESET_DELETE){end=slot_number(end,confirm_slot);*end++=\' \';const char *name=bank_name(confirm_slot);while((*end++=*name++)){} }\n    else if (confirm_kind==ASK_NEW) memcpy(info,"New empty preset",17);')
s=s.replace('confirm_kind==ASK_CREATE ? "Create empty"','confirm_kind==ASK_PRESET_DELETE ? "Delete preset" : confirm_kind==ASK_CREATE ? "Create empty"').replace('"Remove all scenes"','"Remove module"')
s=s.replace('picker ? (direct_level==DIRECT_ADD','picker && direct_key==0 ? "SYNTH ENGINE" : picker ? (direct_level==DIRECT_ADD')
s=s.replace('picker && direct_key==0 ? "SYNTH ENGINE"','picker && direct_key==0 ? "SYNTH ENGINE"')
q.write_text(s)
# Positive background for every normal menu. Inversion is only selected rows.
slice_edit(p,'        // text/selected surfaces to the vintage palette','        ui_screen=screen; panel_dirty=0;','''        // Dark ink on positive LCD; selected rows reverse, bypass remains readable.
        for(unsigned r=0;r<ROWS;++r){
            if(!target[r][0].width)line(r,"",SMALL,UI_DIM,BLK);
            for(unsigned c=0;c<COLS;++c){
                UiCell *v=&target[r][c];if(!v->width)continue;
                if(v->bg==RED){v->fg=WHT;continue;}
                int selected=v->bg==UI_CARD || (v->bg!=BLK && v->bg!=UI_BYPASS);
                v->bg=selected?DREAM_INK:v->bg==UI_BYPASS?DS_TRACK:DREAM_LCD;
                v->fg=selected?DREAM_LCD:DREAM_INK;
                if(v->bar_color)v->bar_color=v->fg;
            }
        }
''')
# Status bar has no hidden A-D display. Keep the stock battery/clip indicators.
p=hw+'m8_screen.h'
slice_edit(p,'    unsigned scene=llp_has_working()','    int ext=home','''    unsigned key=(uint16_t)llp_active+2u; if(clip)key=1;
    if(key!=last_middle){
        unsigned x=home?4:78,w=home?74:49;char middle[8]="CLIP";
        if(!clip)slot_number(middle,llp_active);
        ft_box(x,4,w,middle,&FT_SM,clip?RED:DREAM_LCD,BLK,!home);last_middle=key;
    }
''')
# Tuner uses the exact same palette as the home/menu UI, except splash remains black.
p=hw+'m8_ui.h'
q=root/p;s=q.read_text();a=s.index('enum { TUNER_SCREEN=9');b=s.index('enum { TAP_SCREEN=11',a);t=s[a:b].replace('lcd_rect(0,48*paint.cleared++,240,48,BLK)','lcd_rect(0,48*paint.cleared++,240,48,DREAM_LCD)').replace('&FT_SM,DREAM_LCD,BLK','&FT_SM,DREAM_INK,DREAM_LCD').replace('ds_arc_marker(paint.marker,0,DREAM_LCD)','ds_arc_marker(paint.marker,0,DREAM_INK)').replace('ds_arc_marker(marker,1,DREAM_LCD)','ds_arc_marker(marker,1,DREAM_INK)');q.write_text(s[:a]+t+s[b:])
# Header is kept as a separate reusable implementation.
(root/hw/'dark_studio.h').write_text((here/'retro_lcd.h').read_text())

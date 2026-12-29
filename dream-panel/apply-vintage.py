#!/usr/bin/env python3
"""Overlay the audited 240x240 Dream panel onto a pinned COMPUTE tree.
Preserve module/ABI/preset layout; separate Freeze, tuner and recovery chords. Refuse mismatched source."""
from pathlib import Path
import sys, shutil
root=Path(sys.argv[1])
def patch(path, edits):
    p=root/path
    s=p.read_text()
    for before, after in edits:
        if s.count(before)!=1:
            raise SystemExit(f'Expected exactly one match: {path}: {before[:90]}')
        s=s.replace(before,after,1)
    p.write_text(s)
shutil.copyfile(Path(__file__).with_name('vintage_meter.h'),root/'firmware/hardware/dream_vintage_meter.h')
shutil.copyfile(Path(__file__).with_name('dream_logo.h'),root/'firmware/hardware/dream_logo.h')
shutil.copyfile(Path(__file__).with_name('sas_logo.h'),root/'firmware/hardware/sas_logo.h')
(root/'firmware/hardware/dream_boot.h').write_text(Path(__file__).with_name('dream_boot.h').read_text().replace('"vintage_meter.h"','"dream_vintage_meter.h"'))
patch('firmware/hardware/m8_screen.h',[
('#include "wordmark.h"', '#include "wordmark.h"\n#include "dream_logo.h"\n#include "dream_vintage_meter.h"'),
('static unsigned startup_step(unsigned elapsed,unsigned previous)\n{\n    unsigned phase=elapsed/160;\n    if (phase>7) phase=7;\n    if (phase==previous) return phase;\n    // Each Pono glyph spans three bitmap columns followed by one separator.\n    if (previous<7) wordmark_strip(previous*4*LOGO_SCALE,3*LOGO_SCALE,COMPUTE_YELLOW);\n    if (phase<7) wordmark_strip(phase*4*LOGO_SCALE,3*LOGO_SCALE,WHT);\n    leds_write((uint8_t)~(phase<7 ? 1u<<phase : 127u));\n    return phase;\n}', '''#include "dream_boot.h"
static unsigned startup_step(unsigned elapsed,unsigned previous)
{
    return dream_startup_step(elapsed,previous);
}''')
])
patch('firmware/core/compute.c',[
('        wordmark_strip(0,LOGO_W,COMPUTE_YELLOW);','        dream_boot_logo();')
])

patch('firmware/core/m3_audio.h',[
('static void m3_slice(Master *m, const int32_t *rx, int32_t *tx, unsigned words)', '''#if COMPUTE_M7
#include "dream_vintage_meter.h"
// CPU0 only: audio IRQ writes; the foreground takes a snapshot with IRQs excluded.
static volatile unsigned dream_input_peak, dream_output_peak;
static unsigned dream_meter_cursor;
static inline void dream_capture(volatile unsigned *peak,int32_t left,int32_t right)
{
    unsigned v=dream_magnitude(left),r=dream_magnitude(right);
    if(r>v)v=r;
    if(v>*peak)*peak=v;
}
#endif
static void m3_slice(Master *m, const int32_t *rx, int32_t *tx, unsigned words)'''),
('    const int32_t *raw = rx;','''    const int32_t *raw = rx;
#if COMPUTE_M7
    // One rotating stereo sample per slice; no extra buffer, no signal modification.
    unsigned dream_at=frames ? 2*(dream_meter_cursor++&(frames-1)):0;
    if (frames && !admission_frame)
        dream_capture(&dream_input_peak,pcm24(raw[dream_at]),pcm24(raw[dream_at+1]));
#endif'''),
('    clock_frame+=frames;', '''    if (frames && !admission_frame)
        dream_capture(&dream_output_peak,tx[dream_at],tx[dream_at+1]);
    clock_frame+=frames;''')])
patch('firmware/hardware/m8_ui.h',[
('LIVE_TILE_H=69','LIVE_TILE_H=60'),
('    slot_number(num,index);\n    lcd_rect(0,24,88,2,BLK);','''    slot_number(num,index);
    ink=DREAM_INK;
    lcd_rect(0,24,88,2,DREAM_LCD);'''),
('    ft_box(0,26,88,num,number_font,ink,BLK,1);','    ft_box(0,26,88,num,number_font,ink,DREAM_LCD,1);'),
('    lcd_rect(0,end,88,LIVE_TOP-end,BLK);','    lcd_rect(0,end,88,LIVE_TOP-end,DREAM_LCD);'),
('    lcd_rect(x,24,w,y-24,BLK);','    lcd_rect(x,24,w,y-24,DREAM_LCD);'),
('    lcd_rect(x,y+h,w,LIVE_TOP-y-h,BLK);','    lcd_rect(x,y+h,w,LIVE_TOP-y-h,DREAM_LCD);'),
('    ft_box(x,y,w,first,f,WHT,BLK,0);\n    if (second[0]) ft_box(x,y+f->h,w,second,f,WHT,BLK,0);','''    ft_box(x,y,w,first,f,DREAM_INK,DREAM_LCD,0);
    if (second[0]) ft_box(x,y+f->h,w,second,f,DREAM_INK,DREAM_LCD,0);'''),
('    uint16_t bg=active ? color : 0x1082;','''    (void)color;
    uint16_t bg=active ? DREAM_LCD : 0x2946;'''),
('    uint16_t fg=active ? (luma>112 ? BLK : WHT) : 0x8410;\n    uint16_t border=active ? WHT : UI_CARD;','''    uint16_t fg=active ? (luma>112 ? DREAM_INK : DREAM_LCD) : DREAM_LCD;
    uint16_t border=active ? DREAM_AMBER : UI_CARD;'''),
('static __attribute__((noinline,minsize)) void live_view(unsigned faults)','''// Tiny footer; per update only 32 small segments, no full-screen animation.
static void dream_live_meter(unsigned now,int fresh)
{
    static unsigned held_in,held_out,at,old_in=17,old_out=17;
    if(!fresh && now-at<100u)return;
    at=now;
    fm1_irq_off();
    unsigned in=dream_input_peak,out=dream_output_peak;
    dream_input_peak=dream_output_peak=0;
    fm1_irq_on();
    if(fresh){held_in=held_out=0;old_in=old_out=17;}
    held_in=dream_meter_decay(held_in,in);
    held_out=dream_meter_decay(held_out,out);
    unsigned a=dream_meter_segments(held_in),b=dream_meter_segments(held_out);
    if(a!=old_in||b!=old_out){
        if(fresh){
            lcd_rect(0,218,240,22,BLK);
            lcd_text(2,218,"IN",DREAM_LCD,BLK,1);
            lcd_text(121,218,"OUT",DREAM_LCD,BLK,1);
        }
        for(unsigned i=0;i<16;++i){
            if(fresh||(i<a)!=(i<old_in))lcd_rect(30+5*i,225,4,8,i<a?DREAM_LCD:DREAM_INK);
            if(fresh||(i<b)!=(i<old_out))lcd_rect(157+5*i,225,4,8,i<b?DREAM_LCD:DREAM_INK);
        }
        old_in=a;old_out=b;
    }
}
static __attribute__((noinline,minsize)) void live_view(unsigned faults,uint32_t now)'''),
('    const char *receipt=playing_receipt();\n    if (live_target) receipt=0;', '''    const char *receipt=playing_receipt();
    if (live_target) receipt=0;'''),
('        unsigned y=LIVE_TOP+2*LIVE_TILE_H;','        unsigned y=numbers ? 212 : LIVE_TOP+2*LIVE_TILE_H;'),
('        last_hint=hint; last_receipt=preset_epoch; valid|=32;\n    }','''        last_hint=hint; last_receipt=preset_epoch; valid|=32;
        if(!numbers)dream_live_meter(now,1);
    } else if(!numbers)dream_live_meter(now,0);'''),
('live_view(faults); return 1;','live_view(faults,now); return 1;'),
('        // Empty strips must overwrite the preceding screen as well.','''        // The normal chain and edit screens retain their layout. Translate
        // text/selected surfaces to the vintage palette, preserving warning red/yellow.
        for(unsigned r=0;r<ROWS;++r)for(unsigned c=0;c<COLS;++c){
            UiCell *v=&target[r][c];
            if(!v->width)continue;
            if(v->fg==RED||v->fg==YEL||v->bg==RED)continue;
            if(v->bg==UI_BYPASS){v->bg=0x2946;v->fg=DREAM_LCD;}
            else if(v->bg==UI_CARD){v->bg=BLK;v->fg=DREAM_LCD;}
            else if(v->bg!=BLK){
                // All active chain tiles have the positive LCD fill, regardless
                // of their original category luminance. Bypass and empty remain distinct.
                v->bg=DREAM_LCD;v->fg=DREAM_INK;
            }else if(v->fg!=BLK)v->fg=DREAM_LCD;
            if(v->bar_color)v->bar_color=DREAM_AMBER;
        }
        // Empty strips must overwrite the preceding screen as well.''')
])
# Keep persisted COMPUTE enums/layout unchanged; tuner is shortcut-only.
shutil.copyfile(Path(__file__).with_name('freeze_gesture.h'),root/'firmware/core/dream_freeze_gesture.h')
shutil.copyfile(Path(__file__).with_name('tuner_gesture.h'),root/'firmware/core/dream_tuner_gesture.h')
patch('firmware/core/m3_panel.h',[
('    {TUNER_SERVICE,0,"Tuner"},\n',''),
('static void panel_open_tuner(void)\n{','static __attribute__((unused)) void panel_open_tuner(void)\n{'),
('    else if (page == PLAY && service == TUNER_SERVICE) panel_open_tuner();','    else if (page == PLAY && service == TUNER_SERVICE) panel_home();'),
('        while (service>=FX_SERVICE && !fx_live.slot[service-FX_SERVICE]);','        while (service==TUNER_SERVICE || (service>=FX_SERVICE && !fx_live.slot[service-FX_SERVICE]));'),
('    if (page == PLAY) service = wrapped(service, step, SERVICE_COUNT);','    if (page == PLAY) { do service=wrapped(service,step,SERVICE_COUNT); while(service==TUNER_SERVICE); }'),
('        if (page != TUNER) panel_open_tuner();','        panel_home();'),
('    static uint32_t feet_since, home_since, rom_since;','    static uint32_t home_since, rom_since;'),
('    static uint8_t foot_chord, home_fired, rom_chord;','    static uint8_t home_fired, rom_chord;\n    static DreamFreezeGesture dream_feet;'),
('static __attribute__((noinline,minsize)) int panel_buttons(unsigned keys, uint32_t ticks)','''#include "dream_freeze_gesture.h"
#include "dream_tuner_gesture.h"
#if COMPUTE_M7
// Only a unique active instance of the known schema is eligible.
static FxInstance *dream_freeze_target(void)
{
    FxInstance *target=0;
    for(unsigned i=0;i<FX_SLOTS;++i) {
        FxInstance *inst=fx_live.slot[i];
        if(!(fx_live.enabled&(1u<<i)) || !inst ||
           fx_u32(inst->image+12)!=0x4257465Au || fx_u32(inst->image+16)!=1 ||
           inst->image[32]!=2) continue;
        if(target)return 0;
        target=inst;
    }
    return target;
}
static void dream_freeze_toggle(void)
{
    FxInstance *target=dream_freeze_target();
    if(!target){panel_notice("FREEZE unavailable");return;}
    unsigned hold=!fx_get(target,0);
    if(fx_edit_control(target,0,hold,0))panel_notice(adaptive_reason);
    else panel_notice(hold?"FREEZE ON":"FREEZE OFF");
}
#endif
static __attribute__((noinline,minsize)) int panel_buttons(unsigned keys, uint32_t ticks)'''),
('    static uint32_t home_release, key_since[6], push_since;','    static uint32_t home_release, key_since[6], push_since;\n    static DreamTunerGesture dream_tuner;'),
('    int chord=(keys & ROM_KEYS)==ROM_KEYS || rom_chord || (!tap_mode && (keys & FEET)==FEET);','    int chord=(keys & ROM_KEYS)==ROM_KEYS || rom_chord || (!tap_mode && (keys & FEET)==FEET) ||\n        (keys&(KEY_FX|KEY_AMP))==(KEY_FX|KEY_AMP) || dream_tuner.state;'),
('        foot.single=foot_chord=foot.long_press=rom_chord=0;','        foot.single=foot.long_press=rom_chord=0;\n        dream_feet.state=DREAM_FEET_DRAIN;\n        dream_tuner.state=(keys&(KEY_FX|KEY_AMP))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;'),
('    if ((keys & ROM_KEYS) == ROM_KEYS) {\n#if COMPUTE_M7\n        pending_tap=second_tap=0;','    if ((keys & ROM_KEYS) == ROM_KEYS) {\n        dream_feet.state=(keys&FEET)?DREAM_FEET_DRAIN:DREAM_FEET_IDLE;\n#if COMPUTE_M7\n        pending_tap=second_tap=0;\n        dream_tuner.state=(keys&(KEY_FX|KEY_AMP))?DREAM_TUNER_DRAIN:DREAM_TUNER_IDLE;'),
('    if (!tap_mode && foot.single==FOOT_DOWN && (raw & FEET)!=FEET && ticks-foot.at>=FOOT_HOLD_TICKS) {','''    unsigned tuner_event=dream_tuner_gesture(&dream_tuner,keys,KEY_FX|KEY_AMP,ticks,350000u*FM1_TICKS_PER_US);
    if(tuner_event!=DREAM_TUNER_NONE){
        pending_tap=second_tap=push_pending=mod_replace_preview=0;
        held|=KEY_FX|KEY_AMP;
        dream_feet.state=(keys&FEET)?DREAM_FEET_DRAIN:DREAM_FEET_IDLE;
        if(tuner_event==DREAM_TUNER_TOGGLE){
            if(page==TUNER)panel_home();else panel_open_tuner();
        }
        // Never allow either member of this chord to become a solo shortcut.
        return 0;
    }
    if (!tap_mode && foot.single==FOOT_DOWN && (raw & FEET)!=FEET && ticks-foot.at>=FOOT_HOLD_TICKS) {'''),
('    if (tap_mode) {\n        if (down & FOOT_DOWN) {','    if (tap_mode) {\n        dream_feet.state=(keys&FEET)?DREAM_FEET_DRAIN:DREAM_FEET_IDLE;\n        if (down & FOOT_DOWN) {'),
('    if ((keys & FEET) == FEET) {\n        if (!foot_chord) { feet_since = ticks; foot_chord = 1; }\n        if (foot_chord == 1 && ticks - feet_since >= 700000u * FM1_TICKS_PER_US) {\n            if (page == TUNER) panel_home(); else panel_open_tuner();\n            foot_chord = 2;\n        }\n        return 0;\n    }\n    if (foot_chord) {\n        if (!(keys & FEET)) foot_chord = 0;\n        up &= ~FEET;\n    }','''    unsigned dream_event=dream_freeze_gesture(&dream_feet,keys&FEET,FEET,ticks,
        350000u*FM1_TICKS_PER_US,(page==PLAY || page==CHAIN_VIEW) && (keys&~FEET)==0);
#if COMPUTE_M7
    if(dream_event==DREAM_FEET_TOGGLE)dream_freeze_toggle();
#else
    (void)dream_event;
#endif
    if(dream_event!=DREAM_FEET_NONE) {
        up &= ~FEET;
        down &= ~FEET;
        if(keys&FEET)return 0;
    }'''),
('    if (!foot_chord && (down & FEET)) {','    if (!dream_feet.state && (down & FEET)) {'),
('        panel_line(218, page == PLAY ? "PARA open  Feet tuner" : page == TUNER ? "Any switch: close" :','        panel_line(218, page == PLAY ? "PARA open  Feet freeze" : page == TUNER ? "Any switch: close" :')
])
patch('firmware/core/m7_panel.h',[
('    case TUNER_SERVICE: panel_open_tuner(); break;','    case TUNER_SERVICE: panel_home(); break;')
])
patch('firmware/hardware/m8_ui.h',[
('    const char *hint=adaptive_warning ? adaptive_reason : faults ? dma_fault_hint() : receipt ? receipt : live_preset_feet() ? "PRESET" : "SCENE";','''    FxInstance *freeze=dream_freeze_target();
    const char *freeze_notice=panel_fx_notice && fm1_ticks()-panel_notice_at<1800000u*FM1_TICKS_PER_US ? panel_fx_notice : 0;
    const char *hint=adaptive_warning ? adaptive_reason : faults ? dma_fault_hint() : receipt ? receipt :
        freeze_notice ? freeze_notice : freeze && fx_get(freeze,0) ? "FREEZE ON" : live_preset_feet() ? "PRESET" : "SCENE";'''),
('        if (!adaptive_warning && !faults && !receipt) {','        if (!adaptive_warning && !faults && !receipt && !freeze_notice && !(freeze && fx_get(freeze,0))) {')
])


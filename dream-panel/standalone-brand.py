#!/usr/bin/env python3
"""Apply Dream Synth OS release identity and repair inherited overlay integration."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def edit(path, old, new):
 p=root/path;s=p.read_text();assert s.count(old)==1,(path,old);p.write_text(s.replace(old,new,1))
edit('firmware/core/version.h','"0.9.6"','"0.9.6-dream.0.6.1"')
edit('firmware/core/version.h','#endif','#endif\n#define DREAM_VERSION "0.6.1-alpha"')
edit('firmware/core/compute.c','lcd_text(8, 3, "COMPUTE " COMPUTE_VERSION','lcd_text(8, 3, "DREAM SYNTH " DREAM_VERSION')
edit('firmware/hardware/m8_ui.h','line(1,COMPUTE_VERSION "  " BUILD_ID','line(1,DREAM_VERSION "  " BUILD_ID')
edit('firmware/hardware/m8_ui.h','{"v" COMPUTE_VERSION,','{"v" DREAM_VERSION,')
edit('firmware/core/m3_audio.h','#if COMPUTE_BLE\n__attribute__((noinline,aligned(32)))\n#endif\n#if COMPUTE_M7\n#include "dream_vintage_meter.h"','#if COMPUTE_M7\n#include "dream_vintage_meter.h"')
edit('firmware/core/m3_audio.h','#endif\nstatic void m3_slice(Master *m,','#endif\n#if COMPUTE_BLE\n__attribute__((noinline,aligned(32)))\n#endif\nstatic void m3_slice(Master *m,')
# Keep original credit visible but make About's heading the new product.
edit('firmware/hardware/m8_ui.h','''        lcd_win(0,15,240,36);
        for (unsigned y=0;y<36;++y) {
            for (unsigned x=0;x<39;++x) lcd_px(BLK);
            for (unsigned x=0;x<27;++x) {
                unsigned bit=logo_bits[(y/6)*LOGO_STRIDE+x/8] & (128u>>(x%8));
                for (unsigned i=0;i<6;++i) lcd_px(bit ? COMPUTE_YELLOW : BLK);
            }
            for (unsigned x=0;x<39;++x) lcd_px(BLK);
        }
        lcd_end();''','''        lcd_rect(0,15,240,36,BLK);
        ft_box(0,22,240,"DREAM SYNTH OS",&FT_MD,DREAM_LCD,BLK,1);''')

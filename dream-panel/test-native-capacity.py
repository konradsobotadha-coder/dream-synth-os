#!/usr/bin/env python3
"""Check aligned state and conservative full package footprint against linked firmware pools."""
from pathlib import Path
import re, struct, sys
root=Path(sys.argv[1])
mods=root/'build/modules/pedal-effects'
for profile in ('m12-unified','m12-modern'):
    text=(root/'build'/profile/'compute.map').read_text()
    def address(name):
        return int(re.search(r'^\s*(0x[0-9a-f]+)\s+'+name+r'\b',text,re.M).group(1),16)
    code=address('_llfx_end')-address('_llfx_banks')
    state=int(re.search(r'^\.fx_pool\s+0x[0-9a-f]+\s+(0x[0-9a-f]+)',text,re.M).group(1),16)
    for synth in ('bowed-pad','bowed-harmonic','velvet-reed','broken-glass','deep-resonance','vintage-poly'):
        files=[(mods/f'{m}.llfx').read_bytes() for m in (synth,'bowed-freeze','bowed-chorus','bowed-delay','bowed-reverb')]
        align=lambda n:(n+15)&~15
        required_code=sum(align(len(b)) for b in files)
        required_state=sum(align(struct.unpack_from('<H',b,26)[0]+65536*struct.unpack_from('<H',b,38)[0]) for b in files)
        assert required_code<=code and required_state<=state
        print(f'PASS {profile} {synth}: code {required_code}/{code} B; DSP state {required_state}/{state} B (static, not runtime admission)')

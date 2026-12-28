# Dream Synth alpha 0.4.2
Two original audio-driven synth modes: BOWED STRINGS and HARMONIC SYNTH. No
pitch tracker or lookahead. Five factory presets including BOWED SWELL PAD,
which is full wet synthesis with chorus, delay and reverb disabled.
Controls: FX mode/texture/overtone/even-odd balance; AMP attack/release/sustain/
legato; CAB output and input sensitivity/velvet attack; FILTER tone/sweep/
resonance; MOD/DLY/REV independently switchable. FILTER is an additional
logical VST page; native module exposes its 14 controls through the LLFX list.
No meters added.

Attack and release values are exponential envelope time constants; 2–1500 ms
attack, 20–2000 ms release. Sensitivity adjusts gate threshold, velvet attenuates
pick transients, balance weights even/odd components, legato prevents
articulation retrigger; retrigger OFF-legato acts on the entire input (not
individual strings). Sustain is input-following support, not a held oscillator.
It cannot generate a note after the guitar has fully stopped. Existing raw
attack/release mapping changed; older VST controls migrate, not old sound.

Delay is independently switchable, with mix/time 40–650 ms/feedback, stereo
wet taps from a bandwidth-limited quarter-rate delay line. No added latency in
the direct path. VST3 reports a conservative 45-second maximum stereo-effect tail. Native chain at 48 kHz: BOWED PAD or HARMONIC SYNTH → BOW CHORUS
→ BOW DELAY → BOW REVERB. Four active modules of five available. State totals
36572 bytes bowed or 36188 bytes harmonic, excludes code and firmware. Actual
SRAM/CPU admission and analog loopback latency unmeasured.

VST JSON DreamSynth-5 has 27 values. Existing VST formats DreamBowed-3 and
DreamSynth-4 migrate controls with delay off and new defaults. Transfer uses
bowed_bridge.py and four matching native micro-record templates; 14 synth
controls, four each chorus/delay/reverb. The updated synth native schema
requires newly exported templates, old 9-control micro presets are rejected
rather than silently misinterpreted. Converter does not flash, save scenes,
or install firmware. The original DREAM SYNTH module is unchanged.

Host tests: harmonic analysis, envelope timing/retrigger, quiet sensitivity,
balance endpoints, velvet, delay echo/BYPASS, 8/16-sample native PCM parity,
four sample rates up to 192k with random parameter changes and ASan/UBSan,
preset round-trip, actual extracted VST3 host load/editor/processing/state.
Hardware acceptance and subjective tone remain open. No user audio in repo.

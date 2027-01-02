# Dream Synth 0.9.2 Beta — shared synthesis

The active product has six synth models, 31 shared controls, four stages (SYN/MOD/DLY/REV), nine native modules and thirteen presets. Freeze was retired; legacy DreamSynth formats are normalized on import. The shared preset format is DreamSynth-8. Direct USB synchronization is integrated into the plugins. See PROJECT-SPEC.md at the repository root.

---

Historical development notes below describe retired features and are not current product instructions.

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

## Alpha 0.5.0 — Bowed Studio candidate

Adds adaptive rearticulation for long swells, Low Focus, Harmonic Shape,
four original body-formant models (Strings, Glass, Reed, Velvet), Vintage
Chorus and stereo Freeze. Four additional factory sounds bring the desktop
total to nine. The shared core remains sample-by-sample, with zero reported
lookahead. These are instrument-inspired DSP models, not measured VG8 models.

DreamSynth-6 adds six controls (33 total), retaining the first 27 coordinates.
The offline bridge reads DreamBowed-3 and DreamSynth-4/5-era bowed presets and accepts legacy
native records on import; export requires matching new templates. Freeze
may be omitted only when disabled at its default mix. The bridge does not
write to a connected device. The native synth packs 17 controls in the
existing 16-byte snapshot; no old bit coordinate changed.

At 48 kHz the Bowed + chorus + delay + reverb state is 36,752 bytes;
optional Freeze is 46,132 bytes, total 82,884 bytes of DSP state. The estimate
excludes code, stacks, other modules, loader and scheduling. It is not a
hardware CPU/DMA admission result. Both compression and release behaviour
must be evaluated on the target device before a flashable release.

Host C tests exercise all nine presets, low F#0 with long attack and both
legato modes, packet/block parity, body response, Freeze, chorus, sample
rates 44.1–192 kHz and parameter automation with ASan/UBSan. These are not
pluginval, auval, a native Jieli build or physical pedal tests.

# BOWED alpha 0.4 — development branch
A new original, input-driven bowed-like DSP, not a reconstruction of Roland HRM.
Both VST3 and three COMPUTE LLFX modules share exactly the same C signal-processing
headers. 48 kHz native path: BOWED PAD (PIT) → BOW CHORUS (MOD) → BOW REVERB (REV).
Separate modules retain the option to disable/omit chorus or reverb; delay is not
implemented. Existing DREAM SYNTH LLFX module and its preset format are unchanged.
VST sessions with older format migrate control values, not the former sound.

Native state: 648 + 4644 + 15436 = 20728 bytes; excludes code, host overhead,
other modules and firmware. No explicit bulk lookahead or synthesis latency.
Intentional wet delay and attack envelope are not host buffering. 64 frames at
48 kHz = 1.333 ms; hardware round-trip latency and scheduling not measured.
No firmware installer produced by this branch. Native modules are experimental.
Never flash these artifacts as firmware. A stock-to-Dream installer requires
separate recovery, hardware revision, SRAM, CPU and flash qualification.

New VST preset: DreamBowed-3, module 42575044, 17 ordered values. The native
bridge script bowed_bridge.py transfers values to/from three LLFX-Micro-1
records using exact templates for pad/chorus/reverb. Do not invent schema hashes.
The JSON bundle is not a full native pedal preset/scene or a directly flashable
file. The chain must be installed/configured separately. Fixtures test the
roundtrip only; actual device and native module metadata must be verified.

Host tests: identical PCM for LLFX callbacks 8/16 frames, float/PCM parity,
independent FX bypass, stereo decorrelation, finite/bounded signal, 17 control
mapping and bridge. Actual BlackBox CPU time, scheduled DMA, memory headroom,
physical device validation, subjective tone acceptance remain open. No user
audio/reference recordings included. Native and VST builds are CI candidates.

# Dream Synth OS

Experimental, guitar-driven audio synthesizer for VST3 (macOS and Windows) and an LLFX overlay for M-VAVE BlackBox running [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox).

**Alpha 0.3 — desktop; LLFX engine 0.2.** This is original DSP based on waveshaping, envelope and dynamic filtering, without MIDI tracking. The three factory presets are starting points, not verified recreations of recorded sounds.

## Build
[Windows and macOS instructions](desktop/glassynth/README-VST3.md). [GitHub Actions](../../actions) builds desktop plugins and checks the panel model. The same DSP source is shared by the desktop and LLFX adapter. The native pedal build requires the separate COMPUTE repository and its pinned toolchain; [integration instructions](desktop/glassynth/README.md).

The firmware is not a ready-to-flash image. Do not install unverified firmware. Chorus, delay and reverb are not implemented in the desktop alpha.

License: GPL-3.0-only. COMPUTE SDK header retained under its upstream license. No recordings or third-party music are distributed here.

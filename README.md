# Dream Synth OS

Open-source, guitar-driven audio synthesizer for **VST3 (macOS and Windows)** and an experimental LLFX overlay for M-VAVE BlackBox running [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox).

**Desktop alpha 0.3 / LLFX engine 0.2.** Mono/stereo audio effect, no MIDI tracking or independent oscillators. The original shared DSP uses harmonic waveshaping, envelope response and dynamic filtering. Three factory presets are starting points, not verified reproductions of recorded sounds.

## Status and downloads

- [GitHub Actions](https://github.com/konradsobotadha-coder/dream-synth-os/actions) — build status and downloadable VST3 artifacts (Windows x64 and macOS Universal, when successful).
- [VST3 build and usage instructions](desktop/glassynth/README-VST3.md).
- [COMPUTE integration instructions](desktop/glassynth/README.md).
- The Windows alpha 0.3 CI build succeeded. Native DAW testing and physical pedal qualification are still outstanding. Do not treat CI artifacts as a signed production release.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md), our [project conduct guidelines](CODE_OF_CONDUCT.md) and [security reporting instructions](SECURITY.md). We welcome bug reports, reproducible tests, UI improvements, guitar-specific DSP research, and BlackBox hardware compatibility work. Please do not upload commercial recordings or any audio you are not authorized to redistribute.

## Architecture

- `modules/pedal-effects/glassynth-core.h`: shared DSP
- `modules/pedal-effects/glassynth.c`: native LLFX adapter
- `desktop/glassynth/`: JUCE VST3, panel model, tests and preset bridge
- `.github/workflows/`: automated builds

The native pedal build requires the separate COMPUTE repository and its pinned toolchain. This repository does **not** contain a ready-to-flash firmware image. Chorus, delay and reverb are not implemented in the desktop alpha.

## License and credits

The Dream Synth OS source is licensed under [GPL-3.0-only](LICENSE). You may use, study, modify and redistribute it in accordance with the license, including its source obligations for redistribution. See [NOTICE.md](NOTICE.md) for upstream dependencies and scope. No recordings or third-party music are distributed here. This independent project is not an official product of COMPUTE, Roland or M-VAVE.

## Alpha 0.5.1 — Retro LCD Edition
The desktop editor uses the shared yellow-green pixel wordmark, seven physical-layout navigation keys, dedicated Filter/Body/Hold tabs, direct articulation/shape/body controls, a parameter envelope illustration, and a Freeze toggle. JSON preset interchange and all DSP parameter IDs remain unchanged. Direct one-click USB sync is not implemented (SYNC is disabled). The BlackBox overlay retains the original case and controls and adds the branded boot animation. Firmware CI produces engineering diagnostics and source, not a verified stock-flash installer. The native macOS AU build is on CircleCI and the Windows VST3 build uses GitHub Actions.

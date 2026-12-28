# Dream Synth OS

Open-source, guitar-driven audio synthesizer for **VST3 (macOS and Windows)** and **M-VAVE BlackBox**.

## Firmware vision

Dream Synth OS is being developed as an independent firmware and software ecosystem for BlackBox, with its own interface, integrated guitar-synthesis engine, factory presets, and a dedicated installer. It builds on the open-source [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox) codebase and its hardware support, with full GPL attribution. COMPUTE is the technical foundation, not a separate prerequisite intended for the final user workflow. The goal is direct installation from supported stock firmware with the Dream Synth OS installer and preset interoperability with the VST3. This standalone firmware and installer are **in development**, not yet ready for installation. Current pedal prototypes use LLFX modules and engineering firmware builds for validation.

**This main-branch snapshot: desktop alpha 0.3 / LLFX engine 0.2.** Mono/stereo audio effect, no MIDI tracking or independent oscillators. The original shared DSP uses harmonic waveshaping, envelope response and dynamic filtering. Three factory presets are starting points, not verified reproductions of recorded sounds.

## Status and downloads

- [GitHub Actions](https://github.com/konradsobotadha-coder/dream-synth-os/actions) — build status and downloadable VST3 artifacts (Windows x64 and native macOS Apple Silicon (arm64), when successful; Intel Mac builds are no longer targeted).
- [VST3 build and usage instructions](desktop/glassynth/README-VST3.md).
- [COMPUTE integration instructions](desktop/glassynth/README.md).
- The Windows alpha 0.3 CI build succeeded. For the newer Vintage Digital alpha, see the [0.4.3 development branch](https://github.com/konradsobotadha-coder/dream-synth-os/tree/vintage-alpha-0.4.3). The standalone installer and physical pedal qualification are still outstanding. Do not treat CI artifacts as a signed production release.

## Contribute

Start with [CONTRIBUTING.md](CONTRIBUTING.md), our [project conduct guidelines](CODE_OF_CONDUCT.md) and [security reporting instructions](SECURITY.md). We welcome bug reports, reproducible tests, UI improvements, guitar-specific DSP research, and BlackBox hardware compatibility work. Please do not upload commercial recordings or any audio you are not authorized to redistribute.

## Architecture

- `modules/pedal-effects/glassynth-core.h`: shared DSP
- `modules/pedal-effects/glassynth.c`: native LLFX adapter
- `desktop/glassynth/`: JUCE VST3, panel model, tests and preset bridge
- `.github/workflows/`: automated builds

The current experimental native build uses pinned COMPUTE source and its toolchain. This is a development arrangement, not the target installation experience. This repository does **not** yet contain a ready-to-flash Dream Synth OS installer. The eventual standalone firmware must be validated on supported BlackBox revisions before release. Chorus, delay and reverb are not implemented in this main-branch desktop snapshot; newer development branches include those effects.

## License and credits

The Dream Synth OS source is licensed under [GPL-3.0-only](LICENSE). You may use, study, modify and redistribute it in accordance with the license, including its source obligations for redistribution. See [NOTICE.md](NOTICE.md) for upstream dependencies and scope. No recordings or third-party music are distributed here. This independent project is not an official product of COMPUTE, Roland or M-VAVE.

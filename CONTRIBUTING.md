# Contributing to Dream Synth OS

Welcome! The goal is a playable guitar-driven synthesizer with a common audio core on Windows VST3, macOS AU and BlackBox. The project is experimental.

## Getting started

1. Fork the repository, clone your fork and create a feature branch.
2. Follow [VST3 build instructions](desktop/glassynth/README-VST3.md). For native LLFX integration use the pinned COMPUTE source described in the [integration notes](desktop/glassynth/README.md).
3. Make a focused change and include a reproducible test or clear verification steps.
4. Open a pull request describing the purpose, changes and results. Do not include generated build folders or unrelated changes.

## Local checks

With Python, a C/C++ toolchain and a shell:

```sh
python3 desktop/glassynth/generate.py --check
cc -std=c11 -O2 -Wall -Wextra -Werror -I sdk/llfx desktop/glassynth/test.c modules/pedal-effects/glassynth.c -lm -o dream-test
./dream-test
c++ -std=c++17 -Wall -Wextra -Werror desktop/glassynth/test-panel.cpp -o dream-panel-test
./dream-panel-test
```

GitHub Actions additionally builds Windows x64 VST3 and macOS Apple Silicon AU. A green build does not prove DAW or physical hardware compatibility.

## DSP and compatibility

- Preserve the module ID, existing VST3 parameter IDs, LLFX parameter coordinates and shared preset schema.
- For a sound-changing patch, supply before/after measurements using the same input and sample rate. Label subjective listening observations separately.
- Exercise mono, stereo, silence, automation, and 44.1/48/96 kHz on a host. Do not allocate memory or perform file/network I/O on the real-time audio thread.
- Report the BlackBox revision, COMPUTE version and measured CPU/DMA behavior for native claims. Do not recommend installing experimental firmware without a tested recovery plan.
- A preset schema hash must come from verified native data; do not guess it.

## Issues and audio examples

Use the issue templates. Give plugin version, platform, DAW, sample rate, buffer size, reproduction steps and expected/observed behavior. Remove credentials, private paths, personal data and commercial audio. If an example is needed, use your own DI recording or an original test signal with explicit permission for redistribution.

## Contribution license

Only submit material you have the right to contribute under this project's GPL-3.0-only license. Preserve relevant notices for upstream work and identify third-party dependencies. No separate contributor agreement is introduced by this guide.

Follow [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) and report security issues according to [SECURITY.md](SECURITY.md).

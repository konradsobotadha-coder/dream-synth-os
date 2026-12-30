# Dream Synth OS

**An independent, open-source guitar synthesizer firmware for the M-VAVE BlackBox, with a matching desktop plugin ecosystem.**

Developed as Dream Synth OS / Saturday Audio Solutions (SAS).

Dream Synth OS is designed to turn the BlackBox into a real-time, guitar-driven synthesizer and sound-design instrument. Rather than using the pedal as a traditional amplifier and cabinet simulator, it processes the direct guitar signal to create expressive harmonic textures, bowed sounds, resonant tones, evolving pads and vintage-inspired electronic sounds. The aim is to preserve the player's articulation and dynamics without converting the guitar into MIDI notes.

The firmware is derived from the open-source COMPUTE platform, but Dream Synth OS is a separate system with its own interface, synthesis engines, preset library and USB installer. **COMPUTE does not need to be installed first.**

## Current development — 0.7.0-alpha · Retro LCD

| Component | Status |
| --- | --- |
| Standalone BlackBox firmware (Legacy and Modern hardware) | Native builds and package verification passed |
| Dedicated USB installer | Built; offline installation, interrupted-update resumption and factory-library tests passed |
| Six guitar-driven synthesis models | Implemented; host DSP regression and native/desktop parity tests passed |
| Retro LCD user interface and tuner | Implemented; physical device verification pending |
| DSP resource management | 90% maximum admission budget in fixed and adaptive modes; physical load measurement pending |
| Factory presets and USB preset transfer | 11 modules, 16 factory presets; verified offline |
| Windows x64 VST3 and macOS Apple Silicon AUv2 | Updated source; native plugin compilation and host validation pending |
| Physical firmware installation, stock restoration and live-audio qualification | Pending hardware testing |

**The active development branch is [alpha-0.7.0](https://github.com/konradsobotadha-coder/dream-synth-os/tree/alpha-0.7.0).** The main branch contains an earlier source snapshot; the current firmware, installer integration and desktop plugin sources are in the development branch.

[Successful native firmware CI build](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52759104362) · [Experimental installer artifact](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52759104362/artifacts/18245240582) · [Desktop plugin CI](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52757804906)

### Performance goals

- Low-latency, responsive processing with a target of **1.4 ms or less end to end**.
- A maximum 90% DSP admission budget, leaving 10% headroom for workload variation.
- Nominal clock speed, 8/16-sample audio blocks and no speculative block reduction during playing.
- Stability and uninterrupted performance take priority over maximum DSP utilization.

The target latency and DSP ceiling are engineering goals/policy, not measurements from a physical BlackBox. This alpha has not yet been qualified for live performance.

## The synthesis engine

The current architecture uses a single causal audio-processing path, guitar DI input, shared DSP parameters and independently controllable effects. It does not depend on pitch-to-MIDI conversion or lookahead synthesis buffering.

| Engine | Sound |
| --- | --- |
| Bowed Strings | Expressive, bowed string textures and swells |
| Harmonic Synth | Harmonic waveshaping and dynamic synthesis |
| Velvet Reed | Warm, soft analog-style character |
| Broken Glass | Grainy, irregular and expressive textures |
| Deep Resonance | Deep resonant tones and sustained textures |
| Vintage Poly | Retro, layered harmonic character |

The Dream signal path consists of **SYN → FRZ → MOD → DLY → REV** (synthesis, freeze, modulation, delay and reverb). Amp and cabinet processing are not part of this signal path.

The Retro LCD interface shows the current preset and actual module enable states rather than a performance-scene grid. Device menus are in English. Hold FX to select the synth engine; MOD + DLY opens preset management; FX + AMP opens the tuner; both footswitches control Freeze.

## Desktop integration

Dream Synth OS is being developed as a single ecosystem for hardware and software:

- **Windows:** VST3 (x64).
- **macOS:** Audio Unit v2 (Apple Silicon arm64); no macOS VST3 build is targeted.
- Shared DSP, six synthesis models, 33-value preset format and retro-inspired interface.
- Create, edit and save presets in the plugin, then export Dream JSON for import into a selected BlackBox slot using the USB editor.
- Preset transfer requires explicit confirmation in the editor; the DAW plugin does not write directly to the pedal.

The updated desktop source is available in the development branch. A successful native plugin build and host validation are required before distributing ready-to-load plugin binaries.

## What Dream Synth OS is built on

| Technology / project | Role |
| --- | --- |
| [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox/tree/23885f19286eef30035b66c9f0d6328b8d5dde8d) | Pinned GPL-3.0-only embedded platform, BlackBox hardware integration, real-time audio/DMA, storage, USB/OTA/recovery and LLFX SDK ABI 1.6. Original hardware protocol identities are retained for compatibility. |
| [VG-8 research project](https://github.com/1red-ryu/vg-8) | GPLv3 reference used for the Dream Hybrid converter-bend technique. The new guitar DI voicings and DSP are original; no Roland ROMs, proprietary firmware or factory patches are included. |
| [JUCE](https://github.com/juce-framework/JUCE/tree/8.0.18-security) | Pinned desktop audio-plugin framework for VST3 and AUv2, audio hosting and interface. |
| JieLi pi32v2 toolchain | Hash-pinned native compiler and linker for BlackBox firmware. Obtained separately. |
| LLFX SDK | Native effect-module interface shared with the underlying hardware platform. |
| Optimist BLE and upstream third-party components | Bluetooth and hardware-related functionality with original file-specific licences. |
| C/C++, CMake, Python 3, Node.js and browser JavaScript | DSP, firmware, desktop builds, factory/preset tooling, offline USB installer and automated testing. |
| [Silkscreen](https://github.com/google/fonts/tree/main/ofl/silkscreen) | Retro LCD visual identity; SIL Open Font License. |

The modified native source files are preserved in the development branch. Unchanged upstream and third-party components are retrieved from their pinned original repositories. See [dependency notices](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/NOTICE.md) and [upstream native notices](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/blackbox/native/NOTICE.md) for attribution and file-specific licenses.

## Experimental installation

The current 0.7.0-alpha installer is built for both supported BlackBox hardware profiles. It is intended for controlled testing on recoverable hardware, not production use.

1. Download the [successful firmware CI artifact](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52759104362).
2. Extract the complete archive, run the macOS or Windows launcher and use Chrome or Edge (Python 3 required).
3. Connect the BlackBox by USB and create a verified complete backup before any flash write.
4. Let the installer select the hardware profile. Keep the backup separately and do not interrupt USB or power during installation.

A fresh stock installation seeds 11 modules and 16 presets. Existing LIB6 installations retain user content; the four new DSP modules and updated Bowed Pad/Harmonic Synth modules must be installed explicitly in the USB editor before using the new engines. The installer retains the earlier experimental 0.6.2 fallback. Real-device installation and stock recovery have not yet been qualified.

## Documentation and development

- [Current development branch](https://github.com/konradsobotadha-coder/dream-synth-os/tree/alpha-0.7.0)
- [BlackBox firmware, build and installer documentation](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/blackbox/README.md)
- [Project specification](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/PROJECT-SPEC.md)
- [Desktop 0.7.0 notes](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/desktop/glassynth/README-070.md)
- [Change log](https://github.com/konradsobotadha-coder/dream-synth-os/blob/alpha-0.7.0/CHANGELOG.md)
- [Local test evidence](https://github.com/konradsobotadha-coder/dream-synth-os/tree/alpha-0.7.0/blackbox/verification)
- [GitHub Actions](https://github.com/konradsobotadha-coder/dream-synth-os/actions)

Contributions are welcome: reproducible bug reports, hardware testing, guitar-specific DSP research, interface improvements and compatibility work. Please see [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) and [SECURITY.md](SECURITY.md).

## License and credits

Original Dream Synth OS source is licensed under [GPL-3.0-only](LICENSE); upstream and third-party files retain their applicable licences. Dream Synth OS is independent and is not affiliated with M-VAVE, Roland, JUCE or the COMPUTE maintainers. No commercial recordings or proprietary factory patch data are included in Dream Synth OS.

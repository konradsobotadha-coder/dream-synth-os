# Dream Synth OS — 0.9.0 Beta 1
**One instrument. Hardware and software.**  
Dream Synth OS / Saturday Audio Solutions (SAS) is an original guitar-driven synthesizer for M-VAVE BlackBox, with matching Windows VST3 and macOS Audio Unit plugins. It installs directly on BlackBox from stock through an independent firmware installer. The guitar DI itself supplies phase and articulation; the project does not convert playing into MIDI notes or include amplifier/cabinet processing in the Dream chain.

**Independent firmware:** COMPUTE does not need to be installed first. The standalone installer supports the Legacy and Modern BlackBox hardware profiles. Menus are in English.

## Philosophy
BlackBox is the design constraint, not a cut-down version of the plugin. The same six synthesis models, 33 controls, five processing stages and Dream presets are available on hardware and desktop. No exclusive Studio Mode, extra sonics, lossy conversion or companion program for preset synchronization. Larger-screen controls and bank/file organization are editing conveniences. Sound creation prioritizes expression, organic harmonic character, low latency and predictable stage behaviour.

The six original models are Bowed Strings, Harmonic Synth, Velvet Reed, Broken Glass, Deep Resonance and Vintage Poly. SYN / FRZ / MOD / DLY / REV form the serial Dream chain. Adaptive dynamics, transient suppression, sustain and harmonic/body shaping are accessible via the existing shared sensitivity, Velvet, sustain, texture, balance, focus and shape controls. Beta adds controlled drift and wet-only tape character to the existing VINTAGE chorus switch, without new parameters or direct-path delay.

## Beta 1 — feature freeze
- Retro LCD and English hardware menus. HOME shows current preset and real module states. Hold FX: engine choice; MOD+DLY: presets; FX+AMP: tuner; both footswitches: Freeze; HOME+FX: recovery.
- 90% maximum adaptive DSP admission budget, nominal clock and no speculative dual-engine crossfade. **Target <=1.4 ms end-to-end is unmeasured**; static RAM/code checks are not runtime DSP measurements.
- Shared factory kit: ten modules and thirteen corresponding Dream presets. Old stock/legacy presets are not newly seeded as unsupported Dream sounds. Existing user libraries are preserved on migration.
- Direct USB-MIDI read/write, bank selection, bank backup, restore to a **new bank only**, explicit confirmation and verified read-back.
- Coherent desktop bulk preset snapshot; fade old engine using old settings, switch once and fade in the new state. No locks, USB or message-thread I/O in the audio callback.
- VST3 Windows x64; AUv2 macOS Apple Silicon only. No desktop-only synthesis feature or macOS VST3.

## Beta status
This is a **controlled beta candidate**, not a production or live-performance qualification. Both native firmware profiles are built locally and structurally verified; software tests cover factory parity, offline installation and recovery, codec and protocol regressions. Real USB, hardware switching, sustained DSP load and actual latency need user/bench testing. Windows x64 VST3 and macOS arm64 AUv2 have passed native compilation, host loading and pluginval 1.0.4 strictness level 5. The AU also passed Apple auval on CircleCI. The approved macOS build is ad-hoc signed, not Apple-notarized. See [Windows CI](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52980020104) and [macOS CircleCI #46](https://app.circleci.com/pipelines/github/konradsobotadha-coder/dream-synth-os/46/workflows/e9190e6b-e8a9-42cd-ad0e-19aa7c51e4de/jobs/22). The validated source revision is [e5b33b4](https://github.com/konradsobotadha-coder/dream-synth-os/commit/e5b33b4f8d425aa9795f83b898882d47af17ddfa). See [BETA-TESTING.md](BETA-TESTING.md) and [PROJECT-SPEC.md](PROJECT-SPEC.md).

## Downloads — 0.9.0 Beta 1

**Controlled beta — not production or stage-qualified.** Back up stock BlackBox firmware before installing.

| Platform | Download | Instructions and source |
| --- | --- | --- |
| M-VAVE BlackBox Legacy / Modern | [**Download firmware + USB installer**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-OS-0.9.0-beta.1-BlackBox-Installer.zip) | [Firmware guide](blackbox/README.md) |
| Windows x64 | [**Download VST3**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-0.9.0-beta.1-Windows-x64.vst3.zip) | [VST3 guide](desktop/glassynth/README-VST3.md) |
| macOS Apple Silicon | [**Download AU**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-0.9.0-beta.1-macOS-arm64-AU.zip) | [AU guide](desktop/glassynth/README-AU.md) |
| Complete tester package | [**Download all components**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-OS-0.9.0-beta.1-UI-Approved-Full-Tester-Package.zip) | [Tester guide](BETA-TESTING.md) |

[Current beta release](https://github.com/konradsobotadha-coder/dream-synth-os/releases/tag/v0.9.0-beta.1) · [Report a bug](https://github.com/konradsobotadha-coder/dream-synth-os/issues)

## Public source

Both plugin formats use the **same public JUCE source directory**. JUCE generates platform-specific wrappers. See [Plugin.cpp](desktop/glassynth/Plugin.cpp), [CMakeLists.txt](desktop/glassynth/CMakeLists.txt), [desktop source overview](desktop/glassynth/README.md) and [BlackBox source](blackbox/README.md). Historical alpha builds are not recommended for download.

## Builds and testing

| Target | Beta 1 status |
| --- | --- |
| BlackBox Legacy / Modern | Native builds and offline package verification passed; physical qualification remains open |
| Windows x64 VST3 | Native host and pluginval 5 passed |
| macOS Apple Silicon AUv2 | auval, native JUCE host and pluginval 5 passed |
| Preset and bank synchronization | Offline protocol, codec and parity tests passed; real USB testing remains open |

Use the beta for controlled testing, not as a live-performance qualification. Report reproducible failures using [GitHub Issues](https://github.com/konradsobotadha-coder/dream-synth-os/issues). See [tester guide](BETA-TESTING.md), [AU CI documentation](desktop/glassynth/README-CIRCLECI-AU.md) and [preset sync documentation](desktop/glassynth/README-SYNC.md).

## Installation and synchronization
1. Download the matching standalone installer, unzip completely, launch with Python 3 and Chrome/Edge. Save verified full stock NOR backup before writing, and never disconnect during flash.
2. Fresh stock installation seeds the Dream bank. A LIB6 update preserves user content; use the installer editor once to update BOW CHORUS to v5, hybrid v2 and any mismatched Dream modules. This is separate from ongoing sync.
3. Close the installer/editor, open beta AU/VST3, select the BlackBox USB MIDI IN/OUT ports and REFRESH DEVICE. Choose slot and READ TO PLUGIN, or SEND TO DEVICE + CONFIRM SEND.
4. Choose bank and OPEN BANK + CONFIRM to switch without discarding dirty hardware edits. BACKUP saves a Dream bank archive. RESTORE + CONFIRM creates a new bank, not an overwrite; it verifies the restored bytes without activating the bank. Use existing saved slots for A/B comparisons. No automatic transfers during playing.
5. The plugin checks beta firmware version, ABI, exact referenced module bytes and bank revision. If ports are held by a DAW or sandbox, release the ports first. Legacy/third-party chains and global hardware state are not transferable as Dream presets; preserve them with the installer backup.

## Foundations and source
- [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox/tree/23885f19286eef30035b66c9f0d6328b8d5dde8d): pinned GPL-3.0-only hardware, real-time DMA, USB, storage, OTA/recovery and LLFX ABI 1.6. Original hardware protocol IDs are retained for compatibility; the product is independent Dream Synth OS.
- [VG-8 research](https://github.com/1red-ryu/vg-8): GPLv3 reference for analog input conditioning / converter bend. New musical algorithms and voicings are original. No Roland ROM, proprietary firmware, patches or commercial recordings are included.
- [JUCE](https://github.com/juce-framework/JUCE/tree/8.0.18-security): pinned plugin framework. Hash-pinned JieLi native compiler, CMake, C/C++, Python/Node for builds and validation. Retro LCD uses Silkscreen (SIL OFL); see NOTICE and LICENSE.
- Source: [BlackBox](blackbox/README.md) · [Preset sync](desktop/glassynth/README-SYNC.md) · [Change log](CHANGELOG.md) · [CI](https://github.com/konradsobotadha-coder/dream-synth-os/actions).

See [dependency notices](NOTICE.md) and [upstream native notices](blackbox/native/NOTICE.md) for attribution and file-specific licenses.

## Contributions and license

Contributions are welcome: reproducible bug reports, hardware testing, guitar-specific DSP research, interface improvements and compatibility work. See [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) and [SECURITY.md](SECURITY.md).

Original Dream Synth OS source is licensed under [GPL-3.0-only](LICENSE); upstream and third-party files retain their applicable licenses. Dream Synth OS is independently developed and is not affiliated with M-VAVE, Roland, JUCE, or upstream authors.

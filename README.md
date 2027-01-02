# Dream Synth OS — 0.9.2 Beta
**One instrument. Hardware and software.**  
Dream Synth OS / Saturday Audio Solutions (SAS) is an original guitar-driven synthesizer for M-VAVE BlackBox, with matching Windows VST3 and macOS Audio Unit plugins. It installs directly on BlackBox from stock through an independent firmware installer. The guitar DI itself supplies phase and articulation; the project does not convert playing into MIDI notes or include amplifier/cabinet processing in the Dream chain.

**Independent firmware:** the standalone installer supports the Legacy and Modern BlackBox hardware profiles directly from stock; no other firmware is required first. Menus are in English.

## Philosophy
BlackBox is the design constraint, not a cut-down version of the plugin. The same six synthesis models, 31 controls, four processing stages and Dream presets are available on hardware and desktop. No exclusive Studio Mode, extra sonics, lossy conversion or companion program for preset synchronization. Larger-screen controls and bank/file organization are editing conveniences. Sound creation prioritizes expression, organic harmonic character, low latency and predictable stage behaviour.

The six original models are Bowed Strings, Harmonic Synth, Velvet Reed, Broken Glass, Deep Resonance and Vintage Poly. SYN / MOD / DLY / REV form the serial Dream chain. Adaptive dynamics, transient suppression, sustain and harmonic/body shaping are accessible via the existing shared sensitivity, Velvet, sustain, texture, balance, focus and shape controls. Beta adds controlled drift and wet-only tape character to the existing VINTAGE chorus switch, without new parameters or direct-path delay.

## Beta 0.9.2 — stability and usability
- Retro LCD and English hardware menus. HOME shows current preset and real module states. Footswitches only: left previous preset, right next preset (one step on release), hold both for 350 ms to toggle tuner. All other functions are available via PARA or panel buttons. MOD+DLY manages presets. Freeze is removed.
- 80% normal DSP target, 90% maximum adaptive admission budget, nominal clock and no speculative dual-engine crossfade. **Approximately 3 ms or less end-to-end is a target, not a physical measurement**; reliability is the priority.
- Shared factory kit: nine modules and thirteen corresponding Dream presets. Old stock/legacy presets are not newly seeded as unsupported Dream sounds. Existing user libraries are preserved on migration.
- Direct USB-MIDI read/write, bank selection, bank backup, restore to a **new bank only**, explicit confirmation and verified read-back.
- Coherent desktop bulk preset snapshot; fade old engine using old settings, switch once and fade in the new state. No locks, USB or message-thread I/O in the audio callback.
- VST3 Windows x64; AUv2 macOS Apple Silicon only. No desktop-only synthesis feature or macOS VST3.

## Beta status
This is a **controlled beta**, not a production or live-performance qualification. Both native profiles passed package, factory, installation and recovery checks. Windows x64 VST3 and macOS arm64 AUv2 passed native compilation, host loading and pluginval 1.0.4 strictness level 5. The AU also passed Apple auval on CircleCI. The approved macOS build is ad-hoc signed, not Apple-notarized. The project owner reports that 0.9.2 Beta is now working on the BlackBox in actual use. This is positive field feedback, not a measured latency result or exhaustive qualification of both hardware revisions, all DAWs or long-duration DSP/USB stress. Formal USB, sustained load and latency measurements remain open.

| Target | Verified result |
| --- | --- |
| BlackBox Legacy / Modern | [Firmware CI PASS](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/53236470061) |
| Native DSP LLFX | [Native CI PASS](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/53236882348) |
| Windows x64 VST3 | [CTest, host smoke and pluginval PASS](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/53237480309) |
| macOS arm64 AUv2 | [auval, JUCE host and pluginval PASS](https://app.circleci.com/workflow/325104ee-5b91-41cb-97b6-04a59a5b3443/job/4672b674-e844-43b1-b833-3131089ec018) |

Validated plugin source: [68424d2](https://github.com/konradsobotadha-coder/dream-synth-os/commit/68424d2acee6216916831a36e670f5890c443825); firmware was validated at 6c26c12, with identical production code. See [BETA-TESTING.md](BETA-TESTING.md), [PROJECT-SPEC.md](PROJECT-SPEC.md) and [Polish quick-start guide](USER-GUIDE-PL.md).

## Downloads — 0.9.2 Beta
**Controlled beta — not production or stage-qualified.** Back up stock firmware before installing.

| Platform | Download | Instructions |
| --- | --- | --- |
| M-VAVE BlackBox Legacy / Modern | [**Download firmware + USB installer**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.2-beta/Dream-Synth-OS-0.9.2-beta-BlackBox-Installer.zip) | [Firmware guide](blackbox/README.md) |
| Windows x64 | [**Download VST3**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.2-beta/Dream-Synth-0.9.2-beta-Windows-x64.vst3.zip) | [VST3 guide](desktop/glassynth/README-VST3.md) |
| macOS Apple Silicon | [**Download AU**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.2-beta/Dream-Synth-0.9.2-beta-macOS-arm64-AU.zip) | [AU guide](desktop/glassynth/README-AU.md) |

[SHA-256 checksums](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.2-beta/SHA256SUMS.txt) · [Current beta release](https://github.com/konradsobotadha-coder/dream-synth-os/releases/tag/v0.9.2-beta) · [Report a bug](https://github.com/konradsobotadha-coder/dream-synth-os/issues)

The release archives contain only the validated CI binaries; the empty installer .nojekyll dotfile omitted by the CI artifact uploader was restored according to its original manifest and all firmware file checksums passed.

## Public source
Both plugin formats use the **same public JUCE source directory**. JUCE generates platform-specific wrappers. See [Plugin.cpp](desktop/glassynth/Plugin.cpp), [CMakeLists.txt](desktop/glassynth/CMakeLists.txt), [desktop source overview](desktop/glassynth/README.md) and [BlackBox source](blackbox/README.md). Historical alpha builds are not recommended for download.

## Installation and synchronization
1. Download the matching standalone installer, unzip completely, launch with Python 3 and Chrome/Edge. Save verified full stock NOR backup before writing, and never disconnect during flash.
2. Fresh installation seeds and verifies the DEFAULT bank and recalls the first factory preset. Ordinary updates preserve user content. Use Restore factory presets in the installer to recover an empty bank without reflashing. No separate editor is required for factory setup.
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


# Dream Synth OS — 0.7.1-alpha · Retro LCD

**Independent guitar-driven synthesizer firmware for M-VAVE BlackBox, with matching Windows VST3 and macOS Audio Unit plugins.** Developed as Dream Synth OS / Saturday Audio Solutions (SAS). Experimental alpha, not yet qualified for performance or production use.

Dream Synth OS is installed directly on a compatible BlackBox from stock using its own USB installer. It is an independent firmware application built on the open-source COMPUTE foundation; installing COMPUTE first is not required. The guitar's direct input drives the DSP. There is no amp/cab simulation in the Dream signal chain and no MIDI note conversion.

## Preset Manager — desktop 0.7.2 / firmware 0.7.1

The Windows VST3 and macOS AU contain a native USB-MIDI preset manager. No separate editor, browser, Python launcher or companion service is required for preset sync. Connect the pedal over USB, select the MIDI input and output in the plugin, then refresh. Read compatible saved presets or send a captured preset after explicit confirmation. The native worker verifies firmware, library modules, bank generation, target slot and read-back; it never accesses MIDI on the audio thread, uploads firmware or automatically activates a preset. Requires Dream Synth OS 0.7.1 and matching factory LLFX (hybrid v2). Close other USB editors, release exclusive MIDI ports in the host if needed, and avoid writes during performance. Format-specific build and physical USB validation are pending; the portable codec matches thirteen real factory presets byte-for-byte. The existing firmware installer remains independent.

## Development progress — 0.7.1

Field-test stability update for intermittent audio loss during preset recalls. DMA recovery is bounded and repeat-open protection is added. Four hybrid models share a smaller state and VG-8-inspired analog DI conditioning across native LLFX and VST3 (Windows) / AU (macOS). Existing presets and module IDs are retained. Both physical hardware timing and seamless switching still require bench verification.

## Development progress — 0.7.0

| Area | Status |
| --- | --- |
| Native Legacy and Modern BlackBox firmware | Built and structurally verified locally |
| Retro LCD, English menus and enlarged Dream Synth OS / SAS splash | Implemented; physical display validation pending |
| Six synth engines and shared DSP controls | Implemented; host-side regression tests passed |
| DSP admission and scheduling | 90% ceiling in fixed and adaptive modes; nominal clock, 8/16-sample blocks; runtime verification pending |
| Dedicated USB installer, factory bank and preset bridge | Implemented; offline install/resume, authentication, protected-sector and preset tests passed |
| Windows x64 VST3 and macOS Apple Silicon AUv2 | Source updated; native build and host validation are CI release gates |
| Physical USB flashing, stock restoration, sustained playing and end-to-end latency | Not yet qualified |

**Latency target: ≤ 1.4 ms end-to-end.** This is an engineering target, not a measured result. The 90% DSP limit is a maximum admission budget, not a required usage level or a guarantee of no glitches. The remaining 10% is reserved for workload variation. Do not rely on this alpha for a live show.

## Synthesis and controls

- Bowed Strings and Harmonic Synth: existing engines with equivalent-output technical optimizations.
- Velvet Reed, Broken Glass, Deep Resonance and Vintage Poly: original causal guitar-driven timbres inspired by broad contemporary alternative/indie and vintage analog textures. No lookahead buffering or pitch-to-MIDI conversion.
- Five Dream processing stages: SYN / FRZ / MOD / DLY / REV. The direct signal drives the engine; Freeze, Chorus, Delay and Reverb are independently controllable.
- HOME displays the current preset and actual module enable states, not performance scenes. Hold FX to select the synthesis engine. MOD + DLY opens preset management; FX + AMP opens the tuner; both footswitches control Freeze. HOME + FX retains recovery.
- Desktop provides a named preset library, model selection, shared 33-value preset format, and linear master volume (12 o'clock = 50%). No VST3 build on macOS.

## Install / transfer

**Experimental use on recoverable hardware only.** Download a successful firmware installer artifact from [Actions](https://github.com/konradsobotadha-coder/dream-synth-os/actions). Extract the archive and run the platform launcher (Python 3 and Chrome or Edge required). Use a verified complete stock NOR backup, let the installer select the hardware profile and keep the backup separately. Never interrupt a flash write. Fresh stock installation seeds 11 modules and 16 presets (13 DSP presets plus three legacy Glassynth presets). Updates from existing LIB6 preserve user content: install the four new modules and update Bowed Pad and Harmonic Synth explicitly in the USB editor.

Create a preset in the plugin, then export the Dream JSON with **TO DEVICE**. Import into the USB editor, select a slot and confirm the write. DreamSynth-6 covers older models; DreamSynth-7 extends the model selector while retaining 33 values. The plugin does not write directly to the pedal from the DAW. Native LLP preserves hardware-specific data.

## Architecture and foundations

| Component | Purpose |
| --- | --- |
| [COMPUTE](https://github.com/alexknip-volgastimme/compute-blackbox/tree/23885f19286eef30035b66c9f0d6328b8d5dde8d) | Pinned GPL-3.0-only BlackBox hardware support, real-time audio/DMA, storage, USB/OTA/recovery and LLFX SDK ABI 1.6. Original protocol IDs BlackBox_976 / BlackBox_977 are retained for compatibility; the product is Dream Synth OS. |
| [VG-8 research project](https://github.com/1red-ryu/vg-8) | GPLv3 reference; Dream Hybrid adapts the converter-bend technique in core/analog.h. New DI voicings and DSP are original; no Roland ROM, proprietary firmware, presets or sample assets are redistributed. |
| [JUCE](https://github.com/juce-framework/JUCE/tree/8.0.18-security) | Pinned C++ audio-plugin framework, Windows VST3 and macOS AUv2 wrappers, UI and desktop host support. |
| JieLi pi32v2 native toolchain | Hash-pinned embedded compiler/linker from upstream setup script; obtained separately. |
| Optimist BLE and upstream third-party components | Bluetooth and hardware support, retaining upstream file-specific licences. |
| CMake, C/C++, Python 3, Node.js and browser JavaScript | Native/desktop builds, preset and release tooling, offline USB installer and tests. |
| [Silkscreen](https://github.com/google/fonts/tree/main/ofl/silkscreen) | Retro LCD visual identity; SIL Open Font License included. |

See [NOTICE.md](NOTICE.md), [native upstream notices](blackbox/native/NOTICE.md), [LICENSE](LICENSE) and file-specific notices. Dream Synth OS is independent and not affiliated with M-VAVE, Roland, JUCE, or the upstream authors. No commercial recordings are included.

## Source and verification

- [BlackBox source, packages and installer integration](blackbox/README.md)
- [Project specification](PROJECT-SPEC.md)
- [Desktop 0.7.0 notes](desktop/glassynth/README-070.md)
- [Change log](CHANGELOG.md) · [Local test evidence](blackbox/verification/)
- [Firmware CI](.github/workflows/dream-standalone.yml) · [Desktop CI](.github/workflows/dream-synth-vst3.yml)

Source is not equivalent to a validated plugin binary. GitHub Actions builds Windows VST3 and Apple Silicon AU independently, tests DSP and loads the actual packaged plugin with host validators. The 20 modified native source files are preserved verbatim; unchanged upstream and third-party components are fetched from their pinned repository. The current native packages in the source tree are experimental local builds (build ID 5125384b03b6); the pipeline rebuilds and authenticates a fresh pair. No physical DSP load, hardware latency, flash/restore or glitch-free operation has been verified.

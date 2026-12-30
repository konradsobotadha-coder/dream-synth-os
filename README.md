# Dream Synth OS 0.6.0-alpha — standalone BlackBox firmware

Independent GPL-3.0-only guitar-driven synth firmware for M-VAVE BlackBox, based on the GPL COMPUTE 0.9.6 codebase (pinned upstream commit `23885f19286eef30035b66c9f0d6328b8d5dde8d`). No pre-installed COMPUTE is required for the direct stock installation path. The original hardware protocol identities BlackBox_976 / BlackBox_977 and compatibility ABI 1.6 are retained deliberately; the application version is `0.9.6-dream.0.6.0` and the product-facing release is Dream Synth OS 0.6.0-alpha.

## BlackBox
- Both real hardware-target FWSC packages are built via the pinned JieLi compiler, not simulated binaries. Legacy and Modern use different native loaders; the installer selects the profile from a verified physical flash backup.
- Direct stock migration seeds the authenticated factory library in the target LIB6 image before it is written: seven native Dream effects and twelve presets (nine matching desktop presets plus three legacy Glassynth presets). The complete stock NOR backup is required; stock restoration is separate.
- 240×240 LCD retro palette, Dream Synth / Saturday Audio Solutions boot logos, two peak meters, scenes A–D, Freeze via both footswitches held 350 ms, tuner via FX + AMP held 350 ms. Retains the upstream HOME + FX recovery shortcut.
- **EXPERIMENTAL:** native link and structural/host/offline migration tests are not physical pedal qualification. Actual display, CPU/DMA, audio, BLE/USB, real stock install and restoration remain unverified. Only test on a recoverable device; make and retain a full stock backup first.

## Desktop
Shared original DSP and 33 controls, 9 programs, VST3 (Windows x64 only), AUv2 (macOS Apple Silicon only), JSON preset bridge, retro LCD editor. Direct USB synchronization is not implemented. See the GitHub Actions run for actual binary artifact status; source alone is not a ready-to-load plugin.

## Build
See `.github/workflows/dream-standalone.yml` (firmware + installer) and `.github/workflows/dream-synth-vst3.yml` (desktop). The firmware source overlay and factory data generation are checked into this standalone project; upstream source and licenses are preserved. No commercial recordings are included.

## Current scope and development order
See [PROJECT-SPEC.md](PROJECT-SPEC.md). Firmware and editor integration take priority over new plugin builds. Revision r2 adds USB editor DSP preset transfer; the native firmware bytes remain unchanged. The editor validates package identity/content and native preset before explicit writing of a saved slot. This feature has offline tests, not physical USB qualification.

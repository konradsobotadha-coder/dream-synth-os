# Change log

## 0.9.2-beta — reliability and exclusive footswitch controls

- Left previous preset, right next preset, hold both 350 ms for tuner. No other footswitch gestures or tempo actions.
- Remove Freeze from the active firmware, catalog, desktop DSP, controls and preset schema; compatible legacy presets are normalized without discarding other parameters.
- DreamSynth-8: 31 shared controls, four processing stages, nine modules, thirteen factory presets.
- First-bank factory provisioning and empty-bank recovery; independent installer, Phosphor Focus and direct USB-MIDI plugin sync.
- Both BlackBox profiles, Windows VST3 and macOS arm64 AU passed automated validation and were published.
- Field feedback: The project owner reports that 0.9.2 Beta is now working on the BlackBox in actual use. This is positive field feedback, not a measured latency result or exhaustive qualification of both hardware revisions, all DAWs or long-duration DSP/USB stress.
- Documentation: explicit on-device SAVE and SAVE AS / SAVE COPY instructions.

## 0.9.0-beta.1 — feature freeze / controlled beta candidate

- Desktop UI polish: centered library/USB labels, correct beta branding, initial MASTER position and formatted synthesis/model readouts. No DSP, preset schema, USB protocol or firmware changes.
- One sound engine and 33 shared controls: six models and ten native modules, thirteen matched Dream presets; legacy chains retained only in existing libraries/recovery.
- Shared VINTAGE chorus v5: low-rate drift and bounded wet-only tape character; unchanged direct path.
- Direct USB bank selection (no discard of dirty sound), Dream bank backup and verified restore into a new bank; explicit confirmations.
- Desktop audio-thread snapshot prevents partially applied bulk presets; old engine parameters retained during single-engine fade.
- Firmware Legacy/Modern built and package checks passed; physical and desktop-host validation remain mandatory.

## 0.7.2-alpha — desktop USB preset manager

- Refresh/read/send saved presets directly through native USB-MIDI from VST3/AU, without a companion application, using the established SysEx API. Explicit write confirmation, bank/session guards, deadline, package validation and read-back.
- No firmware ABI or DSP changes; requires firmware 0.7.1 and matching modules. Native codec tests compare all thirteen real factory presets byte-for-byte with the existing JS reference; physical transfer and format-specific plugin builds require separate validation.

## 0.7.1-alpha — experimental field stability update

- Escalate an actual DMA fault once after a budget warning; classify overdue service as a fault-equivalent.
- Avoid reopening an already running I2S epoch; close a parked driver before failed cold-recall rollback; bound deferred recovery at 250/500 ms.
- Shared four hybrid engines: AC-coupled / low-pass wet DI inspired by auxdealer VG-8 analog InputFilter, reduced stereo state (1752 → 1168 B), no added block/lookahead. Module IDs and parameters remain unchanged; module versions increment to 2.
- Keep 90% ceiling and 8/16 frame admission. Native builds, host tests, preset transfers and simulated stock installation pass. Physical preset continuity, 1.4 ms latency and maximum DSP load remain unverified.

## 0.7.0-alpha — experimental

- New native Retro LCD firmware, enlarged Dream Synth OS splash, accurate SAS logo, centered loading text, no performance-mode scene grid.
- Current-preset display and SYN/FRZ/MOD/DLY/REV indicators; hold FX for engine selection, MOD+DLY for presets.
- Removed amp and cabinet processing from the Dream chain; direct guitar synthesis.
- Optimized Bowed Strings and Harmonic Synth. Added Velvet Reed, Broken Glass, Deep Resonance and Vintage Poly.
- 90% fixed/adaptive DSP ceiling, 8/16-sample admission, nominal clock, no speculative block reduction while playing; corrected bypass/admission and calibration issues.
- Authenticated factory kit with 11 modules and 16 presets; preserve existing LIB6 user banks on upgrade.
- Shared 33-control DreamSynth-6/7 preset bridge; manual explicit USB import to pedal.
- Windows x64 VST3 and macOS arm64 AU only; retro plugin UI, model/preset library, 50% master at noon.
- Local native build, package CRC/layout checks, host DSP and sanitizer (address/undefined behavior, leak detection unavailable in sandbox), native/desktop partition parity, offline install/resume and factory tests.
- Open: physical hardware measurements/flash recovery, Windows/macOS binaries and host validation.

## 0.6.2-alpha
Retro LCD direction accepted; current preset and module status replace scene grid, new boot design. Experimental fallback package retained.

## 0.6.1-alpha
Dark Studio presentation, SAS splash refinement, standalone firmware and installer; earlier scene presentation superseded.

## 0.6.0-alpha
Standalone BlackBox Legacy/Modern firmware and dedicated direct-stock installer; verified USB preset bridge and factory library; macOS AU only.

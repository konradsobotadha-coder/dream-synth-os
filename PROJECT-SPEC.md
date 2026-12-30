# Dream Synth OS — scope and release gates
Status: 0.6.0 alpha; firmware-first. This specification consolidates the currently available source and the latest explicit user instructions. Full earlier conversation is not available.

## Firm requirements
- Independent M-VAVE BlackBox firmware based on pinned GPL COMPUTE; direct stock installation, without first installing COMPUTE. Existing compatible COMPUTE upgrades preserve data.
- Both Legacy and Modern devices; profile detection against verified flash backup. Preserve recovery path, protected partitions and stock restoration.
- Original guitar audio-driven Bowed Pad / Harmonic Synth; no MIDI requirement, no pitch tracking. Series order: synth → Freeze → Vintage-capable Chorus → Delay → Reverb. Nine shared presets, plus three legacy Glassynth presets on pedal.
- 33 shared DSP controls, including Low Focus (Bass VI), four non-flat body models, Harmonic Shape, and Freeze. Preserve parameter indices, module IDs, ABI and preset compatibility.
- Original retro 240×240 LCD, input/output peak meters, scenes A–D, Dream Synth and Saturday Audio Solutions startup branding; both footswitches 350 ms for Freeze; FX + AMP for tuner; HOME + FX recovery.
- Windows x64 VST3; macOS Apple Silicon AUv2 only (no macOS VST3). Firmware first; plugin builds/validation next.
- Independent operation without computer, portable DSP settings. Pedal-specific scenes, routing, gate, MIDI, and captured Freeze audio are not part of desktop JSON. Native LLP remains the full preset format.

## Integration revision r2
Local USB editor adds strict DreamSynth-6 JSON import/export for compatible serial five-effect saved presets. Supports earlier DreamBowed-3 and DreamSynth-4/5 JSON control migration; legacy Glassynth-1/DreamSynth-2 formats remain desktop-only. Import is explicit saved-slot write, preceded by verified package byte comparison and existing native validation; export reads the saved slot, not unsaved working state. No direct DAW-to-pedal sync. Reject unsupported scenes, extra modules, routing and layouts rather than guessing. Native firmware binaries unchanged from verified alpha 0.6.0.

## Evidence and remaining gates
- Both JieLi linked native packages and independent CRC / layout checks passed (Legacy/Modern).
- Factory kit authenticates seven LLFX packages and twelve presets; synthetic 1 MiB NOR preserves protected sectors.
- All nine DSP presets reproduce exact serialized factory LLP; custom packed controls, damaged CRC, wrong scene / modules and substituted same-version package bytes rejected.
- Native C LLFX wrappers vs desktop float DSP: all nine presets, full five-block chain incl Freeze and delay enabled, 48 kHz; exact 8/16-sample block output, max difference 0.0000344 FS. Not a real-time target measurement.
- Actual linked code and state pool static capacity checked. CPU/DMA, audio loopback, physical timing, storage and USB still unqualified.
- Earlier Windows VST3 build and packaged host smoke / pluginval strictness 5 succeeded. AU source configured AU-only; macOS runner cancelled before execution. No new plugin build in firmware-first phase.
- Physical stock migration and stock recovery not tested; vendor fixture download returned HTTP 429. Do not treat experimental alpha as production-ready. Hardware test requires recoverable pedal and verified stock backup; do not write without them.

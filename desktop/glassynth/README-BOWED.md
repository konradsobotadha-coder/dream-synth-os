# Dream Synth alpha 0.4.1
Two original signal-driven synth modes: BOWED STRINGS (six narrow bands, strong
even/odd harmonics, controlled attack) and HARMONIC SYNTH (the three-band
Dream Synth algorithm revised for pronounced full-wave/octave synthesis).
Mode selection is on the FX/Synth page. All four factory presets start
at 100% wet synthesis; MIX reduces it only when requested. Existing sessions
can load older controls without reproducing the old sound: reload a factory
preset to hear the revised defaults. Chorus is an analogue-style dual modulated
delay inspired by broad Juno-style characteristics, not a ROLAND circuit model.
Reverb feedback is longer; lead default DECAY 95, with up to 18 s tail reported.

Both VST3 and COMPUTE LLFX use the same DSP source. Native 48 kHz chain:
BOWED PAD **or** HARMONIC SYNTH → BOW CHORUS → BOW REVERB. Four separately
compiled modules, three active at a time. Bend/strum input is audio, not MIDI.
Native state 20736 bytes for bowed chain (harmonic chain 20352), excludes code
and host/firmware. No lookahead buffering; physical timing not measured.
No firmware installer. Do not flash LLFX as firmware.

VST JSON DreamSynth-4 uses 18 values including mode; bowed_bridge.py maps
each mode to its native module plus chorus and reverb using exact LLFX template
records. It doesn't create native whole-chain scenes or OTA files.
Old DreamBowed-3 records import with mode BOWED; old DreamSynth-2 and Glassynth-1
load into Harmonic Synth. Native template fixtures aren't physical device exports.

CI builds native LLFX plus Windows/macOS VST3. VST3 packaging now runs an
unpacked-binary host scan, instantiation, editor creation, audio processing,
mono/stereo routing, FX controls and state round trip before publishing.
Host tone tests measure distinct harmonic spectra and long reverb tails.
Physical BlackBox admission/CPU, hardware latency, REAPER-specific behavior
and musical acceptance remain to be verified. No user recordings in repo.

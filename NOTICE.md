# Notices and dependencies

Dream Synth OS is an independent open-source project and is not affiliated with M-VAVE, Roland, JUCE or the COMPUTE maintainers.

- **Dream Synth OS**: source in this repository is GPL-3.0-only; see LICENSE. Original guitar-driven DSP, VST3/AU interface, LLFX wrapper, test code and preset bridge.
- **COMPUTE**: https://github.com/alexknip-volgastimme/compute-blackbox — upstream firmware architecture, LLFX SDK and integration procedures. The copied SDK header retains its original GPL-3.0-only notice. Integration is based on the upstream snapshot identified in desktop/glassynth/README.md; the modified native sources and Dream images are supplied in blackbox/. The pinned upstream base and vendor tools are separate dependencies; no private stock NOR image is redistributed. Preserve the upstream licenses and notices.
- **JUCE**: https://github.com/juce-framework/JUCE — fetched separately at the pinned version specified in CMake and CI. Observe JUCE's applicable license terms.
- **VST** is a trademark of Steinberg Media Technologies GmbH. Hardware and framework names identify compatibility targets, not endorsements.

Artist/song names in experimental preset labels identify broad timbral references only. The repository contains no recordings, samples, melodies or protected editions from those works.

## 0.7.0-alpha experimental DSP
- Dream Hybrid's converter bend is adapted from auxdealer's VG-8 project, GPLv3: https://github.com/1red-ryu/vg-8/blob/main/core/analog.h . Original code retains the GPL-3.0-only notice here; no Roland system files or factory patch data are included. The tone matching architecture is a reference; mono DI coefficients and the four model voicings are original work.

## 0.7.1-alpha
Wet-path AC coupling and low-pass conditioning are inspired by the public GPLv3 VG-8 analog InputFilter (https://github.com/1red-ryu/vg-8/blob/main/core/analog.h, blob ea125b9526e2fefc0a1984d04ab308e85bd85c9a). Original mono-DI single-pole approximation; no Roland system data, patch data or emulation imported.

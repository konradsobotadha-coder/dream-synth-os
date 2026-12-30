# Current release: 0.7.0-alpha Retro LCD

See [the project overview](../README.md) and [BlackBox build documentation](../blackbox/README.md). The 0.6.x history below is superseded. Current native source is in blackbox/native, not generated from the historical panel overlays.

# Current release: 0.6.1 Dark Studio (BlackBox firmware)
The user selected the dark LCD variant. The standalone build applies `apply-dark-studio.py` after the vintage and brand overlays. Compact LIVE now displays A–D in one horizontal strip, actual enabled Dream effects, two 16-segment meters and a Freeze status footer. Legacy large-number mode and control gestures remain. The tuner draws a cached arc in 16-row strips; moving the marker repaints only two 11×11 windows. The note, cents, warnings and calibration remain native. Boot uses the same supplied vector, 216×134 2-bit antialiased raster (Inkscape supersample and 4× downsample), and the original 160 ms LED cadence. A release label fits below the progress rail; the build identifier is in About. No new DSP logic or storage schema.
Tests use real upstream font renderers and checked LCD windows. Physical display, CPU/DMA, USB and stock installation/restoration are still unqualified.

Historical notes follow; the older scene geometry and SAS logo size below are superseded in the standalone release.

# Retro LCD Edition / Alpha 0.5.1
The native preview is an exact-source overlay of pinned COMPUTE. Its 240×240 LCD uses the open Silkscreen bitmap faces already present in COMPUTE. The desktop embeds the same open font. The normal navigation, individual footswitch functions and scenes A–D remain. The Alpha 0.5.0 candidate removes the tuner from the settings menu and replaces the dual-foot chord as described below. The VST HOME screen retains the independent synthesis/chorus/delay/reverb states; native chain view retains the actual slot assignments rather than pretending that a scene is an FX bypass switch.

The BlackBox LIVE scene layout preserves its four scenes and adds two sampled peak strips at 10 Hz. Large preset-number mode keeps the existing digits and scene tiles. Meter taps measure one rotating stereo pair per audio slice, input prior to effects and output after Master; they are not true-peak or measurement-grade. Full-scale clip status is still the existing firmware clip detector. Desktop takes the full block peak and refreshes at 30 Hz. Neither changes the audio values or preset data.

Engineering CI overlays pinned upstream, compiles both Legacy/Modern profiles and checks package layout. It deliberately publishes diagnostics only: not a stock-firmware installer, not an integrated factory module library, not hardware-certified. Physical CPU/DMA and screen checks and stock installation/migration remain mandatory before releasing a flashable image. The earlier native LLFX packages remain separately usable on a supported COMPUTE installation.

## Freeze footswitch (Alpha 0.5.0 candidate)

In PLAY / LIVE, hold both footswitches together for 350 ms to toggle HOLD on a unique active BOW FREEZE module. Release both before toggling again. The gesture is consumed even when Freeze is unavailable, rather than navigating accidentally. The on-screen hint identifies the current hold state. Individual footswitch gestures retain their original roles. The tuner is shortcut-only: on BlackBox hold FX + AMP for at least 350 ms to toggle the tuner. Both contacts must be released before another gesture. HOME + FX retains the original independent 2 s ROM recovery gesture. Internal tuner settings and data layout remain unchanged.

The gesture test is host-side only; full firmware linkage, real-pedal button timing, capture behavior, DSP headroom and the integrated module library are still unqualified.

## Alpha 0.5.1 brand and startup
The shared square-pixel Dream Synth wordmark is original bitmap data reused by the desktop and 240×240 LCD. The firmware draws it once at boot, animates only 8 small progress rectangles at the original 160 ms phase cadence, and preserves the existing boot timeout, LED sequence, physical keys, scene tiles and OTA/recovery screens. The old DSP and preset IDs are unchanged. The on-device LIVE scene grid remains the original 2×2 layout. Tests check bounded LCD windows, pixel counts and boot phases. No claim is made about physical DMA, display or direct stock installation. Use a matching upstream hardware profile and verify stock restoration before any device write.

## Saturday Audio Solutions co-branding
The desktop header uses the supplied transparent SAS vector mark, centered horizontally. The boot splash uses a 112×69 one-bit raster of the same mark in cream; it is drawn once and the existing progress cadence and LED updates are retained. The source change is UI-only; DSP, preset schema, OTA/recovery and normal live UI are unchanged. The splash remains an engineering preview until tested on actual hardware.

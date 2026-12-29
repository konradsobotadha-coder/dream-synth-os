# Vintage Digital / Alpha 0.4.3
The native preview is an exact-source overlay of pinned COMPUTE. Its 240×240 LCD uses the open Silkscreen bitmap faces already present in COMPUTE. The desktop embeds the same open font. The normal navigation, individual footswitch functions and scenes A–D remain. The Alpha 0.5.0 candidate removes the tuner from the panel and replaces the dual-foot chord as described below. The VST HOME screen retains the independent synthesis/chorus/delay/reverb states; native chain view retains the actual slot assignments rather than pretending that a scene is an FX bypass switch.

The BlackBox LIVE scene layout preserves its four scenes and adds two sampled peak strips at 10 Hz. Large preset-number mode keeps the existing digits and scene tiles. Meter taps measure one rotating stereo pair per audio slice, input prior to effects and output after Master; they are not true-peak or measurement-grade. Full-scale clip status is still the existing firmware clip detector. Desktop takes the full block peak and refreshes at 30 Hz. Neither changes the audio values or preset data.

Engineering CI overlays pinned upstream, compiles both Legacy/Modern profiles and checks package layout. It deliberately publishes diagnostics only: not a stock-firmware installer, not an integrated factory module library, not hardware-certified. Physical CPU/DMA and screen checks and stock installation/migration remain mandatory before releasing a flashable image. The earlier native LLFX packages remain separately usable on a supported COMPUTE installation.

## Freeze footswitch (Alpha 0.5.0 candidate)

In PLAY / LIVE, hold both footswitches together for 350 ms to toggle HOLD on a unique active BOW FREEZE module. Release both before toggling again. The gesture is consumed even when Freeze is unavailable, rather than navigating accidentally. The on-screen hint identifies the current hold state. HOME + FX ROM recovery and individual footswitch gestures retain their original roles. No tuner entry remains in the panel. Internal tuner settings and data layout remain for upstream compatibility; removal of the dormant core is not part of this overlay.

The gesture test is host-side only; full firmware linkage, real-pedal button timing, capture behavior, DSP headroom and the integrated module library are still unqualified.

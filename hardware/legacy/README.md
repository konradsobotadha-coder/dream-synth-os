# Legacy / LIB6 hardware qualification (engineering only)

First qualification target: COMPUTE 0.9.6, Legacy, LIB6/UFS7, ABI 1.6,
NOR JEDEC 856014, application start 0x4000. The installed COMPUTE source
identity resolves to upstream commit `3e565ae0a852a60b1b897d3ced0fadf62e566c7e`.
Pin that exact revision rather than the previous UI-preview source revision.

## Offline backup inspection

Run locally with Python 3, using a direct (not staged) archive:

    python hardware/legacy/preflight.py path/to/backup.compute-device

The output checks the container digest, boot directory CRC, application CRC,
fixed baseline identity and LIB6/UFS7 marker. It deliberately never prints
device calibration, keys, or raw data, and never opens a MIDI or USB port.
A result of baseline-only **does not authorize a flash**. Keep the archive and
raw dump local; never commit them or attach them to a public issue.

    python hardware/legacy/test_preflight.py

Tests use only synthetic data. The engineering CI compiles the panel overlay
and six native effects independently against the exact upstream baseline.
The firmware package is checked; only diagnostics and module hashes are
published. It does not publish an application/bootloader image, device dump,
or firmware installer.

## Remaining release gates

1. Integrate the six native effects and default rig into a reproducible LIB6
   library image with a versioned preset schema; validate flash space, module
   ABI, graph admission and resource usage. Separate compilation is not
   integration or proof of CPU headroom.
2. Use synthetic data for emulator/OTA tests, including wrong board, corrupted
   package, preservation of calibration and journal, and interrupted update.
3. Prove a safe recovery path on the matching physical target; maintain stock
   V20 recovery resources from the original vendor, not a redistributed dump.
4. Only then create a guarded installer with live profile and version
   checks, signed or pinned hash manifest and explicit write confirmation.
5. On the pedal measure DMA overruns, peak CPU, analog latency, and test
   all presets, controls, Freeze and tuner. Do not equate desktop CI with
   hardware sound parity or claim this is a flash-ready release.

No change to the desktop DSP, presets or validated desktop build branch.

## Integrated library candidate (offline)

The qualification job now exports the nine-by-33 preset matrix directly from
the same C header used in AU/VST3. The native module metadata must match each
of the 36 existing per-effect preset rows. Each complete graph follows the
desktop order: chosen synth, Freeze, chorus, delay, reverb. Both synth engines
are included in the library, but only one is instantiated in a preset.
The on/off parameter coordinates are preserved. The test compiles these
graphs with the upstream descriptor-driven preset compiler, writes a
synthetic LIB6 image in memory, checks every bank row and module on readback,
round-trips an in-memory COMPUTE sound pack, and reports physical storage
page usage and the native LLFX state sizes. No real backup enters CI.

A separate strict COMPUMULATOR screen uses synthetic electrical test tones
and checks all nine full presets plus two reference presets without Freeze, at
360 MHz / 32 frames. This is diagnostic only: a pass is not equivalent to
proof of physical real-time behavior. A failure is an explicit release
blocker, and the engineering reports remain available even if it fails.
No flashable image, pack, or test audio is published.

The stored hardware bank explicitly requests 32 DMA frames (rather than
the upstream MINIMAL default), matching the previously screened configuration.
The integrated runtime test boots an emulator-generated 1 MiB NOR with the
provisioned bank, checks all nine program changes and the actual GPIO foot
chord toggling HOLD, then measures held and released PCM for Bowed Swell Pad.
The only instrumentation change adds a watch for the first native parameter
byte to the simulator, not the firmware. These checks are experimental until
the CI report passes; no real device is touched.

The emulator NOR is provisioned only by copying the 150 exact LIB6 sectors
and the two LIB6 journal sectors (161/162) from the independently validated
synthetic factory library. The legacy migration
encoder must not be run on the bootable fixture: LIB5's old sector map overlaps
the application. All other sectors (including panel settings at 154) are
checked byte-for-byte unchanged. The journal replacement is specific to
factory seeding of a synthetic image and is not authorized for a user update.
No updater or physical flash is involved.

The runtime harness distinguishes the boot-loaded Pad from the Harmonic
engine discovered on preset recall (library_modules + required execution
sample). This avoids a false initial-load assertion while still requiring
all six modules to execute. The Freeze chord is enabled on PLAY and the
default GRAPH/CHAIN screen, not on edit, setup or tuner pages. The strict
GPIO scenario checks HOLD and audio sustain/release on the default screen.

## Synthetic OTA qualification

After runtime tests pass, the engineering CI runs the upstream stock.c
wire-model harness on synthetic ROM/SPL, RF and board-identity data with the
qualified Dream bank. It compares Legacy COMPUTE 0.9.6's published package
to the new candidate package, rejects damaged packages and the Modern
profile, checks the entire expected NOR after a bridge update, and exercises
interrupted staging / refresh and retry refusal. No real backup, physical
device, flash command, or binary artifact is used or delivered. The published
0.9.6 package is a test baseline, not a claim that every device's installed
firmware has the same package digest. Physical recovery remains a separate
release gate.

## Guarded Windows installer (physical alpha)

The installer artifact is emitted only after the same job has passed the bank,
strict DMA, runtime gesture and synthetic OTA tests. It embeds the exact tested
FWSC and sound pack into a localhost-only Windows launcher. The browser uses
the upstream Web MIDI transport with checks for the exact Legacy source build,
NOR, ABI, one MIDI port pair, storage capacity and existing resource collisions.
A complete backup must be saved and independently read back before the user
confirms an update. After reboot, verify the firmware build, write only missing
resources using storage admission checks, read back every module and bank row,
and select the Dream Synth bank. No device backup goes to CI or the web server.
The launcher and fail-closed orchestration have automated tests; a physical
USB/DAW listening test and loader-only recovery remain unverified. Do not label
this an already hardware-validated release.

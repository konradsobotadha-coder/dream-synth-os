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

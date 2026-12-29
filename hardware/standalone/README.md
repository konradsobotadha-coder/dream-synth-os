# Dream Synth OS — standalone BlackBox firmware

**Hard release contract:** this is a full replacement operating firmware, not a COMPUTE overlay or a preset pack. The user's BlackBox must not need COMPUTE installed first. The temporary, pinned factory migration RAM service is not an installed operating system. COMPUTE remains a GPL-licensed source dependency and hardware-protocol foundation.

First target: factory M-VAVE BlackBox Legacy V20, NOR 856014, native UFS7 / application at 0x4000. Modern hardware is explicitly rejected; it needs separate port validation. The new firmware identifies itself as DREAMOS 0.5.1 while preserving the original compatible board-level transport ID. A single factory migration transaction provisions the firmware and its six-module, nine-preset library. The default active bank is DREAM SYNTH.

## Separate installer

The CI pipeline builds DreamSynth-Standalone-Installer.exe for Windows only if a SHA-pinned V20 stock application is installed in the native USB/OTA emulator and migrated directly to Dream Synth OS, its full library and protected flash readback pass, and the newly installed firmware passes strict audio, preset and control tests. No vendor firmware or personal NOR image is redistributed. The Windows launcher requires Chrome or Edge for Web MIDI, runs on localhost, and carries its own package, factory library and temporary recovery service.

The factory install replaces existing sounds and settings. The installer saves and verifies a full staged backup in a user-selected folder before asking for explicit in-page authorization to commit the migration. Keep the backup, stable power and USB. If an operation is interrupted, do not perform a different update; use the original installer and backup folder. The stock V20 path does not install COMPUTE as an intermediate OS.

Engineering alpha only. A passing emulator build is not physical validation or certification of recovery on real hardware. Do not equate this branch or a queued build with a working flash-ready release.

No change to the validated desktop plugin branch.

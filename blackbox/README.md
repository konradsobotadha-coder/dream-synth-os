# Dream Synth OS — standalone BlackBox beta

Dream Synth OS 0.9.2-beta is an original guitar DI synthesizer running directly on BlackBox, based on the pinned COMPUTE firmware foundation. Legacy and Modern packages are independent standalone images, not overlays. The native firmware, installer modifications, nine exact LLFX modules and thirteen factory presets are in this repository. Historical alpha packages remain available for recovery. Existing user libraries are preserved by updates.

[Validated firmware CI](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/53236470061) · [Polish quick-start guide](../USER-GUIDE-PL.md) · [GitHub Releases](https://github.com/konradsobotadha-coder/dream-synth-os/releases)

[**Download standalone BlackBox firmware + USB installer — 0.9.2 Beta**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.2-beta/Dream-Synth-OS-0.9.2-beta-BlackBox-Installer.zip)

## Rebuild
1. Fetch alexknip-volgastimme/compute-blackbox at 23885f19286eef30035b66c9f0d6328b8d5dde8d.
2. Run `bash blackbox/prepare.sh compute` from this repository.
3. In compute, run `sh tools/setup-toolchain.sh`, `sh tools/build.sh m12-pair` and both package tests. Build the nine LLFX targets listed in the standalone workflow.
4. Run `python3 blackbox/refresh-release.py compute`, followed by the standalone, synchronization and installation regression tests.
5. The CI bundles compute/web and the provided launchers into the offline installer. Plugin synchronization is built into Windows VST3 and macOS AU; no additional preset manager is required.

See PROJECT-SPEC.md, BETA-TESTING.md and the launcher instructions. Both native firmware profiles passed the automated release tests. The project owner reports that 0.9.2 Beta is now working on the BlackBox in actual use. This is positive field feedback, not a measured latency result or exhaustive qualification of both hardware revisions, all DAWs or long-duration DSP/USB stress. Original upstream license notices continue to apply.

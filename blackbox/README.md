# Dream Synth OS — standalone BlackBox beta

[**Download standalone BlackBox firmware + USB installer — Beta 1**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-OS-0.9.0-beta.1-BlackBox-Installer.zip)

Dream Synth OS 0.9.0-beta.1 is an original guitar DI synthesizer running directly on BlackBox, based on the pinned COMPUTE firmware foundation. Legacy and Modern packages are independent standalone images, not overlays. The native firmware, installer modifications, ten exact LLFX modules and thirteen factory presets are in this repository. Historical alpha packages remain available for recovery. Existing user libraries are preserved by updates.

## Rebuild
1. Fetch alexknip-volgastimme/compute-blackbox at 23885f19286eef30035b66c9f0d6328b8d5dde8d.
2. Run `bash blackbox/prepare.sh compute` from this repository.
3. In compute, run `sh tools/setup-toolchain.sh`, `sh tools/build.sh m12-pair` and both package tests. Build the ten LLFX targets listed in the standalone workflow.
4. Run `python3 blackbox/refresh-release.py compute`, followed by the standalone, synchronization and installation regression tests.
5. The CI bundles compute/web and the provided launchers into the offline installer. Plugin synchronization is built into Windows VST3 and macOS AU; no additional preset manager is required.

See PROJECT-SPEC.md, BETA-TESTING.md and the launcher instructions. Physical hardware and host validation remain release gates. Original upstream license notices continue to apply.

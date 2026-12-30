# BlackBox standalone firmware

The device runs Dream Synth OS directly; no COMPUTE installation is required. This directory contains all 20 modified native source files (C and headers), with upstream notices, the Dream-specific web installer/editor files, experimental Dream firmware packages and factory modules/presets, launchers, and local verification logs. Unmodified upstream firmware, SDK, BLE/RF implementation, build inputs and base USB recovery/editor assets are fetched from the pinned open-source upstream revision; original license notices apply. Vendor SDK and compiler binary dependencies, and unchanged third-party implementations, are not mirrored here. The resulting build is a standalone firmware image, not an installed-firmware overlay.

The installer combines these Dream files with the pinned upstream web foundation. The two 0.7.0 images in web/firmware are the locally compiled experimental images, not stock dumps. No physical stock backup, personal device data, or toolchain archive is included.

## Rebuild on Linux
Run the firmware workflow on this branch, or:
1. Clone the pinned COMPUTE source at 23885f19286eef30035b66c9f0d6328b8d5dde8d into a sibling working directory named compute.
2. Run `bash blackbox/prepare.sh compute` from the Dream repository root.
3. In compute, install the pinned JieLi toolchain with `sh tools/setup-toolchain.sh`; run `sh tools/build.sh m12-pair` and the package tests. Build the eleven LLFX targets listed in the workflow.
4. Run `python3 blackbox/refresh-release.py compute` from the Dream root. It regenerates the new local manifest, factory bank and module hashes while retaining the historical 0.6.2 recovery candidate.
5. The CI packages compute/web as installer/ with the provided launchers. Test both profiles on a recoverable pedal before live use.

The native version of the previously distributed local package is 0.9.6-dream.0.7.0, firmware label 0.7.0-alpha, build 5125384b03b6. A later source rebuild has its own build identity and manifest, as expected.

## 0.7.1-alpha test build
The successor includes an additional modified native audio.h, four version-2 hybrid LLFX modules, 16 factory presets, and the same verified installer architecture. Upgrade from 0.7.0 preserves the user library; update the four LLFX manually using the editor. The build remains experimental pending physical recall tests.

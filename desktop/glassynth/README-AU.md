# Dream Synth OS 0.9.0 Beta 1 — macOS AUv2

The macOS build targets arm64 and uses AUv2 (.component), an audio effect, not an instrument. The Windows build remains VST3 x64. Both share the same processor, panel and JSON preset schema. The BlackBox DSP is unchanged by the format change.

## macOS install (beta build)

[**Download AU for Apple Silicon — Beta 1**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-0.9.0-beta.1-macOS-arm64-AU.zip)

Use the [validated CircleCI artifact](https://app.circleci.com/pipelines/github/konradsobotadha-coder/dream-synth-os/46/workflows/e9190e6b-e8a9-42cd-ad0e-19aa7c51e4de/jobs/22/artifacts) (select the desktop AU ZIP, not the BUILD-ONLY candidate), or the published package from [GitHub Releases](https://github.com/konradsobotadha-coder/dream-synth-os/releases). Unpack the AU archive and copy Dream Synth.component to ~/Library/Audio/Plug-Ins/Components. Restart the DAW and rescan Audio Units. This beta is ad-hoc signed; it is not Developer ID signed or notarized. Installation security policy may reject the beta; no Gatekeeper bypass is part of the installer.

## Validation

CI validates native arm64 architecture, the bundle signature, Apple auval (aufx GsYn Glss), JUCE host audio/editor/state tests and Tracktion pluginval v1.0.4 strictness 5. Windows retains its packaged VST3 host tests and adds pluginval v1.0.4. Validation logs are uploaded even on failed jobs; plugin archives are published only after those checks pass. Listening and physical BlackBox verification remain separate.

## Build and diagnostics

The shared CMake project selects AU on macOS and VST3 on Windows. The workflow explicitly requests each format. The Mac build uses macOS 12.0 as its deployment target and verifies arm64; execution on older macOS versions still needs separate testing. The approved AU was validated on native Apple Silicon via [CircleCI pipeline #46](https://app.circleci.com/pipelines/github/konradsobotadha-coder/dream-synth-os/46/workflows/e9190e6b-e8a9-42cd-ad0e-19aa7c51e4de/jobs/22). It checks Info.plist component FourCCs, registration, codesign, auval, a real JUCE audio/editor/state test and pluginval. Both platforms additionally run CPU-only DSP tests for tone, envelope and stress, and keep validation logs. On Windows pluginval is started synchronously with a real process exit code. Diagnostic artifacts are named per run attempt so retries do not collide.

For local build/test on an Apple Silicon Mac with Xcode, CMake and the pinned JUCE checkout:

```sh
cmake -S desktop/glassynth -B build -DJUCE_ROOT="$PWD/JUCE" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DDREAM_SYNTH_FORMATS=AU -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure --no-tests=error -E dream-au-smoke
bash desktop/glassynth/ci/validate-au.sh build "$(mktemp -d)"
```
The last script installs the new component at the usual user-level path and will refuse to overwrite an existing component. It requires ordinary network access to the official pluginval release. It does not install any paid software.

## Source and preset synchronization

The shared public source is [Plugin.cpp](Plugin.cpp) and [CMakeLists.txt](CMakeLists.txt); Windows VST3 uses the same processor, panel and shared DSP. See [desktop overview](README.md) and [native USB preset and bank sync](README-SYNC.md). The plugin is an audio effect; hardware synchronization uses built-in USB MIDI, not a companion program. Physical BlackBox testing remains open.

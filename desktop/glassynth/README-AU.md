# Dream Synth OS Alpha 0.4.4 – macOS AUv2

The macOS build targets arm64 and uses AUv2 (.component), an audio effect, not an instrument. The Windows build remains VST3 x64. Both share the same processor, panel and JSON preset schema. The BlackBox DSP is unchanged by the format change.

## macOS install (test build)

After a successful CI build, unpack the AU archive and copy Dream Synth.component to ~/Library/Audio/Plug-Ins/Components. Restart the DAW and rescan Audio Units. This alpha is ad-hoc signed; it is not Developer ID signed or notarized. Installation security policy may reject the alpha; no Gatekeeper bypass is part of the installer.

## Validation

CI validates native arm64 architecture, the bundle signature, Apple auval (aufx GsYn Glss), JUCE host audio/editor/state tests and Tracktion pluginval v1.0.4 strictness 5. Windows retains its packaged VST3 host tests and adds pluginval v1.0.4. Validation logs are uploaded even on failed jobs; plugin archives are published only after those checks pass. Listening and physical BlackBox verification remain separate.

## Build and diagnostics

The shared CMake project selects AU on macOS and VST3 on Windows. The workflow explicitly requests each format. The Mac build uses macOS 12.0 as its deployment target and verifies arm64; execution on older macOS versions still needs separate testing. The dedicated AU job uses a standard macos-26 runner. It checks Info.plist component FourCCs, registration, codesign, auval, a real JUCE audio/editor/state test and pluginval. Both platforms additionally run CPU-only DSP tests for tone, envelope and stress, and keep validation logs. On Windows pluginval is started synchronously with a real process exit code. Diagnostic artifacts are named per run attempt so retries do not collide.

For local build/test on an Apple Silicon Mac with Xcode, CMake and the pinned JUCE checkout:

```sh
cmake -S desktop/glassynth -B build -DJUCE_ROOT="$PWD/JUCE" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DDREAM_SYNTH_FORMATS=AU
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure --no-tests=error -E dream-au-smoke
bash desktop/glassynth/ci/validate-au.sh build "$(mktemp -d)"
```
The last script installs the new component at the usual user-level path and will refuse to overwrite an existing component. It requires ordinary network access to the official pluginval release. It does not install any paid software.

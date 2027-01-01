# Dream Synth OS 0.9.0 Beta 1 — Windows VST3 (x64)

## Public source and downloads

[**Download VST3 for Windows x64 — Beta 1**](https://github.com/konradsobotadha-coder/dream-synth-os/releases/download/v0.9.0-beta.1/Dream-Synth-0.9.0-beta.1-Windows-x64.vst3.zip)

The Windows VST3 plugin is compiled here from [Plugin.cpp](Plugin.cpp), [CMakeLists.txt](CMakeLists.txt) and the [shared DSP](../../modules/pedal-effects). JUCE generates the VST3 wrapper. The same source builds AU on macOS, with equivalent synthesis and preset capabilities.

- [Validated Windows VST3 CI artifact](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52980020104/artifacts/18335822529) (GitHub sign-in may be required; artifacts expire).
- [Windows validation reports](https://github.com/konradsobotadha-coder/dream-synth-os/actions/runs/52980020104/artifacts/18336745746).
- [GitHub Releases](https://github.com/konradsobotadha-coder/dream-synth-os/releases) for published release packages.

## Install on Windows

Extract the downloaded artifact and its inner VST3 ZIP, if present. Copy the complete `Dream Synth.vst3` bundle to the standard 64-bit VST3 directory `C:\Program Files\Common Files\VST3\` (administrator permission may be needed). Rescan plugins in the DAW. Load Dream Synth as an audio effect on a guitar DI track, not as a MIDI instrument. Do not copy only the inner binary.

## Build from source

Requirements: Windows x64, Visual Studio 2022 with Desktop development with C++, Git, CMake 3.22+, JUCE 8.0.18-security. Run in PowerShell from the repository root:

```powershell
git clone --branch main https://github.com/konradsobotadha-coder/dream-synth-os.git
cd dream-synth-os
git clone --depth 1 --branch 8.0.18-security https://github.com/juce-framework/JUCE.git JUCE
cmake -S desktop/glassynth -B build -DJUCE_ROOT="$PWD/JUCE" -A x64 -DDREAM_SYNTH_FORMATS=VST3 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```

Output: `build/Glassynth_artefacts/Release/VST3/Dream Synth.vst3`.

The [CI workflow](../../.github/workflows/dream-synth-vst3.yml) additionally packages and loads the binary in a JUCE host and runs pluginval 1.0.4 at strictness level 5. The approved native build passed those checks.

## Operation

Retro LCD, six synthesis models, 33 shared controls, thirteen Dream factory presets and the SYN / FRZ / MOD / DLY / REV chain. No amp/cab modules or extra desktop-only sounds. MASTER at 12 o'clock represents 50% volume.

For hardware preset and bank transfer use the plugin's built-in USB-MIDI panel: select both MIDI ports, REFRESH DEVICE, READ TO PLUGIN or SEND TO DEVICE + CONFIRM SEND. See [Preset and bank sync](README-SYNC.md). A separate installer is required only to flash the independent BlackBox firmware.

See [Beta testing](../../BETA-TESTING.md) for controlled testing, limitations and bug reporting. Physical hardware and individual DAW compatibility still require testing.

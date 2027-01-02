# Native macOS full validation — CircleCI

Beta 0.9.2-beta uses the same native Apple Silicon M4 Pro / Xcode 26.4.1
runner previously used for the build-only fallback. Only arm64 AUv2 is
built, targeting macOS 12.0. No Intel plug-in or VST3 for Mac is built.
The public GitHub repository supplies the source; its desktop Actions
workflow skips its macOS job on the beta branch; Windows and firmware CI still run.

[Confirmed successful 0.9.2 beta job](https://app.circleci.com/workflow/325104ee-5b91-41cb-97b6-04a59a5b3443/job/4672b674-e844-43b1-b833-3131089ec018) — source revision `68424d2`.

## Running

Select branch beta-0.9.2 in the existing connected CircleCI
project. This configuration uses the existing job and does not change
billing or request a paid plan. Actual execution depends on the
organization's resource eligibility and available credits.

The workflow checks:

- Native arm64 executable and CoreAudio component identity (aufx/GsYn/Glss).
- CTest independent DSP, panel, stress, envelope, body and preset migration regressions.
- Preset bridge round-trip.
- Ad-hoc signature and freshly installed AU validation by its exact component identity. CircleCI uses the standard system Components path on its disposable runner and retries the exact AU identity; local runs keep the user-only path. Native validators are bounded so a CoreAudio stall fails clearly instead of waiting indefinitely.
- Apple auval; JUCE host scan, editor, input/audio/state and processing.
- Tracktion pluginval v1.0.4 strictness level 5.

Validation logs are retained even on failure. Only after every check
passes does the job move the archive into the published artifact path
Dream-Synth-0.9.2-beta-macOS-arm64-AU.zip. It is not notarized. Unzip and install
the .component under ~/Library/Audio/Plug-Ins/Components. Compatibility
with older macOS/individual DAWs still requires testing on those systems.

The separately labelled BUILD-ONLY artifact has passed the native build and CTest, but is not a validated release: it is retained for controlled engineering diagnosis. The validated distribution path is still gated by auval, JUCE host and pluginval success.

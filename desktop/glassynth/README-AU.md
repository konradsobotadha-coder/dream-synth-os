# Dream Synth OS Alpha 0.4.4 – macOS AUv2

The macOS build targets arm64 and uses AUv2 (.component), an audio effect, not an instrument. The Windows build remains VST3 x64. Both share the same processor, panel and JSON preset schema. The BlackBox DSP is unchanged by the format change.

## macOS install (test build)

After a successful CI build, unpack the AU archive and copy Dream Synth.component to ~/Library/Audio/Plug-Ins/Components. Restart the DAW and rescan Audio Units. This alpha is ad-hoc signed; it is not Developer ID signed or notarized. Installation security policy may reject the alpha; no Gatekeeper bypass is part of the installer.

## Validation

CI validates native arm64 architecture, the bundle signature, Apple auval (aufx GsYn Glss), JUCE host audio/editor/state tests and Tracktion pluginval v1.0.4 strictness 5. Windows retains its packaged VST3 host tests and adds pluginval v1.0.4. Validation logs are uploaded even on failed jobs; plugin archives are published only after those checks pass. Listening and physical BlackBox verification remain separate.

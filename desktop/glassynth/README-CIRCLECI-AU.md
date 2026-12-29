# Alternative native macOS build – CircleCI
This is an optional unvalidated Alpha build on a **native Apple Silicon Mac M4 Pro**; Windows VST3 and existing GitHub Actions remain unchanged. No Intel plugin is built. It uses Xcode 26.4.1, the same pinned JUCE release, and targets ARM64 with deployment target macOS 12.0. It checks the component FourCCs, architecture and signature. It deliberately omits host validation (auval, pluginval and JUCE host smoke), per the Alpha build-only request.

## Running
Connect the public repository konradsobotadha-coder/dream-synth-os to a CircleCI Free plan organization, with permission only to this repository. Select the branch alpha-0.5.0-au-circleci and the config at .circleci/config.yml. Start one workflow. No paid plan or credit purchase is required by this config; check the account's free credit balance and resource availability before running.

On success the artifact is Dream-Synth-0.5.0-macOS-arm64-AU-UNVALIDATED.zip under the job's Artifacts tab. Unzip and install the .component under ~/Library/Audio/Plug-Ins/Components. The package is ad-hoc signed, not notarized. Do not treat it as validated until it is actually tested on macOS.

No new credentials, tokens, billing or upload of private files are needed in the repository.

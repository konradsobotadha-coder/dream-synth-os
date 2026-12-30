# Preset Manager (0.7.2 alpha)

See the root README and launcher README. The plugin uses an opt-in local mailbox in the user's home directory, not direct audio-thread I/O or a second USB port owner. The Python launcher exposes token-protected loopback-only requests to the existing Web MIDI editor, which is the only USB owner. Confirm the selected device and bank in the browser, then refresh in the plugin. The plugin captures the current sound when SEND TO DEVICE is first clicked and sends that snapshot only after CONFIRM SEND.

Compatibility: Dream Synth OS 0.7.1, verified matching LLFX binaries (hybrid v2), Windows VST3 or macOS AU. If host sandbox prevents the mailbox path or browser polling is throttled, use manual JSON flow. No firmware flash or automatic recall. No background transfer until explicitly enabled. Hardware-specific metadata is not copied into the DAW. Native preset validation is not a real-time DSP measurement.

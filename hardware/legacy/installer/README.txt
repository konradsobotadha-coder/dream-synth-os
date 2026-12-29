DREAM SYNTH OS ALPHA 0.5.1 - LEGACY / WINDOWS 11

This is an engineering alpha installer: all included firmware and preset
modules have passed the strict emulator and synthetic OTA tests. It has not
yet been run against a physical pedal. Do not use it just before a concert.

1. Unzip the complete artifact.
2. Connect the powered BlackBox Legacy via USB-C data cable. Close the original
   COMPUTE editor, DAWs and other MIDI applications. Other MIDI ports may remain connected.
3. Run DreamSynth-Installer.exe (unsigned alpha). Keep its console open.
   The launcher starts a loopback-only local web server and opens the default
   browser. If necessary copy the displayed address into Chrome or Edge.
4. Click POLACZ USB, grant MIDI SysEx access, select the BlackBox MIDI input
   and output, then click SPRAWDZ POLACZENIE. Check the device profile.
5. Click INSTALUJ DREAM SYNTH. Choose a private local folder for a new full
   device backup. Wait for the in-page confirmation panel after the verified
   backup is saved, then click POTWIERDZ AKTUALIZACJE to start writing.
6. Keep pedal power and USB connected until the installer verifies firmware,
   all six effect modules, and nine presets. Select and test every preset.

The installer refuses non-Legacy, unknown builds, other NOR profiles, conflicts
and insufficient space. It does not erase existing banks or replace conflicting
modules. It adds a DREAM SYNTH bank. Writes target only the verified selected pair.
During reboot, do not connect or disconnect any other MIDI devices.
The candidate retains the COMPUTE protocol identity for compatibility.
No telemetry, no Internet server, no upload of your backup.

If interrupted: do NOT repeatedly power-cycle, attempt unrelated images or
delete your original backup. Keep the console and read its status. If the
candidate application returned, reconnect and rerun: matching resources are
skipped after byte-for-byte readback. If a loader remains, pause and use the
original COMPUTE recovery procedure with the exact original backup and known
firmware package. This alpha does not automatically resume a loader-only
connection; contact the project maintainer before recovery.

Read SOURCE.txt for the corresponding open-source code and upstream notices.

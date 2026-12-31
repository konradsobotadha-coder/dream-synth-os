#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Run only on an Apple Silicon test machine. Installs the freshly built AU into
# the current user's Components folder so the OS and both validators can load it.
set -euo pipefail
build_dir="${1:-build}"
temp_dir="${2:?pass a temporary directory}"
bundle="$build_dir/Glassynth_artefacts/Release/AU/Dream Synth.component"
archive="Dream-Synth-0.9.0-beta.1-macOS-arm64-AU.zip"
component_dir="$HOME/Library/Audio/Plug-Ins/Components"
installed="$component_dir/Dream Synth.component"
# CircleCI runners are disposable and may not expose the login user's GUI
# registrar. Install in the standard system AU directory there. Local runs
# and other runners retain the user-only installation.
system_install=0
if [[ "${CIRCLECI:-}" == true ]] && sudo -n true; then
    component_dir=/Library/Audio/Plug-Ins/Components
    installed="$component_dir/Dream Synth.component"
    system_install=1
fi
mkdir -p validation "$temp_dir/pluginval"
test "$(uname -m)" = arm64
test -d "$bundle"
plist="$bundle/Contents/Info.plist"
exe=$(/usr/libexec/PlistBuddy -c 'Print CFBundleExecutable' "$plist")
test "$(lipo -archs "$bundle/Contents/MacOS/$exe")" = arm64
/usr/libexec/PlistBuddy -c 'Print AudioComponents:0:type' "$plist" | grep -Fx aufx
/usr/libexec/PlistBuddy -c 'Print AudioComponents:0:subtype' "$plist" | grep -Fx GsYn
/usr/libexec/PlistBuddy -c 'Print AudioComponents:0:manufacturer' "$plist" | grep -Fx Glss
codesign --force --deep --sign - "$bundle"
codesign --verify --deep --strict "$bundle"
ditto -c -k --keepParent "$bundle" "$archive"
# Avoid overwriting a user's existing install during a local run.
if [[ -e "$installed" ]]; then
    echo "Remove or back up the existing Dream Synth.component before validation." >&2
    exit 1
fi
# Keep a clearly separated signed build-only candidate as a diagnostic
# artifact even if a headless OS cannot register the AU. Never move it to
# the validated release path unless all required validators succeed.
mkdir -p candidate
cp "$archive" candidate/Dream-Synth-0.9.0-beta.1-macOS-arm64-AU-BUILD-ONLY.zip
if [[ "$system_install" == 1 ]]; then sudo -n mkdir -p "$component_dir"; sudo -n ditto -x -k "$archive" "$component_dir"; else mkdir -p "$component_dir"; ditto -x -k "$archive" "$component_dir"; fi
codesign --verify --deep --strict "$installed"
test "$(lipo -archs "$installed/Contents/MacOS/$exe")" = arm64
# Bound native validators so a stalled AudioComponentRegistrar cannot burn
# a whole runner allocation. Validate the specific AU, not every installed AU.
bounded() {
    python3 - "$@" <<'PYCODE'
import os, signal, subprocess, sys
timeout=float(sys.argv[1])
command=sys.argv[2:]
print("Running:", " ".join(command), flush=True)
p=subprocess.Popen(command, start_new_session=True)
try:
    code=p.wait(timeout=timeout)
except subprocess.TimeoutExpired:
    print("TIMEOUT after", timeout, "seconds:", command[0], file=sys.stderr, flush=True)
    os.killpg(p.pid, signal.SIGTERM)
    try: p.wait(timeout=5)
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()
    code=124
sys.exit(code if code>=0 else 128-code)
PYCODE
}
# Direct identity-specific validation avoids unrelated system AUs.
# Freshly installed components can take a short time to register.
echo "Installed arm64 AU at $installed; validating specific component."
validated=0
for attempt in 1 2 3; do
    echo "auval attempt $attempt"
    if bounded 60 auval -v aufx GsYn Glss 2>&1 | tee "validation/auval-attempt-$attempt.log"; then
        if grep -q 'AU VALIDATION SUCCEEDED' "validation/auval-attempt-$attempt.log"; then
            cp "validation/auval-attempt-$attempt.log" validation/auval.log
            validated=1
            break
        fi
    fi
    sleep 3
done
if [[ "$validated" != 1 ]]; then
    echo "AU validation did not pass; only the separately labelled build-only candidate is retained." >&2
    exit 1
fi
echo "CoreAudio validation passed; loading AU through JUCE host."
bounded 180 ctest --test-dir "$build_dir" -C Release --output-on-failure --no-tests=error -R '^dream-au-smoke$' 2>&1 | tee validation/host-smoke.log
curl --fail --location --retry 3 --connect-timeout 15 --max-time 120 "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip" -o "$temp_dir/pluginval.zip"
ditto -x -k "$temp_dir/pluginval.zip" "$temp_dir/pluginval"
validator="$temp_dir/pluginval/pluginval.app/Contents/MacOS/pluginval"
test -x "$validator"
lipo "$validator" -verify_arch arm64
bounded 300 "$validator" --validate-in-process --strictness-level 5 --output-dir "$PWD/validation" "$installed" 2>&1 | tee validation/pluginval-console.log
grep -Eq '^[[:space:]]*SUCCESS[[:space:]]*$' validation/pluginval-console.log

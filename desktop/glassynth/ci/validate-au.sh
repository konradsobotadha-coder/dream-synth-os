#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Run only on an Apple Silicon test machine. Installs the freshly built AU into
# the current user's Components folder so the OS and both validators can load it.
set -euo pipefail
build_dir="${1:-build}"
temp_dir="${2:?pass a temporary directory}"
bundle="$build_dir/Glassynth_artefacts/Release/AU/Dream Synth.component"
archive="Dream-Synth-0.5.1-macOS-arm64-AU.zip"
component_dir="$HOME/Library/Audio/Plug-Ins/Components"
installed="$component_dir/Dream Synth.component"
mkdir -p validation "$temp_dir/pluginval" "$component_dir"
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
ditto -x -k "$archive" "$component_dir"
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
echo "Installed arm64 AU at $installed; validating specific component."
# A clean headless macOS runner can have a stale AudioComponentRegistrar
# immediately after copying a bundle. Refresh only this CI user's registrar.
if [[ "${CIRCLECI:-}" == true || "${GITHUB_ACTIONS:-}" == true ]]; then
    killall -TERM -u "$(id -un)" AudioComponentRegistrar 2>/dev/null || true
    sleep 3
fi
# Retry discovery failures only. Never retry (or waive) a real AU validation
# failure, and keep every attempt in the diagnostics artifact.
for attempt in 1 2 3 4; do
    echo "auval attempt $attempt"
    if bounded 180 auval -v aufx GsYn Glss 2>&1 | tee "validation/auval-attempt-${attempt}.log"; then
        cp "validation/auval-attempt-${attempt}.log" validation/auval.log
        grep -q 'AU VALIDATION SUCCEEDED' validation/auval.log
        break
    fi
    cp "validation/auval-attempt-${attempt}.log" validation/auval.log
    if [[ "$attempt" == 4 ]] || ! grep -Fq "didn't find the component" validation/auval.log; then
        exit 1
    fi
    sleep 5
done
echo "CoreAudio validation passed; loading AU through JUCE host."
bounded 180 ctest --test-dir "$build_dir" -C Release --output-on-failure --no-tests=error -R '^dream-au-smoke$' 2>&1 | tee validation/host-smoke.log
curl --fail --location --retry 3 --connect-timeout 15 --max-time 120 "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip" -o "$temp_dir/pluginval.zip"
ditto -x -k "$temp_dir/pluginval.zip" "$temp_dir/pluginval"
validator="$temp_dir/pluginval/pluginval.app/Contents/MacOS/pluginval"
test -x "$validator"
lipo -verify_arch arm64 "$validator"
bounded 300 "$validator" --validate-in-process --strictness-level 5 --output-dir "$PWD/validation" "$installed" 2>&1 | tee validation/pluginval-console.log
grep -Eq '^[[:space:]]*SUCCESS[[:space:]]*$' validation/pluginval-console.log

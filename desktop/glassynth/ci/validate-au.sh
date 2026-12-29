#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Run only on an Apple Silicon test machine. Installs the freshly built AU into
# the current user's Components folder so the OS and both validators can load it.
set -euo pipefail
build_dir="${1:-build}"
temp_dir="${2:?pass a temporary directory}"
bundle="$build_dir/Glassynth_artefacts/Release/AU/Dream Synth.component"
archive="Dream-Synth-0.5.0-macOS-arm64-AU.zip"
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
registered=0
for attempt in {1..10}; do
    auval -a > validation/au-list.log 2>&1 || true
    if grep -Eq 'aufx[[:space:]]+GsYn[[:space:]]+Glss' validation/au-list.log; then
        registered=1
        break
    fi
    sleep 3
done
if [[ "$registered" != 1 ]]; then
    cat validation/au-list.log
    echo "AU was not registered by CoreAudio" >&2
    exit 1
fi
auval -v aufx GsYn Glss 2>&1 | tee validation/auval.log
grep -q 'AU VALIDATION SUCCEEDED' validation/auval.log
ctest --test-dir "$build_dir" -C Release --output-on-failure --no-tests=error -R '^dream-au-smoke$' 2>&1 | tee validation/host-smoke.log
curl --fail --location --retry 3 "https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip" -o "$temp_dir/pluginval.zip"
ditto -x -k "$temp_dir/pluginval.zip" "$temp_dir/pluginval"
validator="$temp_dir/pluginval/pluginval.app/Contents/MacOS/pluginval"
test -x "$validator"
lipo -verify_arch arm64 "$validator"
"$validator" --validate-in-process --strictness-level 5 --output-dir "$PWD/validation" "$installed" 2>&1 | tee validation/pluginval-console.log
grep -Eq '^[[:space:]]*SUCCESS[[:space:]]*$' validation/pluginval-console.log

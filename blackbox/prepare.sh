#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
project="$(cd "$(dirname "$0")/.." && pwd)"
target="$(cd "${1:?pass pinned upstream checkout}" && pwd)"
expected=23885f19286eef30035b66c9f0d6328b8d5dde8d
test "$(git -C "$target" rev-parse HEAD)" = "$expected"
test -z "$(git -C "$target" status --porcelain --untracked-files=no)"
cp -a "$project/blackbox/native/." "$target/"
cp -a "$project/modules/pedal-effects/." "$target/modules/pedal-effects/"
cp -a "$project/blackbox/web/." "$target/web/"
sed -i 's/^version=70$/version=71/' "$target/tools/build.sh"
cp "$project/blackbox/tests/installer-dream070.mjs" "$target/tests/"
cp "$project/blackbox/tests/test-dream-sync.mjs" "$target/tests/"
cp "$project/blackbox/tests/test-dream-provision.mjs" "$target/tests/"
cp "$project/blackbox/tests/test-dream-catalog.mjs" "$target/tests/"
cp "$project/dream-panel/test-standalone.mjs" "$target/tests/dream-standalone.mjs"
git -C "$target" add firmware sdk third_party tools Makefile modules
git -C "$target" -c user.name='Dream Synth build' -c user.email='build@example.invalid' commit -m 'Dream Synth OS 0.9.0-beta.2 native source'

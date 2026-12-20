#!/usr/bin/env bash
set -euo pipefail

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

output="$(
  printf 'mkdir target\nln target alias\nrm target\ncd alias\nsave %s/state.txt\nload %s/state.txt\nls\ncd alias\nexit\n' "$tmp_dir" "$tmp_dir" | ./vfs
)"

grep -q "Symlink is not a directory." <<<"$output"
grep -q "File system loaded" <<<"$output"
grep -q "alias -> (null)" <<<"$output"

printf 'malformed image\n' > "$tmp_dir/bad-image.txt"
bad_output="$(printf 'load %s/bad-image.txt\npwd\nexit\n' "$tmp_dir" | ./vfs)"
grep -q "Invalid or corrupted file system image" <<<"$bad_output"
grep -q "> /" <<<"$bad_output"

echo "VFS smoke tests passed."

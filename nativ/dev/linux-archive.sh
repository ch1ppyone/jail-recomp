#!/usr/bin/env bash
# Build from a fresh staging directory to exclude user data and stale files.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
name=JAIL-Linux-x86_64
dest=${1:-"$PWD"}
mkdir -p "$dest"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
root=$stage/$name
bash "$here/linux-install.sh" "$root"
unexpected=$(find "$root" \( -iname '*.pkg' -o -iname '*.pup' -o -iname '*.img' -o -iname work.bin -o -name game_host -o -name savedata0 -o -name dump \) -print -quit)
if [[ -n $unexpected ]]; then
  echo "Unexpected game data in staging area" >&2
  exit 1
fi
tar --owner=0 --group=0 --exclude=__pycache__ --exclude='*.pyc' --exclude=.DS_Store -C "$stage" -cf - "$name" | gzip -1 > "$dest/$name.tar.gz"
(cd "$dest" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")

#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
swiftc make-icons.swift -o "$work/export"
"$work/export"
mkdir -p "$work/car" "$work/JAIL.iconset"
xcrun actool "$PWD/JAIL.icon" --platform macosx --minimum-deployment-target 12.0 --target-device mac --app-icon JAIL --output-partial-info-plist "$work/info.plist" --compile "$work/car"
cp "$work/car/Assets.car" Assets.car
for base in 16 32 128 256 512; do
  for density in 1 2; do
    size=$((base*density))
    suffix=""
    if [[ $density == 2 ]]; then suffix=@2x; fi
    sips -z "$size" "$size" icon-macos-1024.png --out "$work/JAIL.iconset/icon_${base}x${base}${suffix}.png" >/dev/null
  done
done
iconutil -c icns "$work/JAIL.iconset" -o JAIL.icns

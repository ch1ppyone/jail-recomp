#!/usr/bin/env bash
# Build the signed release APK and stage it with its checksum.
#
#   scripts/release_apk.sh v0.1.5-rc2
#
# Use JAIL_KEYSTORE_DIR or the ignored data/keystore/ directory.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/scripts/android_env.sh"
TAG="${1:?usage: scripts/release_apk.sh vX.Y.Z}"
PROPS="${JAIL_KEYSTORE_DIR:-$ROOT/../data/keystore}/keystore.properties"

if [ ! -f "$PROPS" ]; then
    echo "missing $PROPS: the release APK would be unsigned" >&2
    echo "set JAIL_KEYSTORE_DIR to the existing release keystore directory" >&2
    exit 1
fi

cd "$ROOT"
python3 -B scripts/gen_language_pins.py --check
./gradlew :app:assembleRelease

APK="$ROOT/app/build/outputs/apk/release/app-release.apk"
[ -f "$APK" ] || { echo "no release APK at $APK" >&2; exit 1; }

SIGNER=$(find "$ANDROID_SDK/build-tools" -name apksigner -type f 2>/dev/null | sort -V | tail -1)
[ -x "$SIGNER" ] || { echo "apksigner not found" >&2; exit 1; }
# Android requires the same signer as the installed v0.1.4.
EXPECTED=b3dc6c2b118a251b97c213f51ecd8db6d61393fd7c6860936172f116ceaec1a1
CERT=$("$SIGNER" verify --print-certs "$APK" | awk '/^Signer #[0-9]+ certificate SHA-256 digest:/ {print $NF}')
[ "$CERT" = "$EXPECTED" ] || { echo "APK signer differs from v0.1.4" >&2; exit 1; }

OUT="$ROOT/../nativ/build/release/$TAG"
mkdir -p "$OUT"
DEST="$OUT/JAIL-$TAG-android-arm64.apk"
cp -f "$APK" "$DEST"

if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$DEST" | tee "$OUT/android-sha.txt"
else
    shasum -a 256 "$DEST" | tee "$OUT/android-sha.txt"
fi
echo "staged: $DEST"

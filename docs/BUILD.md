# Building JAIL Recompiled

## macOS

### Requirements

- Mac with Apple Silicon, macOS 12 or newer
- Apple Command Line Tools (`xcode-select --install`)
- Python 3 with `venv`
- [Homebrew](https://brew.sh) — recommended, used to install missing `cmake`
  and `ninja`
- about 5 GB of free disk space for the decrypted game and the build.

From the repository root, run `./JAIL-PyQt.command` and select your files in Installation. Build the game before preparing the Android port.

### Building release packages

From `nativ/`, after building the platform toolchains:

```sh
./dev/release.sh v0.1.4 mac windows
```

The script writes packages and `SHA256SUMS` to `nativ/build/release/<tag>/`.
Windows is included in the desktop release. To build the separate experimental
Linux archive on x86-64 Linux, run these commands from `nativ/` with the
launcher Python environment available.

```sh
bash runtime/platform/linux/setup-toolchain.sh
bash dev/linux-archive.sh build/linux
```

Release builds must be made from an exact, clean tag. Publishing is a separate
step; the script prints the `gh release create` command but does not publish
anything automatically.

## Android

### Requirements

- everything from the macOS section, with a completed game build
- [Android Studio](https://developer.android.com/studio) or the command-line
  SDK with:
  - Android SDK Platform 35, Platform-Tools and Build-Tools
  - NDK `28.2.13676358`
  - CMake `3.31.6`
- JDK 17 (`brew install openjdk@17`)
- an arm64 Android 10+ phone, or an emulator, with Vulkan.

The Gradle wrapper is included. SDL3 3.4.10 and FFmpeg 7.1.1 are downloaded and
built by the scripts.

### Build the APK

```sh
cd android
scripts/build_android.sh               # with video playback
scripts/build_android.sh --no-ffmpeg   # faster build, no video
```

The APK appears in `android/app/build/outputs/apk/debug/app-debug.apk`.

### Release build (signed)

Release APKs are signed with a key kept outside the repository, in
`data/keystore/` (ignored by Git). Create it once and keep it safe: every
update must carry the same signature.

```sh
cd android
scripts/release_apk.sh v0.1.4
```

The script builds `assembleRelease`, verifies the signature, stages
`nativ/build/release/v0.1.4/JAIL-v0.1.4-android-arm64.apk` and writes its
SHA-256. `versionCode` and `versionName` live in `android/app/build.gradle`.

An APK signed with a different key (for example an older debug build) cannot
be updated in place: uninstall it once, then install the release build.


[Back to the project](../README.md)

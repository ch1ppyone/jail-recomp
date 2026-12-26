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
./dev/release.sh v0.1.5 mac windows
```

The script writes packages and `SHA256SUMS` to `nativ/build/release/<tag>/`.
Windows is included in the desktop release. To build the separate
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

### Language packs

Desktop and Android share the ZIPs in [languages-v2](https://github.com/ch1ppyone/jail-recomp/releases/tag/languages-v2). When changing pack metadata in `src/launcher/language_packs.py`, regenerate the Android table and check it before building. Run the first command only when updating the pins.

```sh
cd android
python3 -B scripts/gen_language_pins.py
python3 -B scripts/gen_language_pins.py --check
```

The check compares the release tag, file list, archive names, byte counts and SHA-256 values with the Android installer. Keep the ZIPs separate from the APK.

### Offline release build

From `android/`, the wrapper can build offline once Gradle 8.11.1, Android Gradle Plugin 8.7.3, the SDK and the build dependencies are cached. Use the existing SDL3 Android libraries and Java sources, FFmpeg libraries, generated game C files and the eight runtime images in `app/src/main/assets/`. The project targets `arm64-v8a`, compiles against API 35 and targets API 34 with a minimum API of 26. Actual play requires Vulkan.

```sh
source scripts/android_env.sh
python3 -B scripts/gen_language_pins.py --check
./gradlew --offline :app:assembleRelease
```

Override `NATIV_ROOT`, `GAME_RECOMP_DIR`, `SDL3_ROOT` or `FFMPEG_ROOT` if those inputs live elsewhere. By default they point to the sibling `nativ/` tree, its generated `dump/decrypted/PCSG00615/recomp` directory and the two libraries under `android/third_party/`. Keep SDL's Java sources at `android/third_party/sdl3-src/`. Without signing configuration, Gradle produces `app/build/outputs/apk/release/app-release-unsigned.apk`. This file needs a signature before installation.

### Signed Android release

The official package ID is `dev.ch1ppy.jail`. For v0.1.5, check that `android/app/build.gradle` sets `versionName "0.1.5"` and a higher `versionCode` than the previous build. An in-place update requires the same signing identity as v0.1.4. Set `JAIL_KEYSTORE_DIR` to the existing release directory containing `keystore.properties` and its referenced keystore. The default is the repository's ignored `data/keystore/` directory. Keep both files out of source control and build artifacts.

From `android/`, with the existing release configuration available, run the following.

```sh
export JAIL_KEYSTORE_DIR="/path/to/existing/release-keystore"
python3 -B scripts/gen_language_pins.py --check
scripts/release_apk.sh v0.1.5
```

The script verifies the signature and stages `JAIL-v0.1.5-android-arm64.apk` and a checksum under `nativ/build/release/v0.1.5/`. For a fully cached build you can also export the same variable before running the offline Gradle command.

Before distributing the update, compare the public certificate with the official [v0.1.4 APK](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-android-arm64.apk). With the previous APK in the current directory and Android Build Tools on `PATH`, run both checks.

```sh
apksigner verify --verbose --print-certs JAIL-v0.1.4-android-arm64.apk
apksigner verify --verbose --print-certs app/build/outputs/apk/release/app-release.apk
```

Both APKs must verify and report the same signer certificate SHA-256, `b3dc6c2b118a251b97c213f51ecd8db6d61393fd7c6860936172f116ceaec1a1`. A separately signed test build needs a different application ID to coexist with the official release. Uninstalling an app can erase its local saves.

[Back to the project](../README.md)

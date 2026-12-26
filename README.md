<div align="center">

<img src="docs/images/logo.png" width="310" alt="Tokyo Ghoul JAIL Recompiled">

# Tokyo Ghoul: JAIL — Recompiled

**The Japanese PS Vita visual novel and card RPG, running natively on desktop and Android.**

[![Prerelease](https://img.shields.io/badge/prerelease-v0.1.5--rc2-12689a?style=flat-square&logo=github)](https://github.com/ch1ppyone/jail-recomp/releases/tag/v0.1.5-rc2)
[![Release](https://img.shields.io/badge/release-v0.1.4-b71b38?style=flat-square&logo=github)](https://github.com/ch1ppyone/jail-recomp/releases/tag/v0.1.4)
[![Hybrid HD](https://img.shields.io/badge/Hybrid_HD-4%C3%97-12689a?style=flat-square)](#hybrid-hd)
![Title ID](https://img.shields.io/badge/PCSG00615-Japan_1.00-343943?style=flat-square)
[![AI-assisted](https://img.shields.io/badge/AI--assisted-7950f2?style=flat-square)](#ai-usage--contribution-policy)

<sub>Unofficial, non-commercial fan project · [Credits and rights](#credits-and-rights)</sub>

[Downloads](#downloads) · [Quick start](#quick-start) · [Languages](#game-languages) · [PS Vita](#ps-vita) · [HD comparison](#hybrid-hd) · [Gallery](#gallery) · [Controls](#controls-and-saves) · [Build guide](docs/BUILD.md) · [AI policy](#ai-usage--contribution-policy)

</div>

> **AI-assisted development:** This project was developed with extensive assistance from AI coding tools, including OpenAI Codex.
>
> **Experimental project:** This project is an experiment exploring how far AI-assisted reverse engineering, game recompilation, and software development can go.

## Downloads

**[v0.1.5-rc2](https://github.com/ch1ppyone/jail-recomp/releases/tag/v0.1.5-rc2) · Prerelease**

Choose your platform, install your Japanese game once and pick a [game language](#game-languages). For an original PS Vita, go straight to the [offline patcher](#ps-vita).

| Platform | Download | First launch |
| --- | --- | --- |
| **macOS** · Apple Silicon | [DMG · 238 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-mac.dmg) | Drag the app into Applications. Install Apple's Command Line Tools with `xcode-select --install`. |
| **Windows** · x64 | [ZIP · 470 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-windows.zip) | Extract the whole folder and open `Tokyo Ghoul JAIL.exe`. |
| **Linux** · x86-64, experimental | [tar.gz · 428 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-linux-x86_64.tar.gz) | Extract and run `./"Tokyo Ghoul JAIL"`. See the [Linux notes](nativ/dev/Linux-Experimental.txt). |
| **Android** · arm64-v8a | [Signed APK · 17.6 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-android-arm64.apk) | Install the APK on a Vulkan-capable device. |

[SHA-256 checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/SHA256SUMS) · [Release notes](RELEASE_NOTES-v0.1.5.md) · [Language packs](https://github.com/ch1ppyone/jail-recomp/releases/tag/languages-v2) · [Hybrid HD 4× · 654 MB](#hybrid-hd) · [All versions](https://github.com/ch1ppyone/jail-recomp/releases)

<details>
<summary><b>Stable release · v0.1.4</b></summary>

[macOS](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-mac.dmg) · [Windows](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-windows.zip) · [Linux](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-linux-x86_64.tar.gz) · [Android](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-android-arm64.apk) · [Checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/SHA256SUMS) · [Release notes](RELEASE_NOTES-v0.1.4.md)

Use v0.1.5-rc2 for the nine optional localizations and desktop PS Vita export.

</details>

## Quick start

> [!IMPORTANT]
> You need your own Japanese copy of **PCSG00615 v1.00**, a matching licence and Vita firmware. Keep these files private.

1. Locate your original `.pkg`, matching `work.bin` and `PSVUPDAT.PUP`. Desktop also accepts a matching 512-byte `.rif`. Allow about 5 GB of free space on desktop or 3 GB on Android.
2. On desktop, open **Installation**, choose the files and select **Install game**. The first build can take several minutes. Later launches reuse the native executable. On Android, follow the file picker prompts and wait for installation to finish.
3. Start in Japanese or [install a localization](#game-languages), then select **Play**. Desktop presets include **Classic** for the original resolution and **HD** for 2× rendering. The optional texture pack works independently of render scale.

**Updating an existing installation** · Back up your [user library](#user-library). On desktop, install the new app or extract the archive to a clean folder. Keep your library and choose **Installation → Rebuild game** once. On Android, install the signed APK over v0.1.4. Both versions use the same signing certificate. Uninstalling the app can remove local data.

## Game languages

Japanese is included. Each optional localization covers game text and menus. Voices, movies, TV news and street signs retain the Japanese originals. The desktop launcher has its own interface language.

| Platform | Download in the app | Install offline |
| --- | --- | --- |
| **Desktop** | Open **Audio and text → Game language**, select a language and click **Download language pack**. | Choose **Install ZIP** and select the matching archive below. |
| **Android** | After installing the game, tap **Game language**, choose a language and tap **Download**. Allow **180 MB** free for each installation. | Tap **Import ZIP** and select the same archive used on desktop. |

Leave the ZIP compressed. The app verifies the archive and builds localized files from your installation. Your Japanese files stay intact. To switch back, choose **日本語**. Changing languages takes effect on the next launch and requires no rebuild. On desktop, **F10 → Dialogue → Game language** also sets the language for the next launch. Use the launcher to install missing packs.

**Offline downloads** · [All nine ZIPs](https://github.com/ch1ppyone/jail-recomp/releases/tag/languages-v2) · [SHA-256 checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/SHA256SUMS)

[English](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-EN-desktop-v2.zip) · [Русский](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-RU-desktop-v2.zip) · [Português do Brasil](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-PT-BR-desktop-v2.zip) ·
[Español](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-ES-desktop-v2.zip) · [Français](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-FR-desktop-v2.zip) · [Deutsch](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-DE-desktop-v2.zip) ·
[Italiano](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-IT-desktop-v2.zip) · [简体中文](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-ZH-CN-desktop-v2.zip) · [한국어](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-KO-desktop-v2.zip)

## PS Vita

[**Offline patcher · ZIP, 87 MB**](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Patcher-v2.zip) · [All ten guides in one PDF](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-ALL.pdf) · [Checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/SHA256SUMS)

Use one of these methods to make a rePatch ZIP for your copy of **PCSG00615 v1.00**.

- **Offline patcher** · Extract the kit and keep `Start.html` beside `Guide.pdf`. Open `Start.html` in a recent desktop version of Chrome or Edge. Choose a language and a folder containing the readable, decrypted Japanese files. The patcher finds `USRDIR` automatically. Select **Build patch** and **Save ZIP**.
- **Update an older patch** · In the offline patcher, select an unmodified R1 or Russian R7 ZIP. It detects the language and can update that same language without the game folder.
- **Desktop export** · Install your localization in the RC2 launcher and select **Audio and text → Game language → Export for PS Vita**. Save the verified ZIP. Android uses the desktop language packs and has no Vita export button.

Close the game, back up your saves and move the previous patch to a safe place. With rePatch enabled, extract the generated ZIP and copy `rePatch/PCSG00615` to `ux0:rePatch/PCSG00615`. Use one language at a time. To restore Japanese, move only that title's patch folder out of rePatch. The desktop language ZIP is an input for the launcher and cannot be copied directly to the console.

**Individual PDF guides**

[English](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-EN.pdf) · [Русский](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-RU.pdf) · [Português do Brasil](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-PT-BR.pdf) · [Español](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-ES.pdf) · [Français](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-FR.pdf) · [Deutsch](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-DE.pdf) · [Italiano](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-IT.pdf) · [简体中文](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-ZH-CN.pdf) · [한국어](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-KO.pdf) · [日本語](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-JA.pdf)

Vita3K tests covered startup, saving and loading. The rePatch plugin still needs testing on a physical PS Vita.

## Hybrid HD

> **HD Texture Pack Disclosure:** The optional HD texture pack was created using AI-assisted upscaling and image processing of the original game textures. It is an experimental visual enhancement, not a replacement of the original artistic work. All rights to the underlying artwork remain with their respective rights holders. The original textures remain available.

| Original | Hybrid HD 4× |
| :---: | :---: |
| [![Original scene](docs/images/scene-original.jpg)](docs/images/scene-original.jpg) | [![Same scene with Hybrid HD](docs/images/scene-hd.jpg)](docs/images/scene-hd.jpg) |
| [![Original facial detail](docs/images/detail-original.jpg)](docs/images/detail-original.jpg) | [![Facial detail with Hybrid HD](docs/images/detail-hd.jpg)](docs/images/detail-hd.jpg) |

<details>
<summary>Watch the animated comparison</summary>

![Moving divider showing Hybrid HD on the left and original textures on the right](docs/images/hd-preview.gif)

</details>

The optional pack replaces **2,396 textures** across backgrounds, characters, scenes, menus and effects. It leaves movies, text and audio unchanged. Allow **7 GB free on desktop** or **1.5 GB on Android** after installing the game.

| Method | Steps |
| --- | --- |
| In the launcher | Open **Hybrid HD** and choose **Download Hybrid HD** on desktop or **Download** on Android. |
| Offline | [Download the ZIP](https://github.com/ch1ppyone/jail-recomp/releases/download/hd-4x-v1/JAIL-Hybrid-HD-4x-v1.zip), then choose **Hybrid HD → Install ZIP** on desktop or **Hybrid HD → Import ZIP** on Android. Leave the archive compressed. |

On desktop, enable **Hybrid HD textures** and save. On Android, select **Hybrid HD**. Start the game. To return to the original artwork, disable the pack and restart the game.

<details>
<summary><b>Image quality, verification and removal</b></summary>

Real-ESRGAN Anime 6B handles character art and x4plus handles backgrounds. In 48 scenes, segmentation masks combine both passes. Illustrations use WebP quality 94 for distribution. UI and effects use lossless WebP. The installed textures preserve the original alpha channels.

The desktop launcher verifies the [archive size and SHA-256](https://github.com/ch1ppyone/jail-recomp/releases/tag/hd-4x-v1), converts the images to PNG in a temporary directory and moves the finished pack to `textures/JAIL-Hybrid-HD`. Existing folders are never overwritten.

To remove the pack, disable it and close the game. On desktop, move `JAIL-Hybrid-HD` out of the textures folder. Android uses WebP directly and offers a removal option in **Hybrid HD**.

</details>

## Gallery

| Platform | Launcher | Story | Card battle |
| :--- | :---: | :---: | :---: |
| **Desktop** | [![Desktop graphics presets](docs/images/desktop-014.png)](docs/images/desktop-014.png) | [![Japanese dialogue on Linux at 1280×800](docs/images/linux-story-014.png)](docs/images/linux-story-014.png) | [![Mouse selection in combat](docs/images/card-battle.jpg)](docs/images/card-battle.jpg) |
| **Android** | [![Android launch screen](docs/images/android-launcher-014.png)](docs/images/android-launcher-014.png) | [![Japanese dialogue with touch controls](docs/images/android-story-gamepad.png)](docs/images/android-story-gamepad.png) | [![Side panel controls in combat](docs/images/android-panels.jpg)](docs/images/android-panels.jpg) |

## Controls and saves

| Desktop shortcut | Action |
| --- | --- |
| **F10** | Open picture, audio and input settings during play |
| **F5** | Back up progress already written to disk |
| **F9** | Open save history |

Use **Controls** to rebind keys. The desktop launcher also offers **Saves** for managing backups outside the game.

**Desktop RC2** · The game uses its original screens for profile creation, saving and loading. On an ultrawide monitor, select **21:9** or **32:9** in the launcher or with **F10**. The original 16:9 picture stays centered between black bars.

**Android** · Choose **Over game** or **Side panels**. Connecting a gamepad hides touch controls and expands the game. Disconnecting it restores the previous layout.

**Linux** · Choose **Handheld / 16:10** for a fullscreen 60 FPS target with 2× rendering, FXAA and 4× anisotropic filtering. LB/RB switch launcher tabs and Start launches the game. Pass `--no-pad` to disable launcher controller handling.

### User library

| User library | Default location |
| --- | --- |
| macOS | `~/Library/Application Support/TokyoGhoulJAIL/JAIL` |
| Windows | `%LOCALAPPDATA%\TokyoGhoulJAIL\JAIL` |
| Linux | `${XDG_DATA_HOME:-~/.local/share}/TokyoGhoulJAIL/JAIL` |

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Play is disabled | Open Installation, check that the licence matches PCSG00615 and inspect the build log. |
| Slow rendering | Try 1× render scale. Check the GPU driver if the session log reports software rendering. |
| HD verification fails | Use the linked v1 ZIP intact. Check free space and retry. Move an incomplete older pack out of the textures folder before installing again. |
| Linux window fails to open | Check Vulkan drivers, X11 or XWayland and Qt xcb dependencies. Debian may require `libxcb-cursor0`. |

For RC2, Windows and Linux passed package and content checks. Native gameplay on these platforms is still unverified for this candidate. An Android emulator accepted the signed update over v0.1.4. Physical Android devices still need gameplay and performance testing.

An earlier Linux build was tested on Debian x86-64 under Docker with Xvfb, Openbox and Mesa software Vulkan. The test covered local compilation, launcher navigation with a virtual controller, repeat startup and a Japanese story scene at 1280×800. Steam Deck hardware, sound, suspend and performance still need testing.

When [reporting an issue](https://github.com/ch1ppyone/jail-recomp/issues), include your OS, GPU, release version, active preset and steps to reproduce it. Remove personal paths and never attach game files, firmware, licences or keys.

## Development

Desktop builds translate the game’s ARMv7 code to C and compile it locally with a Vita-compatible runtime. Android prepares the game on the phone and uses the runtime images included in the APK.

The [build guide](docs/BUILD.md) covers desktop packaging, Android prerequisites and signing. The [runtime documentation](nativ/docs/architecture.md) describes the recompiler and runtime. Game-specific settings live in [the PCSG00615 pack](nativ/packs/PCSG00615/pack.toml).

## AI Usage & Contribution Policy

This project openly embraces AI-assisted development, including reverse engineering, code generation, debugging, optimization, documentation, and tooling.

Both human-written and AI-assisted contributions are welcome, provided they:

- Are properly tested and reviewed.
- Respect third-party licenses and attribution requirements.
- Do not redistribute proprietary game code or assets without authorization.
- Are maintainable and do not introduce unnecessary complexity.

Contributors are responsible for the quality and correctness of their submissions, regardless of the tools used.

**We judge contributions by their quality, functionality, and reliability — not by whether they were written by hand or with AI assistance.**

## Credits

- **[Luufen/nativ](https://github.com/Luufen/nativ)** (GPL-2.0-or-later) —
  Vita runtime, static recompiler, decryption pipeline and launcher tooling.
  Included in `nativ/`.
- **[Project Nativ](https://github.com/TheLostPantheon/nativ)** — community
  project that Luufen/nativ is forked from; original runtime and tooling.
- **[PersonaDancingRecomp](https://github.com/Ecstatic-Magician/PersonaDancingRecomp)**
  by Ecstatic-Magician — Vita runtime work merged into the nativ lineage.
- **[Vita3K](https://github.com/Vita3K/Vita3K)** — Vita hardware and
  system-module reference; `SceSelf`, PKG, PUP and NID handling in
  `nativ/decrypt/`.
- **[VitaSDK / vita-headers](https://github.com/vitasdk/vita-headers)** — NID
  database used to name imported functions.
- **[pkg2zip](https://github.com/mmozeiko/pkg2zip)** — PKG container format
  reference.
- **[psvpfstools](https://github.com/motoharu-gosuto/psvpfstools)** and
  **[Vita3K psvpfsparser](https://github.com/Vita3K/psvpfsparser)** — PFS
  decryption reference.
- **[TeamMolecule sceutils](https://github.com/TeamMolecule/sceutils)** — key
  values and SELF/PUP handling reference.
- **[SDL3](https://github.com/libsdl-org/SDL)** — window, input, audio and GPU
  platform layer on macOS and Android.
- **[Dear ImGui](https://github.com/ocornut/imgui)** (MIT) — runtime overlay.
- **[AMD FidelityFX SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK)**
  (MIT) — FSR 3.1 upscaler shaders.
- **[FFmpeg](https://ffmpeg.org)** (LGPL-2.1-or-later) — H.264 and AAC decoding.
- **[SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross)** (Apache-2.0) —
  shader translation on macOS.
- **[Capstone](https://github.com/capstone-engine/capstone)** (BSD-3-Clause) —
  ARM disassembly in the analysis tools.
- **[PyCryptodome](https://www.pycryptodome.org)** (BSD-2-Clause; parts public
  domain) — AES and key handling in the local pipeline.
- **[PyQt6](https://www.riverbankcomputing.com/software/pyqt/)** (GPL-3.0) —
  launcher interface.
- **[Kenney Input Prompts](https://kenney.nl/assets/input-prompts)** (CC0 1.0) —
  controller button icons.
- **[Outfit font](https://fonts.google.com/specimen/Outfit)** (SIL OFL 1.1) —
  bundled UI font.

Project-specific work — JAIL title pack, launchers, macOS and Android ports,
build tooling and documentation: **[ch1ppyone](https://github.com/ch1ppyone)**.

Full component terms are in `LICENSE`, `nativ/LICENSE`, `nativ/THIRD_PARTY.md`
and alongside the vendored third-party sources.

## Credits and rights

**Tokyo Ghoul: JAIL Recompiled** is an independent, non-commercial fan project. It has no affiliation with or endorsement from Sui Ishida, Shueisha, the Tokyo Ghoul Production Committee, Bandai Namco Entertainment, Sony Interactive Entertainment or any other rights holder.

- **Tokyo Ghoul** © Sui Ishida / Shueisha · Tokyo Ghoul Production Committee (©石田スイ／集英社・東京喰種製作委員会)
- **Tokyo Ghoul: JAIL** © 2015 Bandai Namco Entertainment Inc.

All rights to the original game, characters, artwork, music, dialogue, logos and trademarks remain with their respective owners. The software licences in this repository grant no rights to those materials.

The original game package, licence and firmware must be supplied by the player. The desktop release builds locally. Android includes compiled runtime images. The optional artwork pack is distributed separately.

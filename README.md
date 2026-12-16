<div align="center">

<img src="docs/images/logo.png" width="310" alt="Tokyo Ghoul JAIL Recompiled">

# Tokyo Ghoul: JAIL — Recompiled

**The Japanese PS Vita visual novel and card RPG, running natively on desktop and Android.**

[![Release](https://img.shields.io/badge/release-v0.1.4-b71b38?style=flat-square&logo=github)](https://github.com/ch1ppyone/jail-recomp/releases/tag/v0.1.4)
[![Hybrid HD](https://img.shields.io/badge/Hybrid_HD-4%C3%97-12689a?style=flat-square)](#hybrid-hd)
![Title ID](https://img.shields.io/badge/PCSG00615-Japan_1.00-343943?style=flat-square)
[![AI-assisted](https://img.shields.io/badge/AI--assisted-7950f2?style=flat-square)](#ai-usage--contribution-policy)

<sub>Unofficial, non-commercial fan project · [Credits and rights](#credits-and-rights)</sub>

[Downloads](#downloads) · [Quick start](#quick-start) · [HD comparison](#hybrid-hd) · [Gallery](#gallery) · [Controls](#controls-and-saves) · [Build guide](docs/BUILD.md) · [AI policy](#ai-usage--contribution-policy)

</div>

> **AI-assisted development:** This project was developed with extensive assistance from AI coding tools, including OpenAI Codex.
>
> **Experimental project:** This project is an experiment exploring how far AI-assisted reverse engineering, game recompilation, and software development can go.

## Downloads

| Platform | Architecture | Download v0.1.4 | Launch |
| --- | --- | --- | --- |
| **macOS** | Apple Silicon | [DMG · 290 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-mac.dmg) | Drag the app into Applications |
| **Windows** | x64 | [ZIP · 446 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-windows.zip) | Extract all files, then open `Tokyo Ghoul JAIL.exe` |
| **Linux** · Experimental | x86-64 | [tar.gz · 429 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-linux-x86_64.tar.gz) | Extract and run `./"Tokyo Ghoul JAIL"` · [Notes](nativ/dev/Linux-Experimental.txt) |
| **Android** | arm64 | [APK · 17.5 MB](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/JAIL-v0.1.4-android-arm64.apk) | Install on a Vulkan-capable device |

[**Optional Hybrid HD 4× · 654 MB**](#hybrid-hd)　·　[Checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.4/SHA256SUMS)　·　[Release notes](RELEASE_NOTES-v0.1.4.md)　·　[All versions](https://github.com/ch1ppyone/jail-recomp/releases)

> [!IMPORTANT]
> Bring your own Japanese copy of **PCSG00615 v1.00**, matching licence and Vita firmware. Keep these files private.

## Quick start

1. **Prepare your files.** Locate your original `.pkg`, matching `work.bin` and `PSVUPDAT.PUP`. Desktop also accepts a matching 512-byte `.rif`. Allow about 5 GB of free space on desktop or 3 GB on Android.
2. **Install the game.** On desktop, open **Installation**, choose the files and select **Install game**. On macOS, install Apple's Command Line Tools with `xcode-select --install` first. On Android, follow the file picker prompts.
3. **Choose a preset and play.** The first desktop build can take several minutes. Later launches reuse the native executable. Start with **Classic** for the original resolution or **HD** for 2× rendering. The optional texture pack works independently of render scale.

<details>
<summary><b>Updating from v0.1.3</b></summary>

Back up your [user library](#user-library). Extract the desktop update into a clean directory, keep the existing user library and select **Installation → Rebuild game**. This applies runtime changes to the executable built from your copy. On Android, install the signed update over the previous release.

</details>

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

Linux was tested on Debian x86-64 under Docker with Xvfb, Openbox and Mesa software Vulkan. The test covered local compilation, launcher navigation with a virtual controller, repeat startup and a Japanese story scene at 1280×800. Steam Deck hardware, sound, suspend and performance still need testing.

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

# Tokyo Ghoul: JAIL Recompiled · v0.1.5-rc2

**Prerelease** · [macOS](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-mac.dmg) · [Windows](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-windows.zip) · [Linux](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-linux-x86_64.tar.gz) · [Android](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/JAIL-v0.1.5-rc2-android-arm64.apk) · [SHA-256 checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/v0.1.5-rc2/SHA256SUMS)

## What's new

- Japanese remains the default. Russian, English, Brazilian Portuguese, Spanish, French, German, Italian, Simplified Chinese and Korean are available as [optional localization packs](https://github.com/ch1ppyone/jail-recomp/releases/tag/languages-v2). The same ZIP works on desktop and Android.
- Russian R8 and the eight R2 editions retain Japanese TV news and street signs. The six Latin-script editions expand labels in menus, prompts and tutorials. Small status cells use icons. Voices and movies remain in Japanese.
- The game uses its original screens for profile creation, saving and loading. On desktop, **Saves**, **F5** and **F9** still provide backup history.
- On desktop, select **21:9** or **32:9** in the launcher or with **F10** to center the 16:9 picture between black side bars.
- Desktop can export a verified rePatch ZIP for PS Vita. The standalone [offline patcher](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Patcher-v2.zip) also works without the desktop app.

## Install or update

For a first installation, follow [Quick start](https://github.com/ch1ppyone/jail-recomp/blob/v0.1.5-rc2/README.md#quick-start) with your own Japanese game **PCSG00615 v1.00**, matching licence and Vita firmware.

**Desktop** · Close the game, back up your [user library](https://github.com/ch1ppyone/jail-recomp/blob/v0.1.5-rc2/README.md#user-library), install the new app or extract the archive into a clean folder and choose **Installation → Rebuild game** once. Keep your existing library.

**Android** · Install the signed arm64 APK over the project’s signed v0.1.4 release. The package ID and signing certificate are unchanged. A 64-bit ARM device with Vulkan is required. Back up your data before switching from a build signed with a different certificate.

## Choose a language

| Platform | After installing the Japanese game |
| --- | --- |
| Desktop | Open **Audio and text → Game language**, select a language and click **Download language pack** or **Install ZIP**. Wait for **Language pack installed**, then select **Play**. |
| Android | Tap **Game language**, choose a language, then **Download** or **Import ZIP**. Allow **180 MB** of free space per installation. |

For offline use, download the matching [v2 ZIP](https://github.com/ch1ppyone/jail-recomp/releases/tag/languages-v2) and leave it compressed. Verify it against the [pack checksums](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/SHA256SUMS). RC1 users should install the v2 pack once. Each pack contains changes applied locally to verified Japanese files. The original installation stays intact.

Select **日本語** to return to Japanese. On desktop, **F10 → Dialogue → Game language** changes the selection for the next launch. Use the launcher to install a missing pack. Switching languages requires no rebuild.

## PS Vita

On desktop select **Audio and text → Game language → Export for PS Vita** after installing a language. Alternatively, extract the standalone [patcher](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Patcher-v2.zip), open **Start.html** in desktop Chrome or Edge and use your readable Japanese game files or an existing same-language R1 or Russian R7 ZIP.

Back up your saves and any earlier patch, close the game and enable rePatch. Extract the generated ZIP and copy `rePatch/PCSG00615` to `ux0:rePatch/PCSG00615`. Keep one language at a time. To return to Japanese, move that folder out of rePatch. Use the [illustrated guide in ten languages](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-ALL.pdf) or choose a [single-language PDF](https://github.com/ch1ppyone/jail-recomp/releases/tag/vita-patcher-v2).

## Установка на русском

Установите сборку для своей платформы и укажите японскую игру PCSG00615 v1.00, лицензию и прошивку. Перед обновлением сохраните копию библиотеки. На компьютере один раз выберите **Установка → Пересобрать игру**, затем **Звук и текст → Язык игры → Русский → Скачать локализацию**. На Android установите APK поверх версии 0.1.4 и выберите **Game language → Русский → Download**. Для установки без сети на обеих платформах используйте [ZIP русской локализации](https://github.com/ch1ppyone/jail-recomp/releases/download/languages-v2/JAIL-PCSG00615-RU-desktop-v2.zip).

На PS Vita используйте [офлайн-патчер](https://github.com/ch1ppyone/jail-recomp/releases/tag/vita-patcher-v2) и [инструкцию на русском](https://github.com/ch1ppyone/jail-recomp/releases/download/vita-patcher-v2/JAIL-PS-Vita-Guide-RU.pdf). Перед установкой сделайте копию сохранений. Патчи проверены в Vita3K. Проверка на самой консоли ещё предстоит.

## Verification and limits

- All nine language packs passed file integrity checks. Windows x64 and experimental Linux x86-64 packages passed archive and content checks. Native gameplay on those platforms still needs testing for this candidate.
- The Android APK passed signature and package verification. An Android emulator accepted the update over v0.1.4. An isolated UI test covered English and Russian imports and switching back to Japanese. Full gameplay and performance on physical Android devices still need testing.
- Vita3K tests covered startup, saving and loading. The rePatch plugin has not been tested on physical PS Vita hardware. Full playthroughs of every localization remain outstanding.

[Stable v0.1.4](https://github.com/ch1ppyone/jail-recomp/releases/tag/v0.1.4)

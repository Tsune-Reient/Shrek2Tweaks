# Shrek2Tweaks

*Shrek is love, Shrek is life.* 💚

A modernization mod for the **2004 PC game by KnowWonder**. Play on modern displays with improved graphics, controls and gameplay, while keeping the original game's look and feel.

[**Download the latest release**](https://github.com/Tsune-Reient/Shrek2Tweaks/releases/latest) · [Project website](https://tsune-reient.github.io/Shrek2Tweaks/) · [Installation and settings](docs/README.md) · [Report a bug](https://github.com/Tsune-Reient/Shrek2Tweaks/issues)

## Features

- **Widescreen and ultrawide:** corrected field of view, HUD, menus and movies; fullscreen, borderless and windowed modes (gameplay continues on focus loss in the latter two).
- **Better graphics:** up to 4× supersampling, adjustable sharpening, graphics presets, anisotropic filtering and reduced z-fighting.
- **High-FPS fixes:** fixes for frame-rate-dependent physics, moving platforms, camera movement, animations and effects.
- **Modern controls:** remappable keyboard and gamepad controls, controller navigation and adjustable camera sensitivity.
- **Gameplay options:** six difficulty levels, optional chained jump attacks, improved Puss in Boots boss fight and skippable intros.
- **Multilingual support:** independently select text and voice languages using assets imported from compatible original PC editions.
- **Enhanced console:** command suggestions, completion, history, output and working cheat commands after loading saves.
- **Quality-of-life fixes:** save-menu highlighting, cutscene skips, resolution recovery and other original-game quirks.

## Screenshots

All screenshots are from v4.0.1; gameplay uses the default Screen Edges HUD.

| 4:3 (1024×768) | 16:9 (1920×1080) | Ultrawide (2560×1080) |
| --- | --- | --- |
| [![4:3](site/assets/ratio-edge-4-3.png)](site/assets/ratio-edge-4-3.png) | [![16:9](site/assets/ratio-edge-16-9.png)](site/assets/ratio-edge-16-9.png) | [![Ultrawide](site/assets/ratio-edge-21-9.png)](site/assets/ratio-edge-21-9.png) |

<a href="site/assets/advanced-video.png"><img src="site/assets/advanced-video.png" alt="Advanced Video settings" width="640"></a>

[**View the full screenshot gallery**](https://tsune-reient.github.io/Shrek2Tweaks/#gallery).

## Installation

1. Own and install the original English PC game. Close it before installing.
2. Extract `Shrek2Tweaks.zip` beside `System/game.exe`. The release includes the ASI and its loader.
3. Download the 32-bit [d3d8to9 wrapper](https://github.com/crosire/d3d8to9/releases) and place `d3d8.dll` in the same folder. It is required for the enhanced renderer.
4. Launch the game and customize the mod under **Options → Advanced** (within Video, Game or Sound).

On Linux with Wine/Proton, set `WINEDLLOVERRIDES="winmm,d3d8=n,b"` (merge with any existing overrides).

If upgrading from Shrek 2 Widescreen, remove or move the old `Shrek2Widescreen.asi` out of the game folder first; the new ASI automatically migrates the old INI/history/log names without overwriting existing new files. See the [update and rollback instructions](docs/README.md#update-an-existing-installation-on-linux). Do not overwrite another mod's loader. Your game and save files are not included in the download.

## Difficulty

Vanilla · Easy · Normal · Hard · Shrek Must Die · Happily Ever After... or Not

Vanilla preserves original damage. Higher modes increase the challenge, and the final mode makes an accepted damaging hit lethal. Shrek Must Die and Happily Ever After... or Not remove save fairies and restart the level on death. See [difficulty details](docs/difficulty.md).

## Languages

Use the separate language importer to bring compatible original PC language assets into the English game. Text and voices are independent. Russian retail is confirmed; other compatible editions can be imported, but have not all been tested in-game. [Language-pack instructions](docs/README.md#language-packs).

## AI disclosure

This project was developed with Claude and ChatGPT, under human direction and with hands-on testing. Expect the occasional rough edge, and please open an issue if you find one.

## License

[GNU General Public License v3.0](LICENSE) (GPL-3.0-only). The bundled Ultimate ASI Loader retains its separate MIT license.

## Credits

Project direction, review and hands-on gameplay testing by Tsune-Reient and rootBrz. Special thanks to **AlphaYellow**, author of the [original Shrek 2 widescreen and FOV fix](https://community.pcgamingwiki.com/files/file/2782-shrek-2-widescreen-fix), which laid the groundwork for this project. Shrek2Tweaks implements its own runtime ASI patches and does not redistribute the original modified Engine.dll.

Includes [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG.

### Special thanks to Master_64

A huge thank you to **[Master_64](https://master-64.itch.io/)** for years of work, dedication and care for Shrek 2 on PC. Their graphics configurations and Prison Steed ladder correction helped lay the groundwork for this project. The time they have put into keeping the game alive and improving it for the community deserves real appreciation.

This is an unofficial fan-made mod, not affiliated with the game's original developers or publishers. Tested with Wine/Proton; not every native Windows setup or complete campaign has been validated. Please report issues with your game version and `Shrek2Tweaks.log`.

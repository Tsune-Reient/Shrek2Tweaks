# Shrek2Tweaks

An ASI plugin for **Shrek 2 (2004, PC)** by KnowWonder. It fixes widescreen, high-frame-rate gameplay and other engine issues, and adds optional gameplay, graphics and control settings.

[**Download**](https://github.com/Tsune-Reient/Shrek2Tweaks/releases/latest) · [Website](https://tsune-reient.github.io/Shrek2Tweaks/) · [Installation and settings](docs/README.md) · [Report an issue](https://github.com/Tsune-Reient/Shrek2Tweaks/issues)

## Features

- **Display:** corrected field of view, HUD, menus and movies in 4:3, 16:9, ultrawide and super ultrawide (32:9). Fullscreen, borderless and windowed modes; the latter two keep running when unfocused.
- **Graphics:** supersampling up to 4×, adjustable sharpening, anisotropic filtering, graphics presets and reduced z-fighting.
- **High FPS:** fixes for landing, conveyor braking and the prison barrel raft at high frame rates; more reliable small camera inputs, collectible rotation and animation timing.
- **Controls:** remappable keyboard and gamepad controls, controller menu navigation, adjustable camera sensitivity and an enhanced console.
- **Gameplay:** six difficulty levels, optional chained jump kills, faster Puss in Boots boss fight, skippable introductions and save-menu fixes.
- **Languages:** independently select text and voices from compatible original PC editions. Russian retail is confirmed; other editions have not all been tested.

## Screenshots and gameplay

**32:9 — 3840 × 1080**

[![Shrek's Swamp at 32:9 with Screen Edges HUD](site/assets/swamp-32-9.webp)](site/assets/swamp-32-9.webp)

**Chained jump attacks**

![Shrek defeating two peasants in one chained jump attack in The Hunt](site/assets/chain-kills.gif)

Bounce from one regular enemy to the next without losing the original impact animation and blue effect. Recorded in The Hunt, Part 4 near the jumping mushrooms; the original enemies approach Shrek naturally.

**Improved Puss in Boots boss fight**

![Puss in Boots boss fight with the improved option enabled](site/assets/puss-fight.gif)

Puss moves straight into his next attack and performs fight moves at twice the original speed. The clip is played in real time; Shrek is invulnerable for this demonstration.

See the [website gallery](https://tsune-reient.github.io/Shrek2Tweaks/#gallery) for matching 4:3, 16:9 and ultrawide views and another 32:9 scene. All gameplay captures use v4.0.2 and the Screen Edges HUD.

## Difficulty

Vanilla preserves the original damage. Easy, Normal and Hard increase damage received. Shrek Must Die also makes ordinary enemies tougher. Happily Ever After... or Not is a one-hit mode for the player and ordinary enemies.

The two hardest modes remove save fairies and restart the level on death. Existing saves and chapter progression are preserved. [Damage values and rules](docs/difficulty.md).

## Installation

1. Install the original English PC game and close it.
2. Extract `Shrek2Tweaks.zip` beside `System/game.exe`. The archive contains the ASI and `winmm.dll` loader. Do not overwrite another mod's loader.
3. Place the 32-bit [d3d8to9 wrapper](https://github.com/crosire/d3d8to9/releases) (`d3d8.dll`) in the same folder.
4. Launch the game and use **Options → Video, Game or Sound → Advanced**.

On Wine/Proton, set `WINEDLLOVERRIDES="winmm,d3d8=n,b"` alongside any existing overrides. Upgrading from Shrek 2 Widescreen? Remove the legacy `Shrek2Widescreen.asi` first. The new plugin migrates old settings without overwriting existing ones.

[Full setup, updates and rollback](docs/README.md) · [Language pack importer](docs/README.md#language-packs)

## Credits

Project direction and gameplay testing: [Tsune-Reient](https://github.com/Tsune-Reient) and [rootBrz](https://github.com/rootBrz).

**Thanks to**

- [AlphaYellow](https://community.pcgamingwiki.com/files/file/2782-shrek-2-widescreen-fix) for the original widescreen and FOV fix that laid the groundwork for this project.
- [Master_64](https://master-64.itch.io/) for years of work and dedication to Shrek 2 on PC, including graphics configurations and the Prison Steed ladder correction.
- [ThirteenAG](https://github.com/ThirteenAG/Ultimate-ASI-Loader) for the included Ultimate ASI Loader.

## AI disclosure

The code was written by Claude and ChatGPT under human direction and tested by humans. Please report bugs and include `Shrek2Tweaks.log`. Not every native Windows setup or complete campaign has been tested.

[GPL-3.0-only](LICENSE); the bundled loader retains its MIT license. Unofficial fan-made mod. No game files are included.

*Shrek is love, Shrek is life.* 💚

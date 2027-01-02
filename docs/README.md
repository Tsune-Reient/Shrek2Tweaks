# Shrek2Tweaks 4.0.2

Formerly Shrek 2 Widescreen. A 32-bit native plugin for the KnowWonder PC release of Shrek 2 (2004). Use the game's Direct3D renderer. The ASI runs at launch and keeps the original game binaries and Unreal package intact.

**[d3d8to9](https://github.com/crosire/d3d8to9/releases) is required, including on Windows.** It is a separate download that translates the game's Direct3D 8 calls to Direct3D 9. Without it the game still starts, but the z-fighting fix and Render Scale do not work. That setup is unsupported.

Original widescreen and FOV fix by [AlphaYellow](https://community.pcgamingwiki.com/files/file/2782-shrek-2-widescreen-fix). This project uses its own runtime ASI implementation, without distributing the modified Engine.dll.

## Version 4.0

High-FPS collision and timing fixes, improved save-menu behavior, optional chained attacks, difficulty modes and the enhanced console are included. The original game files and saves are not modified.

## Install

1. Close the game. If upgrading from Shrek 2 Widescreen, move the legacy `Shrek2Widescreen.asi` outside the game folder before installing the new ASI. The new plugin migrates old INI, history and log names only when the new files do not exist, retaining your preferences. If both ASIs remain active, Shrek2Tweaks refuses to initialize. If you previously used the file patch, copy each of the four original backups over its corresponding game file first. For example, copy `Engine.dll.s2-original` over `Engine.dll`. Do the same for `GUI.dll`, `D3DDrv.dll` and `SHGame.u`. Keep your backups.
2. Extract **Shrek2Tweaks.asi** and **winmm.dll** beside **System/game.exe**. The included winmm.dll is ThirteenAG's [Ultimate ASI Loader v10.1.4](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.1.4), Win32 build. If you already have a compatible loader that calls InitializeASI early in startup, use only the ASI. Do not overwrite another mod's winmm.dll.
3. Download `d3d8.dll` from the [d3d8to9 releases](https://github.com/crosire/d3d8to9/releases) and place it beside `game.exe`. Keep your existing copy if already installed. Check for a different wrapper before replacing any DLL. On Windows, if it reports a missing `d3dx9_43.dll`, install Microsoft's DirectX End-User Runtimes (June 2010).
4. On Wine or Proton, use `WINEDLLOVERRIDES="winmm,d3d8=n,b"` so that both DLLs load. In Faugus, put the setting on its own line in Launch Arguments before any existing commands. Merge with other DLL overrides if needed. Windows needs no launch setting.
5. Launch normally. The default is borderless fullscreen at the desktop resolution. In all three modes, use **Options → Video → Resolution → Apply Changes → Keep Settings**. Use **Back** or **Escape** to leave Options.

After updating the ASI, fully quit and relaunch the game. Check the newest launch block in `System/Shrek2Tweaks.log` for `Shrek2Tweaks ASI 4.0.2`.

The plugin accepts different `game.exe` builds but still checks `Core.dll`, `Engine.dll`, `GUI.dll`, `D3DDrv.dll` and `SHGame.u`. A different language executable must use compatible engine files and imports. For other language editions, use the importer below instead of replacing the English engine. Check `System/Shrek2Tweaks.log` for activation or a mismatch.

## High frame rates

The game updates the world, camera and input every frame without interpolation. At high frame rates the plugin keeps the 60 FPS landing threshold, scales the braking cutoff on conveyors and reduces high-FPS backwards velocity caused by shallow barrel-raft bevel contacts while retaining genuine steep sides and the original 60 FPS behavior. Smoothed turns can reach their target even when the last step is smaller than one rotation unit; continuously spinning collectibles and thrown potion bottles retain fractional rotation at high frame rates, and Mongo’s crumb-drop chance follows elapsed time rather than frame count. Spawned geysers retain their original activation grace period rather than becoming damaging earlier at high frame rates. The camera retains fractional mouse and stick rotation, so small inputs no longer disappear at high frame rates. The plugin also corrects very short animation updates, keeps the book open between page turns, times blinking and dialogue bars by elapsed seconds and normalizes stair smoothing. Blinking and dialogue bars require the stock `KWGame.u`, and stairs require the stock `KWGame.dll`.

Widescreen views retain a margin beyond the left and right edges for visibility checks. In the Donkey factory escape, the widest red alarms cast light over a smaller area to reduce rendering work. Their flashing and triggers are unchanged.

The first Prison Steed ladder also gets [Master_64’s endpoint correction](https://master-64.itch.io/shrek-2-pc-prison-steed-ladder-fix) in memory. No replacement map is needed. The fix skips already corrected endpoints. As with the original patch, do not use it for official speedruns.

## Update an existing installation on Linux

Close the game. Extract the downloaded release to a separate folder and run its update script there. Pass the target game System folder explicitly, for example `bash install.sh "/path/to/Shrek 2/System"`.

The updater uses the ASI next to the script, then the runtime ZIP, then the local build, in that order. Use releases you trust. It checks SHGame.u and that d3d8to9 is present, skips identical updates, backs up the old ASI in `Shrek 2/Shrek2Tweaks backups` and verifies the replacement. It leaves the loader, wrapper, settings and saves alone. To roll back, close the game, remove the new ASI, and restore the backed-up ASI under its original filename. For a legacy rollback, also copy the migrated INI/history back to their original filenames.

## Language packs

Import text and voices from a separate, legally obtained compatible PC language edition without replacing the English engine. Run the supplied Python 3 importer on Windows or Linux (use `python3` on Linux or `py -3` on Windows if needed):

```sh
python import-language.py "/path/to/English Shrek 2/System" "/path/to/localized Shrek 2" "French"
```

Use the actual language name. The importer expects the edition's `System/HpMenu.int`, `HpDialog.int`, `BumpDialog.int` and compatible `Sounds/AllDialog.uax`. If files use a localized extension (for example `.deu`), pass `--extension deu`. For a differently named speech package, pass `--speech-file "/path/to/package"`. For legacy non-Unicode text, pass the source encoding with `--encoding`. The importer checks common localization IDs and the Unreal speech package version, normalizes text to UTF-16LE, copies optional known localized artwork, cutscene and startup files, and refuses to replace an existing pack. These checks do not prove every dialogue ID or asset is compatible. Do not use console editions.

The original Russian retail files are explicitly supported: use `Russian` as the language name with no extension override. The known Russian importer and existing packs remain compatible. The generic import path is available for other PC editions; their actual in-game behavior has not yet been verified. New plugin-specific labels remain English except for Russian. Missing translations fall back to original text; existing Russian missing-voice behavior is retained.

Open **Options → Game → Advanced** and choose **Text Language** and **Voice Language** independently. Localized text, voices and compatible artwork are read from `System/Languages/<language>`. Some cutscenes require reloading a level. The font control supports original and alternate lettering; Russian retains its existing Tahoma and Cyrillic options. The game and saves are not included.

To remove a pack, close the game and move its folder outside `Languages`. No original game packages are replaced.

## Settings file

`System/Shrek2Tweaks.ini` lists every plugin option with a comment. On launch the plugin adds missing options with their defaults and leaves your values alone. Edit it with the game closed. Graphics quality, sound and mouse settings belong to the game and stay in `game.ini` and `User.ini` under `Documents/Shrek 2`.

## Presets and advanced settings

Back up `Documents/Shrek 2/game.ini` and `User.ini` before first use. Newly generated profiles start on High. The plugin preserves non-stock entries on existing profiles. Original System templates and save files are left alone by the ASI.

- **Video → Advanced** combines Display Mode, Refresh Rate, HUD Position, Render Scale, Sharpness, Quality Preset, Anisotropic Filter, V-Sync and Triple Buffering on one page. Low, Medium and High use the graphics and precaching values from Master_64’s 2024 Low, Mid and High configurations. High is the default on a stock profile. The presets include texture bias, detail actors, shadows, lighting, texture filtering, decals and caching. All three use UltraHigh texture detail. The stock Texture Detail and Object Detail menus remain available for overrides.
- **Custom** appears when the quality values differ from all three presets. It is an indicator. To go back to a preset, choose it from the list. Editing a single field keeps other overrides. The plugin reads hand edits to the active Documents profile on launch. Independent controls, volume, display size and HUD preferences do not change the preset.
- **Game** lets you remap Jump (right mouse or Space), Potion Menu (Ctrl) and Attack (left mouse or E). Enter retains Use. Reset restores these defaults. Escape or Space skips cutscenes independently of your potion binding. Tutorial prompts show current keys in parentheses. Other translations with matching dialogue IDs get the key names from their own menu text; unfamiliar wording may retain the original instruction alongside the new keys.
- **Game → Advanced** offers font, mouse smoothing, gamepad controls and separate text and voice languages when a pack is present. **Skip Intro Movies** bypasses the opening videos on the next launch. **Skip Book Intro** starts on the open title for one second before the first page turn, including when returning from Pause. Both default to Off and can be changed independently. **Improved Puss Boots** makes Puss in Boots move on at once instead of standing between moves in his boss fight, and plays his fight moves at double speed. He keeps taunting for as long as he speaks. It defaults to On and applies immediately, even during the fight.
- With **Skip Book Intro** off, press **Escape** or **Space** during the fly-in to jump to the title. In **Delete Saved Game**, press **Escape** to stop choosing a slot without deleting anything.
- **Sound → Advanced** offers EAX and 3D Sound. Both default to On. Audible effects depend on the audio driver.

Press the Potion Menu key again to close the selector. **Video → Object Detail** works from both the main and pause menus without restarting. Hover over an Advanced field to see its description at the bottom of the screen.

Choose a setting to apply it. Changing graphics quality can briefly blank the screen while the graphics device refreshes. The plugin also saves choices in `System/Shrek2Tweaks.ini` under `[Pending]` to preserve them if the game rewrites its profile on exit.

## Gamepad

Open **Game → Advanced → Gamepad** to assign gameplay actions to buttons independently of the keyboard. Choose **Unbound** to remove a binding. **Gamepad Sensitivity** sets right-stick camera speed from 25% to 250% without changing mouse sensitivity. Move with the left stick or D-pad. Tutorial prompts follow the last input used, including remapped buttons.

On vines, move left or right to shimmy. Push the left stick firmly and nearly straight up or down to climb or drop. The D-pad still responds immediately.

| Action | XInput | DualShock 4 / DualSense |
| --- | --- | --- |
| Accept / Cancel | A / B | Cross / Circle |
| Skip cutscene or movie | A or Start | Cross or Options |
| Jump | A or LT | Cross or L2 |
| Attack | X, B or RT | Square, Circle or R2 |
| Pause | Start | Options |
| Unbound by default | Back / Share | Share / Create |
| Potion menu | Y | Triangle |
| Cycle potions or settings tabs | LB / RB | L1 / R1 |
| Drive Thru help / cancel / buy | Y / B / X | Triangle / Circle / Square |

Use the D-pad or left stick to navigate in all four directions, including in Advanced. The pointer stays hidden during gamepad use. The selected save thumbnail turns full color and shows its details. In settings, only the option name turns red. Press Accept to open a list, then Accept to apply or Cancel to dismiss. On sliders, press Accept before adjusting with Left/Right. Press Accept or Cancel to resume navigation; adjustments are immediate.

In **Wanted Posters**, a gold frame marks the selected poster. Accept opens it and Accept or Cancel returns to the same thumbnail. Locked posters are skipped. If none are unlocked, Back is selected.

Menu controls stay fixed when gameplay buttons change. **Quit Game** is opt-in and **does not save progress**. PlayStation labels require the original Sony HID device to be visible to the game. A virtual Xbox-only device uses Xbox labels.

## Advanced video

From the main or pause menu, open **Options → Video → Advanced**. The settings appear on the original book. Click a field or its arrow to open the list, then click a row to apply it.

- On the keyboard, **Up / Down** or **Tab** moves between settings. **Left / Right** changes the highlighted setting immediately.
- **Enter** opens a list. Use the arrow keys to highlight an item, then **Enter** to apply or **Escape** to cancel.
- With the list closed, click the book's **Back** button or press **Escape** to return to Video.

Choose one of three display modes.

- **Borderless Fullscreen** fills the monitor at desktop resolution. With d3d8to9, the Resolution field sets the game image size independently of the desktop. The image stretches to fill the window. Choose a matching aspect ratio to avoid distortion. All modes share the selected resolution (`ResolutionWidth` and `ResolutionHeight` under `[Video]`).
- **Fullscreen** uses the game's fullscreen renderer. Choose the desired resolution on the Video page.
- **Windowed** opens a framed window sized to fit the desktop work area. Fitting the frame does not change the selected resolution.

In Borderless Fullscreen and Windowed, gameplay continues when another window has focus. Actual minimization and exclusive fullscreen retain the original behavior. A deliberate in-game pause is not cleared by switching focus.

**Refresh Rate** defaults to the current display rate. In Fullscreen, select a rate supported by the renderer at the active resolution. In Borderless Fullscreen and Windowed the field is greyed out and shows the desktop rate. The fullscreen choice is preserved. To follow the desktop again, close the game and remove `RefreshRate` under `[Video]` in `System/Shrek2Tweaks.ini`. Refresh rate is not an FPS limiter.

The plugin saves `DisplayMode` under `[Video]` in `System/Shrek2Tweaks.ini`. This takes precedence over StartupFullscreen. With the game closed, remove the DisplayMode line to restore borderless fullscreen.

Borderless fullscreen uses the game cursor. Menu movement scales horizontally with display width and vertically with height, relative to 1920×1080. Text scales with output height. The font follows the Game → Advanced setting. The camera sensitivity setting stays unchanged.

## Render scale

With the 32-bit d3d8to9 wrapper installed, open **Options → Video → Advanced → Render Scale** from the main menu or pause menu. Click the field or its arrow to open the dropdown. The list opens below the field and shows up to eight rows. Scales run from x1 to x4 in steps of 0.25, limited by the GPU’s reported maximum texture width and height. For example, a 4096×4096 limit at 1920×1080 allows x1 through x2. Longer lists have a scrollbar and support the mouse wheel and arrow buttons. Each row shows the resulting render resolution. Click a row to save and apply that scale immediately. Escape or a click outside the list cancels the selection. The display stays at the resolution chosen in the game. No virtual display modes or external scaling tools are required.

| Example at 1920×1080 | Pixels rendered per frame |
| --- | --- |
| x1 (1920x1080) | Native (default) |
| x1.25 (2400x1350) | 1.5625 times native |
| x1.5 (2880x1620) | 2.25 times native |
| x1.75 (3360x1890) | 3.0625 times native |
| x2 (3840x2160) | 4 times native |
| x2.25 (4320x2430) | 5.0625 times native |
| x2.5 (4800x2700) | 6.25 times native |
| x2.75 (5280x2970) | 7.5625 times native |
| x3 (5760x3240) | 9 times native |
| x3.25 (6240x3510) | 10.5625 times native |
| x3.5 (6720x3780) | 12.25 times native |
| x3.75 (7200x4050) | 14.0625 times native |
| x4 (7680x4320) | 16 times native |

If a saved scale exceeds the limits at a new resolution, the plugin applies and saves the highest scale that fits. If the driver cannot report limits, all 13 choices remain available. Texture limits do not guarantee enough free video memory.

Above x2 the renderer downsamples in two passes. Larger sizes take more GPU time and memory. The game still uses Apply Changes for display resolution. The scale label follows the active resolution. If the control reads **Needs d3d8to9**, check step 3 and the Wine overrides above. The ASI falls back to x1 if surface creation or downsampling fails. To reset manually, close the game and set `RenderScale=100` under `[Video]` in `System/Shrek2Tweaks.ini`.

**Sharpness** below Render Scale applies adaptive sharpening to the downsampled frame, including the HUD. Choose 0% (default, off) to 100% in 10% steps. At x1 the control is disabled and your setting is remembered. The setting is `Sharpness` under `[Video]` in `System/Shrek2Tweaks.ini`. If the sharpening pass is unavailable, the game keeps ordinary supersampling.

## Closing the game

Use Alt+F4 or your window manager’s Close command. Both request a normal engine shutdown. If the process is still running after five seconds, the plugin forcibly ends game.exe. Unsaved progress or writes in progress can be lost. Use the in-game Quit option for normal play. It has no timeout.

Look for `WinDrv: viewport close active` in the latest launch block of `System/Shrek2Tweaks.log`.

## HUD position

Open **Options → Video → Advanced → HUD Position** from the main menu or pause menu. Choose between **Screen Edges** (default) and **Centered**. Screen Edges places player and boss health near the left edge and the potion, timer and coin displays near the right. Centered keeps the original 4:3 layout. The two positions coincide at 4:3.

The change takes effect immediately and saves to `System/Shrek2Tweaks.ini`. No Apply Changes step is needed for HUD position. With Russian text, select **Видео → Дополнительно → Интерфейс → По краям экрана** or **По центру**. Counter numbers move with their icons in either language.

## What changes

- Puss in Boots no longer stands between moves in his boss fight, and his moves play at double speed. Turn off **Game → Advanced → Improved Puss Boots** for the original pacing.
- **Game → Advanced → Difficulty** is a global, immediately applied option, defaulting to **Vanilla** (unmodified damage). Against a standard 5 HP attack at 100 HP, Easy, Normal, Hard and Shrek Must Die take 12, 6, 4 and 2 accepted hits respectively (Vanilla 20). Stronger attacks retain more damage but scale less aggressively, so ordinary hazards do not become instant kills at full health. Shrek Must Die also halves ordinary enemy HP loss (twice effective health); Happily Ever After... or Not makes an accepted damaging hit lethal to the player or an ordinary HP-based enemy. Original invulnerability, boss phases, rejected contacts, scripted instant kills and jump-attack chains retain native behavior. The two hardest modes disable save fairies and restart the level on death; normal chapter-start saves remain available. Existing saves work. See [difficulty modes](difficulty.md).
- After a jump attack hits an enemy, the playable hero defeats regular enemies they bounce on until they land. Bosses are not affected. Set `[Game] ChainJumpAttack=0` in `System/Shrek2Tweaks.ini` and restart for the original damage.
- Heroes no longer keep the attack animation for normal landings after bouncing off an enemy.
- Escape or Space can skip the bonus introduction, Puss encounter and other previously locked gameplay cutscenes through the game's own skip handler. Jumping with Space leaves spoken gameplay hints playing. The menu and credits keep their separate controls.
- Skipping the Prison Break finale no longer counts Shrek's teleport as a fall. Loading older checkpoints, including The Final Battle, restores the normal gameplay view without rewriting the save.
- Wanted poster artwork scales with screen height. The pause book uses a fixed viewing angle independent of gameplay zoom.
- At launch, if the saved resolution is no longer available, the plugin selects the highest available display resolution and saves it after a successful change.

- Slider tracks and handles keep their border proportions above 1080p. Menu text clips to its visible control, including at 800×600. Hidden video driver labels no longer appear on the Russian options page.
- Water and flowers use the original geometry again. The 3.3.2 adjustment exposed permanent seams. Reversed depth (below) removes flicker caused by limited depth precision. Surfaces that truly share a plane can still flicker.
- Depth is reversed to reduce z-fighting, especially at a distance, using the best format the GPU driver offers: 32-bit float, 24-bit float, or the game's own. The improvement needs a format the driver stores as float. Surfaces that share a plane can still flicker. If you see a graphics problem, set `ReversedDepth=0` under `[Video]` in `System/Shrek2Tweaks.ini` and restart to compare. The log reports which buffer is active. See [how it works](depth.md).

- The Direct3D menu checks 43 candidate sizes against the device and color depth. Software mode retains the original list. The legacy MaxResWidth clamp is skipped.
- The perspective camera keeps the original vertical framing and expands the horizontal view. The book and menu controls remain centered. The cursor moves across the full display.
- Remap **Console** under **Options → Game**. It starts on your existing console key or Tab if available. Reset restores Tab. The prompt starts at the left edge and uses the full screen width.
- The console edits, completes and remembers commands, and shows their output. Recognized commands turn blue and unknown ones red.
  - **Tab** completes commands and their first argument: options such as `stat fps`, maps, and the events, tags and actor classes of the current level. Everything is read from the running game, so the list follows the level and character. With several matches it opens a list: **Tab**, **Shift+Tab**, **Up** and **Down** choose, **Enter** accepts and **Escape** closes it.
  - A dimmed suggestion comes from your history or the command list. **Right** or **End** accepts it, **Ctrl+Right** accepts one word.
  - **Up** and **Down** search history for what you typed. The last 500 commands are kept in `System/Shrek2Tweaks.history`.
  - **Left**, **Right**, **Home**, **End**, **Delete** and **Ctrl+Left/Right** move and edit. **Ctrl+W** or **Ctrl+Backspace** deletes the previous word, **Ctrl+Delete** the next, **Ctrl+U** to the start and **Ctrl+K** to the end; **Ctrl+Y** puts the last deleted text back. **Ctrl+C** copies the line and **Ctrl+V** pastes.
  - Shell shortcuts work too: **Ctrl+A/E** start and end, **Ctrl+B/F** left and right, **Ctrl+P/N** history, **Ctrl+H/D** delete left and right. **Ctrl+D** on an empty line closes the console.
  - Output appears above the prompt, indented under its command. The object that sent a message is in gray on the left, tables line up and errors are red. The console stays open while there is some to read. A command without output closes it. **Page Up**, **Page Down** and the mouse wheel scroll, and **Ctrl+L** clears.
  - Cheat commands such as **god** and **causeevent** also work after loading a save.
  - **Escape** closes the list, then clears the line, then closes the console.
- Focused sliders check bounds before consuming another control's mouse release. Dragging remains available. Back and Escape use the same return action, with the duplicate front-end sound removed.
- Wanted posters stay centered both during gameplay and when opened from the pause menu. The hover frame and click area cover the full display, including both side margins. Potion menu shading also reaches the edges. The FGM Drive Thru uses the potion menu’s translucent shading on both sides. The shop artwork, inventory and buttons stay centered.
- Direct3D movies scale to screen height with their original aspect ratio. A 4:3 video on a widescreen display has black side bars. Any letterboxing in the video itself remains visible. With d3d8to9, the GPU enlarges decoded frames from movie resolution. The log reports D3D9 StretchRect on success. A CPU fallback remains for unsupported surfaces.
- There is no dgVoodoo2 dependency, separate installer or scripting runtime. The wood backdrop behind the pause book covers the full screen.

## Test status

Version 3.5 passed the build, layout, render-scale and viewport-close checks. In an isolated Wine/DXVK game, long English and Russian tutorial captions fit at 4:3 and 16:9 respectively. A fresh profile started on High. Switching to Low changed anisotropy, V-Sync, triple buffering and mip bias without restarting. The Russian loading card and both languages' controls were checked in game. Not every popup, individual audio or input effect, or native Windows configuration was verified.

Version 3.2 was tested with an isolated Wine profile and headless Gamescope. The game applied 1920×1080 inside a 7680×4320 borderless window, accepted the confirmation click and loaded 1920×1080 on restart. The 8K intro used the GPU movie path. No frame-rate benchmark was taken. The three Advanced pages were checked in game, including changing 16x to 8x and seeing Custom after restart. Sound output, physical input and native Windows remain unverified.

Version 3.1 passed all four automated test targets. In an isolated Wine copy at 2560×1440, both Advanced pages displayed the original book and dropdowns. The game cursor appeared in borderless. In fullscreen a simulated 96×54 movement moved the pointer 96×54 at 1920×1080 and 128×72 at 2560×1440. Physical mouse feel still needs verification.

Version 3.0 passed the package, layout, close and render scale checks. Isolated Wine tests with d3d8to9 covered both Advanced pages at 2560×1440, all three display modes and a windowed launch at 1440×810 followed by borderless at 1920×1080. Native Windows, DXVK, multi-monitor transitions and physical mouse feel remain unverified.

Version 2.9.2 passed the standalone Wine checks with real Direct3D 9 caps and simulated lower limits. In-game verification of the filtered dropdown, DXVK and native Windows is pending.

The English Faugus log confirms two launches of 2.9.1 at x2, rendering 3840×2160 for a 1920×1080 display. In a separate Wine copy with d3d8to9, both the main and pause menus showed x2 selected. Dragging the scrollbar to x4 left the active scale unchanged until selection.

The standalone Wine tests covered all 13 scales, including an x4 pixel readback at 1920×1080 output. They also checked dragging, paging, dismissal, saved settings and device resets. Extended gameplay above x2, the dropdown at other display sizes and native Windows remain unverified.

At the save-selection screen in nested Niri with Wine 11.23 and d3d8to9, Alt+F4 left 2.6.1 running. Version 2.6.2 exited normally in about 1.3 seconds on all four Alt+F4 attempts, including one at the same screen. A separate Wine test verified the five-second timeout with a simulated stall.

Niri’s `close-window` action closed 2.6.1 normally. The comparison used Niri IPC for that action. The physical Mod+Q shortcut and native Windows remain unverified.

The results below identify the version tested for each feature. The 2.6.1 gameplay checks used Wine’s built-in Direct3D 8 renderer with sound disabled. A repeat with d3d8to9 is still pending.

Wine testing at 1920×1080 verified the 2.6 HUD control from both menus, the health and inventory counters in both positions, and persistence across relaunch. Version 2.6.1 fixes the boss bar position. Both layouts were verified with the Fairy Godmother health bar, an active potion timer and the Beanstalk countdown. The test used a potion granted through the console and activated through the Space menu. Other bosses still need gameplay checks.

At 1920×1080 in Wine, the 2.5 console reached both corners and displayed a 160-character line beyond the old 4:3 boundary.

In a 1920×1080 Wine test, a diagnostic build opened the Drive Thru directly. Both margins showed shaded gameplay, the inventory stayed aligned and Cancel returned to gameplay. The release keeps normal shop access.

At 1920×1080 in Wine, the 2.3 release showed the full pause-menu poster frame and wood backdrop. Clicking either side margin returned to the gallery. This test used Wine’s built-in Direct3D 8 renderer. The standalone poster and cursor test covers seven resolutions from 1024×768 to 5120×1080.

Earlier 2.1 Wine tests confirmed full-height intro playback at 1920×1080 and 2560×1080, and full-width Space menu shading at 2560×1080. Remaining checks include opening a poster directly during gameplay, buying a potion through the normal shop and using it, movie audio sync, native Windows and in-game 4K.

For maintenance or a new chat, start with `docs/FINDINGS.md` in the source archive. It maps features to source files, records the tests by version and explains how to reproduce the boss and timer checks.

## Remove

Close the game. Remove Shrek2Tweaks.asi and the winmm.dll supplied with this release if no other mod uses it. Remove the corresponding winmm override. Keep d3d8to9 and its override if you still use them. Settings and saves remain in place. The ASI does not revert changes already applied to the generated INIs. Restoring an older User.ini can also restore old save-slot metadata. Select an original resolution before uninstalling if you want to return to the stock mode list.

## Build from source

Building the embedded Book Ink face requires Python 3 and `fontTools` with SVG path support. Neither is required to play.

Run `make` on Linux with the i686-w64-mingw32 MinGW-w64 C++ compiler. Output is `build/Shrek2Tweaks.asi`. Run `make test SYSTEM="/path/to/Shrek 2/System"` with the original package, a host C++ compiler, sha256sum and llvm-readobj. Run `make test-layout` with Wine to check the Win32 layout hooks. Run `make test-close` with Wine to check viewport message handling and the shutdown timeout. Run `make test-scale` with Wine and a Direct3D 9 capable display for menu and supersampling checks. For release packaging run `make release LOADER_ZIP=/path/to/Ultimate-ASI-Loader.zip` with the official v10.1.4 Win32 archive and bsdtar. The Makefile checks the loader checksum. No game assets are bundled.

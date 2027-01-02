# Shrek 2 ASI implementation and verification

**Before editing any script, read [Editing UnrealScript without breaking saves](SCRIPT-EDITING.md).**

## Current status

### 2027-01-02 — background gameplay in windowed modes

WinDrv `UWindowsViewport::ViewportWndProc` (`0x11108660`) invokes `OnGameMinimize` on ordinary `WM_ACTIVATE/WA_INACTIVE` and `OnGameMaximize` on activation, even without minimization. A retail game A/B probe measured the real `ULevel` double clock at +0xD4 and the LevelInfo pauser at +1272. The original windowed build held simulation time at 14.3864 s throughout ~12 s of unfocused window time. The corrected windowed and borderless builds advance simulation at ~1.0x wall time across an actual separate foreground window and recover focus normally (isolated Wine/headless Gamescope). Actual window minimization still pauses and restoration resumes; the native `Pause` key pause remained unchanged across loss/regain in a Proton-CachyOS/DXVK test. Unpaused Proton/DXVK on RX 7800 XT at 144 Hz also passed both modes: the inactive clock advanced 13.0165 to 18.0172 s (5.0007 s) in Windowed and 13.0235 to 18.0235 s (5.0000 s) in Borderless during five elapsed wall seconds; both focus recoveries and normal closes succeeded.

The ASI redirects only the shared activation FExec call at `WinDrv+0x8940` after matching the supported binary hash and eight original instruction bytes. It suppresses the paired script calls only for the current visible nonexclusive viewport. `WM_SIZE/SIZE_MINIMIZED` has its own independent call at `0x11108A49`; exclusive activation behavior and native `WM_KILLFOCUS` device/input cleanup remain intact. Driver, GPU and actual focus transitions were tested on Linux; native Windows and audio behavior are not independently validated. The complete package, close (including the new activation policy), layout, scale and branding regression targets passed. This is not a render/physics timing change.

### 2026-12-31 — verified integrated update and save-menu fixes

Installed and rebuilt ASI SHA-256 `77ab292877a2bfcec95a5619612e8e8a6a10c4951634988e3c1ec3462c5f45c9` (19:11 MSK). All previous FPS and UI corrections are retained. The original slot-six hover/pressed script omission and dynamic Russian delete label are fixed; all six native style arrays passed in empty and occupied configurations, and the full native regression suite passed. The owner previously confirmed the barrel fix. The regular game, source build, and rebuilt runtime archive match. See the [current handoff](SESSION-HANDOFF-2026-12-31.md), [save-menu validation](SAVE-MENU-FIXES-2026-12-31.md), and [Karma audit / remaining candidate](FPS-AUDIT-2026-12-31-1841-karma.md).

The following are historical checkpoints, not current installed hashes or open-status claims.


### 2026-12-31 — broader gameplay coverage

17 remaining map startup probes passed mixed frame-time; real Puss jump/attack timings, first damage latch and both native stock projectile impact paths verified. No new patch from this pass; later enemy retaliation differed and remains unclassified. See [gameplay audit](FPS-AUDIT-2026-12-31-1840-gameplay.md). Current installed ASI remains `0c4cca43…`.

### 2026-12-31 — thrown potion rotation

Current normal game ASI `0c4cca433dd5648a4e7162312e609428210b8802593f21b93bca18760c798caf`. Actual native potion spin was losing angular units at high FPS; scoped fractional carry restores nominal speed (within one unit) while preserving stock60 and earlier fixes. Full native tests passed. See [bottle audit](FPS-AUDIT-2026-12-31-1827-bottle.md).

### 2026-12-31 — camera input precision

Current regular ASI `3d21438b1c1633648eb0d66c1477980e79f2541225af645fdf4c9fd7fc511313`. Native BaseCam yaw and pitch lost tiny inputs at high rates; narrowly scoped fractional carry restores intended motion and preserves stock60. Sparse impulses, native regression suite and ordinary startup passed. See [camera audit](FPS-AUDIT-2026-12-31-1823-camera.md).

### 2026-12-31 — camera and location sampling audit

No new patch required. Native camera shake multiplier is gated by elapsed-time chance, and the sliding location counter does not move the 2.5-second combined threshold at high FPS. See [pass 4](FPS-AUDIT-2026-12-31-1738.md). Live ASI remains `0ced2898…`.

### 2026-12-31 — spawn geyser grace timing

Regular game and source build SHA-256 `0ced289856479fc7aa3c7adc00e2cba067493f6a386a4bce9bb893a61f5fc1d0`. Corrects actual SpawnedGenericGeyser activation grace from 8.33ms at 720 Hz to the original 100ms; native prison and factory repeated activation verified. All previous FPS fixes retained, full tests passed, Core IDB saved. Actual player damage and full-level gameplay remain untested. See [pass 3](FPS-AUDIT-2026-12-31-1729.md).

### 2026-12-31 — Mongo crumb timing and additional platform validation

Current regular installed and built ASI `75b28bb3edaed03a8f11f993177a729cbd12a0fed02a4838ee957beff539bb1a`, includes barrel, continuous rotation and Mongo's scoped elapsed-time random event. Verified literal Rand(300)==0 in actual Castle Siege Mongo.Tick, both actors' calls, and normalized high-rate probability; stock 60 RNG unchanged. Native moving metal platform/elevator and off-center carry at 60/720/mixed passed without steep-floor events. Projectile retry static candidate does not have confirmed real stock bounce/retry use, so left untouched. Full native tests and noninstrumented Castle Siege smoke passed. See [audit follow-up](FPS-AUDIT-2026-12-31-1704.md) for precise evidence and limits.

### 2026-12-31 — installed barrel and continuous rotation fixes

The regular Faugus ASI now matches production build `bc769228f6cd87423d6a3d378da1b2fa4ea6f48315705beea4e212eade5039a2`, with backups of both earlier versions. The owner-confirmed barrel fix is included. Native continuous spinning rotation previously truncated fractional rotator units each frame; Coin11 was 4% slower at controlled 720/960 FPS than 60. Scoped carry restores 15000 units/s to within one unit over measured active duration, 60 unchanged, no shared rotation operator modification. Full tests and isolated ordinary startup smoke passed. See [the broader FPS audit](FPS-AUDIT-2026-12-31.md) for all verified evidence, remaining candidate paths, and IDBs. This supersedes older deployment/validation status; runtime/source release ZIPs are unchanged.

### 2026-12-31 — verified barrel movement correction (owner-confirmed isolated candidate, not installed)

The owner's actual high-FPS recording identifies `KWMover0` (Barrel_Up), not the separate KWMover1 activation issue. A 0.495 contact normal missed the previous 0.5 guard. A fixed geometric floor slide then became an opposite velocity via displacement/dt. The narrow additional band now accepts 0.49 only below 1/65s, preserving existing same-base, mesh, distance and walkability guards. Controlled 720 Hz first pulse improves 6.55→68.87 units; at 60 all compared positions identical. Full native suite passed; recorded frame-duration replay and ordinary startup smoke passed. The project build `735c365e...` matches independently tested source. The existing installed ASI and release ZIPs `daff3eea...` remain the previous build. Owner confirmed sticking fixed at 16:26 MSK. New passive recorder captured 22/22 previously missed high-rate bevel contacts corrected; steeper sides retained. Applies to any platform_water_sm actor, not all platform meshes. Other collision cases remain open. See [RAFT-INVESTIGATION-2026-12-31.md](RAFT-INVESTIGATION-2026-12-31.md) for precise evidence and the isolated retest.


### 4.0 — 2026-12-30, native variable timestep, barrel raft, smoothed turns and menu colors

**Installed ASI SHA-256:** `daff3eeae2d8bf04f39124a2a2ed9e45f1317fa4104274059a4e0caacd9291f6` (570368 bytes). Installed to supported Faugus at 21:27 and packaged at 21:28 MSK; build, runtime ZIP and live binary verified identical. The previous binary is preserved as `build/Shrek2Widescreen-7598b0ae.backup`. No new installation was performed during this documentation refresh.

**Read [SESSION-HANDOFF-2026-12-30.md](SESSION-HANDOFF-2026-12-30.md) first in a fresh Astra session.** It contains the current working tree, build/ZIP hashes, exact engine and GUI hook addresses, tests, IDA state and open risks. The historical sections below are not the current release identity.

- Restored native variable frame delta rather than fixed-60 interpolation. Scoped landing thresholds, conveyor braking cutoff, tiny top-level pawn dispatch, wider-frustum margin, factory alarm light radius, console remapping and cutscene action recovery remain as documented in the handoff.
- **OPEN — barrel platform:** deployed a seam-specific adjustment for `KWMover1` (`8_Prison_PIB`, `platform_water_sm`) via walking-floor sweep at Engine VA `0x10486E37`. Stock 240 Hz forward/backward displacement ~20–23 units, improved to ~33.59 in controlled isolated tests. **Maksim confirmed the barrel platform still lags in live gameplay at 22:13 MSK.** The isolated improvement is not a resolution. The earlier sinking grate was not the user's platform. Prioritize a controlled 60/high/mixed-FPS native call-graph/state/timer audit following the private MTX project's methodology, distinguishing actual elapsed physics intervals, continuous rates, one-shot events and discrete cadence, then prove a Shrek-specific fix through focused Engine.dll regressions and uninstrumented A/B gameplay. See the handoff for the detailed plan; do not transplant MTX offsets/patches or impose a fixed world timestep.
- Corrected the independent smoothed-turn integer dead zone at Engine VA `0x1047F70F`. Native stock residual increases at 60/240/960 Hz; the landed signed-one-unit finishing step passes convergence and no-overshoot tests at all three rates.
- Gamepad setting titles retain red focus while option values/dropdown text use native colors. Isolated simulated gamepad verification and caption-state tests passed.
- Final `make test test-scale test-layout` passed, two ZIPs verified. Actual live gameplay after installation, native Windows, physical controller, broader platform coverage and performance measurement remain unverified. The current source archive predates this documentation-only refresh.

### 4.0 — 2026-12-29, supersampling, controller focus and vine traversal

**Installed ASI SHA-256:** `1517a3f958f4d33c927063500310a3ab27bf224d7529a036787af0cb3050dcce`. The build, runtime ZIP member and supported Faugus `Shrek 2/System` copy match. The installer preserved the INI and made `Widescreen backups/Shrek2Widescreen-20261229-161829.iLhkDV.backup`. The separate unsupported `Shrek 2 RU` installation was not updated in this pass. Use the hash, not the unchanged 4.0 banner.

#### Supersampling and Sharpness

- **Video → Advanced → Sharpness** is a separate field below Render Scale. At x1 the field is disabled, not removed; the saved strength takes effect again above x1. `[Video] Sharpness` accepts 0–100 in steps of ten. Missing or invalid values select 0.
- `src/scale.hpp` keeps the ordinary reduction path at zero. `src/sharpen.hpp` resolves the final reduction into an output-sized texture, then draws a full-screen D3D9 quad. The `ps_3_0` shader adds the difference from four axial neighbors, weighted by strength and the square of one minus local peak RGB range. This attenuates halos at high contrast; it includes the HUD. It is not a vendor upscaler or temporal reconstruction.
- Compilation uses the system `d3dcompiler_47.dll` on demand. The pass saves and restores device state. Failure logs `Sharpness unavailable; using ordinary render scale`, clears the runtime strength and falls back to the normal reduction without overwriting the saved preference. Account for the texture and shader in device cleanup.

#### Input ownership and focus

- Connection alone does not choose the prompt. Button edges and stick changes select gamepad input. Keyboard, mouse buttons, wheel and real mouse movement switch back. Ignore the pointer warp used to position native hover. `tutorial::keys` records the emitted label and both alternatives; `tutorial::live` updates copied subtitle rows, including a change to Sony labels. Camera Turn still uses the right stick. D-pad movement takes priority over analog movement. Quit remains assignable but is no longer the default for Back/Share/Create; existing explicit bindings are not reset.
- `padMenu` uses the last rendered centers for four-way navigation. `pad::move` updates the GUI mouse coordinates and calls `LookUnderCursor` (vtable `+0x88`). This drives native save color and details, not just a painted selection. Hide both pointers during pad use. Only the setting name turns red, not the value. Accept opens an Advanced list or enters slider edit; Left/Right otherwise navigate. Slider changes are immediate; Accept or Cancel leaves edit mode.
- **Wanted Posters:** the reported fault ended in `GUIComponet::MouseReleased` during `NativePreRender`. The exact crash was not reproduced. Replay did show a recreated `ShWantedPosterMenuGUIPage` with new button addresses and null hover at the previous thumbnail coordinates. `UGUIComponent::MouseReleased` continues accessing component state after OnClick, so a page-changing click is unsafe to assume stable. Dispatch the button delegate directly instead of synthesizing mouse release. Ignore Accept during the page turn or when focus is being acquired. Both `SHInGameMenuPosterPopUp` and `SHInGameWantedPoster` use `PosterBtn`, a full-screen target outside ordinary thumbnail navigation.
- Rebuild focus from geometry, never an old widget pointer. Disabled thumbnails have state 4. Restore the previous center if available; otherwise choose the topmost enabled target, then leftmost on ties. Back remains when all posters are locked. The native hover alone did not give a visible thumbnail frame; draw gold around the hovered portrait bounds, leaving Back's own highlight intact.

#### Vine state and reproduction

- In the supported `KWGame.u`, export 5646 is `KWPawn.MountHanging`; its `Tick` (5632) and `MoveShimmy` (5455) handle traversal. `SHGame.ShimmyProp`'s `ShimmyIdleState`, `ShimmyShimmyState` and `ShimmyBounceState` animate the prop, not the player. Resolve the controlled pawn via `Engine.Controller.Pawn`. Core's `execGetStateName` reads `UObject +0x0C → FStateFrame +0x1C → StateNode`; compare the node itself to `KWGame.KWPawn.MountHanging`. This is a state check, not a map, actor name or subtitle check.
- Only in that state, after radial deadzone normalization, suppress analog Y unless `abs(y) >= 0.75` and `3 * abs(x) <= abs(y)`. Preserve X, digital movement and look. `pc_dnk_SwampJShimmy_6` previously shared Turn. Its own Shimmy legend now identifies the left stick and D-pad, or the bound horizontal keyboard keys. The downward release hint remains MoveBackward.
- In `1_Shreks_Swamp`, `SP_Shrek_Shimmy_Target` is near `(-13935,-1775,94)`. Replay reached `Mounting → MountHanging` near `(-14000,-1868,173)`. Rightward stick reports `(30000,-19000)` then `(30000,19000)` both yielded about `(0.84,0)` and moved Shrek to `(-13682,-2187,173)` without dropping. `(0,-32768)` returned him to `StateIdle` and Z fell to 48. The actual subtitle showed `LEFT STICK / D-PAD LEFT OR RIGHT`.

#### Verification and local IDA handoff

`make test test-layout test-scale SYSTEM="…/System"`, `make release` and integrity tests on both ZIPs passed. Checks cover the private menu hash and export, layouts, rendering, settings, input and prompt switching. Isolated Wine/Gamescope replays at 1280×720 with sound disabled used copied saves and a diagnostic input source, not shipped code. Gallery checks covered no unlocked posters, one and several, early and repeated Accept, Cancel, Back and restoration of the same thumbnail. These runs span successive builds. Physical controller feel, native Windows, the original crash timing, every hanging location and collecting a new poster during play remain unverified.

Search regular comments for `[Shrek2 4.0 input]` in the local stock databases. Preferred VAs:

| Database | Sites |
| --- | --- |
| `Core.dll.i64` | `0x10109FE0` GetStateFrame, `0x10132860` execGetStateName, `0x1013F8A0` execLocalize |
| `GUI.dll.i64` | `0x100181C5` pre-render input, `0x100224E0` LookUnderCursor, `0x100199B0` and `0x10022B60` release path, `0x10023689` button centers, `0x1002683A` labels, `0x10024A00` sliders, `0x10021AFF` Advanced overlay, `0x10021B12` cursor |

The ASI owns the shader and input changes. The stock modules are annotated, not patched on disk. Keep databases, diagnostic binaries and saves out of Git and release ZIPs.

### 4.0 — 2026-12-29, save loads, cutscene skips and controller input

**Previous ASI SHA-256:** `8808734b3691fa0e30169051e0df0582f10659cf1acf0c10abf06cdc893cc66f`. At that deployment the build, runtime ZIP member and both Faugus `System/Shrek2Widescreen.asi` files matched. The following observations refer to that build.

| Installation | Observed status |
| --- | --- |
| `Shrek 2` | Supported KnowWonder base. Latest log block reports Russian text and voice, gamepad initialization, the private menu, GUI, reversed depth and 3840×2160 rendering at 1920×1080 output. |
| `Shrek 2 RU` | ASI present, **not active**. The latest block ends with `Unsupported files. Restore original KnowWonder game files.` Earlier success lines in the same file are not evidence of this launch. This is a startup rejection, not a Russian button mapping problem. |

**Compatibility decision:** additional EXE/DLL ports were cancelled. Do not remove the validation in `start()` or apply the supported offsets to another build. The two local executables have the same SHA-256 (`4900aa131cf35d4951943f2d6ee831841745af8e5d657ffdcfd7fb012cbaa2ef`), despite `game.exe` vs `Game.exe`. The Russian `Core.dll`, `Engine.dll`, `GUI.dll`, `D3DDrv.dll` and `SHGame.u` all differ; `Core.dll` already fails the first check. `WinDrv.dll`, `KWGame.dll` and `KWGame.u` differ too. Equal DLL sizes do not imply matching code: 1,934,428 bytes differ in the compared Engine `.text` section. Russian `SHGame.u` is 3,333,691 bytes versus 3,109,886; the menu rebuild uses fixed offsets and compact references.

For Russian on the supported build use the [asset importer](README.md#russian-text-and-voices). The separate retail copy uses `Language=Rus`, `.Rus` localization files and `AllDialog.Rus_uax`; the tested base uses `Language=int` with the Russian pack selected. Other official or fan translations can use the documented `Languages/<name>` format if their assets and IDs are compatible. No universal translation or native Russian binary support was implemented. The updater also checks the base `SHGame.u` before replacing an ASI.

#### Save travel and camera ownership

- `KWGame.KWCutScene.LastTriggeredCutscene` lives on the class defaults. The front-end `GameMenu` scene can remain flagged `bInCutScene` with a camera after travel. Loading Save3 from the book reproduced both A and Start dispatching `BypassCutscene | StopMoviePlayback` in gameplay. The scene and player had **different `Engine.Actor.Level` pointers**. `camera::activeScene()` now checks the viewport player's level before accepting the scene. The book shortcut uses that same check. Direct map tests alone missed this regression.
- Old Hunt Save0 restored `FOVAngle/DesiredFOV/DefaultFOV = 80/80/85` without a cinematic write. The same `DonkeyController3` first possessed `Shrek1`, then `Donkey1`, restoring 80 again. `tickWorld` arms recovery on world entry; `camera::afterTick` also tracks controller **and pawn** changes. Wait for possession and stasis to clear. Defer active scenes and unfinished interpolation; leave zoom alone. Restore both settled fields to the player's default, not a hard-coded gameplay angle.
- Final Battle Save2 contains `FOVController239`. `FinalBattle_FGMPreBattle` ends its camera sequence with a five-second move toward 65 and saves on exit. The restored controller continued writing after load. Keep tracking `FOVController.Tick` and `Finish` (`GNatives[0xB8]` and `[0x117]`) in addition to the handoff checks. Post-tick samples showed 85/85/85 on both saves. The pause book is separate: `UCanvas::execDrawActor` defaults to the player angle at `+0x3FC`; the private `SHMenuBook.PerformDraw` supplies 85 explicitly. Gameplay and pause framing were inspected on Save2.

#### Cutscenes and spoken hints

- `PrisShrek_MongoIntro` has two teleports on Shrek's track. With forced playback, action 11 (`RunTo MongoIntro_ShrekLoc2`) could land with a stale fall origin. The log reported `TakeFallingDamage = 1280.22` or `1403.22` and health reached zero even though `SceneEnded` and `EndLevel` still ran. `tutorial::repairSkippedAction` rebases only the Z of `ShGame.ShHeroPawn.FallOrginLocation` (stock spelling), only for forced `ShrekHuman` track 2, actions 7–11. No health write or global damage change. Direct `9_Prison_Shrek` → `causeevent cut_prisshrek_mongointro` → early Space produced 100 HP through handoff, the stock `SHREK TRIGGER ENDLEVEL`, then `Mongo0` at 100 HP in `10_Castle_Siege`. The preceding `PrisShrek_EscapePart3` skip also reached `SceneEnded`. The boss Face and gas TurnTo repairs remain in the renamed handler.
- `KWCutScene` also runs gameplay speech. `Swamp_Briar1` and `Swamp_Lever` had `ForcingFinish` during `WaitForSay`; the latter uses `LockCamTo` but does not possess a camera. `camera::cinematic()` requires `CameraToBeControlled` on the active scene. Space still executes its gameplay binding; the extra bypass is sent only for a cinematic. Movie stop is independent. Replay showed a jump with subtitles, both hints ending without forced completion, Escape opening pause, and `NewSwampIntro` and `Swamp_Clover2` still accepting skips. Sound was disabled; this verifies script completion, not audible playback.

#### Gamepad and menu dispatch

- WinDrv DirectInput sends Joy1–16 as 200–215, including POV up/right/down/left as 212/213/214/215. `UGUIController::NativeKeyEvent` maps 213 like Joy2 (Cancel). Replaying both native POV and plugin input emptied the root book; plugin input alone did not. `hudInput` consumes the legacy button events while `pad::connected`; mouse, keyboard, native controls without a connected pad and plugin navigation remain separate. Repeated left/right kept both main and pause pages populated; Options opened and Cancel resumed play. `check_scale.cpp` covers press, repeat, release and keyboard arrows.
- Physical A/Start (Cross/Options) use press edges independent of gameplay remaps. During the opening book, finish the guarded waits; during a cinematic, bypass once without also dispatching the mapped gameplay action. Otherwise retain Jump and `EscHandler` with the default bindings. The GUI stack still owns Accept/Cancel. Movie skip was exercised through `SH2_Preamble` into the book. The final level-ownership fix was replayed from `Book_FrontEnd` through Save0 and Save3: both book skips worked, Donkey and Shrek jumped, Start paused and Save3 resumed. A forced the Swamp intro and Start forced the prison intro.

**Verification boundary:** `make test`, `make test-scale`, `make release` and `unzip -tq` on both archives passed for the final code. Runtime evidence spans successive fixes, not a full campaign rerun on the final hash. Tests used disposable Wine prefixes, copied saves, headless Gamescope at 1280×720 and `-nosound`. Diagnostic builds replayed controller reports and logged dispatch; native POV was injected through `CauseInputEvent`. No replay code is shipped. Physical controllers, native Windows, every skip timing, audible speech and arbitrary translation packs remain unverified. For regressions, test the full book → load → play path, not just `HP-Test.unr?load=N`. Never test against the only copy of a save.

#### IDA handoff

Search regular comments for `[Shrek2 2026-12-29]` under `analysis/`. Addresses are preferred stock VAs, not offsets in the Russian build. The comments describe ASI behavior; the databases contain the original game code.

| Database | Anchors |
| --- | --- |
| `Engine.dll.i64` | World tick `10422FF2`, canvas `103F8560` / `103F8340`, input `10656198`, pause `10439A50` |
| `Core.dll.i64` | Script localization `1013F990`, VM table `1021B790` |
| `WinDrv.dll.i64` | DirectInput `11105ED0`, event dispatch `11105B10` |
| `GUI.dll.i64` | Native key handling `10018A80`, pre-render navigation `100181C5` |
| `game.exe.i64` | Archive open `10907488`, size probe `10907D75` |
| `D3DDrv.dll.i64` | SetRes `10078094` |

### 4.0 — 2026-12-28, reversed depth (initial build)

`src/depth.hpp` reduces z-fighting with a reversed 32-bit float depth buffer. [How it works](depth.md). Stock depth is D24X8 (`D3DDrv` `100168D9`) with near 1 and far 65536 (`Core` `101CBF78`/`101CBF7C`).

- **Why at the D3D9 layer.** D3DDrv never calls SetVertexShaderConstant, so projection (`10020C21`), ZFUNC (`1002003F`), ZBIAS (`100201D0`) and Clear (`1001A641`) cover all game depth. Engine near/far and matrices stay stock because culling and Deproject read them.
- **Format.** Try `D32F_LOCKABLE`, then `D24FS8`, then the game's own. Reversing a UNORM buffer gains nothing. DXVK exposes `D24FS8` only on Intel and stores it as UNORM, but stores `D24X8` and `D24S8` as 32-bit float on AMD. `ReversedDepth=0` under `[Video]` restores the original.
- **ZBIAS.** Constant bias on float depth can scale with the primitive's depth. It is applied as a projection offset instead, matching the stock distance. Surface GetDesc reports D24X8 because d3d8to9 picks its ZBIAS scale from the format.
- **Evidence.** In `make test-scale`, surfaces 0.25 units apart from 2,000 to 60,500 units sorted wrongly in 26 of 40 native cases and none reversed, on WineD3D and DXVK (Radeon 780M). Side-by-side stock and patched cutscene captures of `1_Shreks_Swamp`, `10_Castle_Siege` and `6_Hamlet` (the last two at x2) showed no rendering differences beyond animation timing. The harness also removes each float format in turn and covers stencil and `ReversedDepth=0`. The swamp intro rendered correctly with `UseStencil=True` and with `ReversedDepth=0`, both at x2. A true integer buffer was not tested. No specific in-game flicker was reproduced and compared. Native Windows, NVIDIA and Intel remain unverified.

IDA comments: search for `[Shrek2 depth]` in `D3DDrv.dll.i64` and `Engine.dll.i64`.

### 2026-12-28 — updated 3.9 build, not deployed

[Gameplay, controller and IDA handoff](2026-12-28-gameplay.md) records the current hashes, native anchors, script changes, test setups and remaining checks. The build fixes poster sizing, saved mode fallback, book and gameplay FOV, menu controls and cutscene skipping. It adds independent gamepad bindings and removes English speech fallback for Russian, superseding older import instructions below. The 78 WAVs are local review files only.

Build and archive checks passed. In isolated runtime tests the bonus, Puss and factory gas scenes reached `SceneEnded` and returned control. The other ten unlocked scripts, physical controllers and native Windows still need playtesting. The installed build below has the same version banner but a different hash.

### 3.9

**Installed and verified, 2026-12-27.** The tested ASI, release ZIP member and Faugus `Shrek 2/System/Shrek2Widescreen.asi` match (SHA-256 `3d6b4fee9ac4a7bb2ff7186d5755f1e87452ee41ff307941eedc9bd71713637f`). Rollback: `Widescreen backups/Shrek2Widescreen-20261227-213136.HJJrBh.backup` under the game root. The live INI and Save0 hashes were unchanged. `make test test-layout test-scale release` and integrity tests of both ZIPs passed. Older deployment notes below describe their respective builds.

#### Runtime evidence and limits

Tests used an isolated game and save copy, Proton-CachyOS, native DXVK and a 1920×1080, 144 Hz Gamescope output at 2× render scale. The overlay measures game FPS, not capture frequency.

- **Dialogue:** the swamp tutorial's closing border took four frames at 60 FPS and ten capture samples at about 430 game FPS (144 Hz capture): approximately 67 and 69 ms. The two `SetCurrBorderHeight` scripts are 79 and 64 bytes. Only their validated float division (`GNatives[0xAC]`) changes. The test does not establish that all draw-time scripts are independent of FPS.
- **Book:** the left edge previously jumped 27 → 24 → 27 in a 480×270 capture. It held at 27 across 25 samples at each checked handoff, including an uncapped pause return. Keep the script's zero tween distinct from the tiny positive native hold duration (see 3.7.1). With automatic skipping off, Escape at startup and Space after returning from The Hunt reached the title, then the menu. The manual path advances the active book and camera sequences past the `CutEnd` wait, not arbitrary cinematics.
- **Delete mode:** Escape cancelled slot selection and restored Options. Both test saves retained their hashes. The change is in the private `SHGame.u` front-end key handler, not a global Escape override.
- **Art:** the English and Russian packages differed in 57 mip chains across ten texture packs. Moving the test spawn to the Hunt signs allowed Russian → English → Russian checks in one loaded map. Both signs changed without travel. This is not a visual check of every changed texture. Keep the original package open for lazy reads; use the selected language's render interface, not a replacement file under a live linker.
- **Fonts:** inspected English and Russian menus with both Original and Russian faces. The native strip needs horizontal sampling margins and a corrected origin; the 27-pixel `SHBigInkFont_PageA_New` cells need a one-texel horizontal shift. The fixes apply to the draw paths, not particular labels.
- **Menu brightness resolved in 3.9.** The user confirmed that the menu no longer dims on their desktop. Across borderless → exclusive → windowed → borderless, a fixed page patch stayed at 144.6/255 at both 60 FPS and uncapped in the isolated test. Minimizing with an active options page could leave the front end paused; after focus/display recovery the log showed `SetPause: False`. The pause imbalance was not proven to cause the dimming. Clearing actor render data during the switch produced a black book and was rejected. Native Windows and a full campaign remain unverified.

#### IDA handoff for 3.6–3.9

Search regular comments for `[Shrek2 3.9]` in `analysis/`. These are preferred addresses in the **stock** images. Package bytecode and ASI behavior are described at the nearest native boundaries; the annotations do not modify executable bytes.

| Database | Anchors |
| --- | --- |
| `Engine.dll.i64` | Active tick `10422FF2`, clamp `10439BFD`, ladder layout `10430AA0`, input `10656198`, book animation `10664FC4`/`104E5940`, startup `1041BBF4`, audio `104DAFF4`, texture `10664AF4`, cards `10654EEC`, glyphs `103FA4ED`/`103FA51C`/`103FA8E5`, pause `10439A50`/`103F2030`, lighting `104F03A0`/`103E53B0` |
| `Core.dll.i64` | VM table `1021B790`, float division `10136DF0`, blink `10136910`, localization `1013F990`, dynamic audio `1013FFCD` |
| `GUI.dll.i64` | Delete selection `10018A80`, options rendering `10021AFF` |
| `WinDrv.dll.i64` | Focus `11103250`, rasterization `11103F70` |
| `D3DDrv.dll.i64` | Mode selection `100164E7`, display change `10078094` |
| `game.exe.i64` | Language pack reads `10907488`, size probe `10907D75` |

#### Implementation notes

`KWCutTextController` advances each border by its height divided by four per draw. Scale that step by elapsed time relative to 60 Hz only in `SlideIn` and `SlideOut`. `SHMenuBook` uses separate animation channels for the turn and hold. Use `HoldLastFrame` through `WaitForAnim` and no script crossfade into the single-key pose. `OnGameMaximize` omits `ShowMaximized` for active GUI pages. Resume only a paused `Book_FrontEnd` after focus or display changes, never an in-game pause.

Use separate texture aliases at `UTexture::GetRenderInterface` so a language change does not redirect an existing linker's lazy texture reads. Native text uses 256-wide strips, with wrapping at the first column. The big ink bitmap's cell rectangles start one texel before the artwork.

### 3.8

`UGameEngine::Init` reads `DefaultLocalMap` at Engine `0x1041BBF4`. Substitute the front end only for the preamble at this call; explicit map arguments and story movies bypass it. The abbreviated `GameMenu` camera and book sequences reuse the original page turn and missing-line terminator. Returning an empty action does not end a sequence.

`User.ini` stores `SaveNDate` and a translated `SaveNName`, not a chapter ID. The hover caption joins them. Resolve the name against the installed `HpMenu` chapter keys and leave the prefix untouched. `SH_Hud.Loading_Elements` contains pre-rendered localized cards. Load those separately rather than switching the entire HUD. The two splash images use `FWindowsBitmap::LoadFile` in Window.dll, independently of the texture loader.

### 3.7.1

Returning from the swamp to `Book_FrontEnd` at uncapped FPS, the camera stayed on course while the cover briefly swung back across the title. `GameMenu.int` switches from `BookOpen` to the single-frame `OpenedStatic` and from `Page1Turn` to `Page1TurnedStatic`. `USkeletalMeshInstance::PlayAnim` treats zero tween time as 100 ms for these holds. Request a positive duration short enough to complete in one update. Freezing before the script activates the channel lets its weight fade to zero.

`SHGame.u` has 221 direct `AllDialog` imports including `pc_shk_ShrekEmote_*`. They bypass dynamic loading. At the `CheckHearSound` call to `eventClientHearSound` (`0x104DAFF4`), resolve references from the other language's package before playback. The original object remains valid if loading fails.

### 3.7

Supersedes the 3.6 fixed step. The primary level call forwards the original delta. Engine `0x10439BFD` compares it against `0x106708A0` (sole reference); keep the zero-time fallback and lower the positive-time threshold. The book camera uses `FlyToDelegate.StateFlyTo.Tick` and `GameMenu.int` schedules its cues in seconds.

Retail `KWGame.u` export 422, `KWPawn.Tick`, subtracts `dtime` from `fBlinkingTime` but tests `Rand(200)==0` every tick. Match the expanded bytecode at the argument, not every Rand call. `Core.dll` `execRand` is at `0x10136910`; `execJump` reads the node script at +76. `KWGame.dll` `performPhysics` calls `StepUpDownStairs` at `0x1000B703` after native movement. Only the initial visual step distance changes, not the pawn's collision position.

`D3DDrv.dll` SetRes enumerates 16-byte modes at device +0x466C. Its selector honors +0x4158 at 60 Hz and below only with +0x4134 set. Use both temporarily; read the actual backbuffer and fullscreen frequency after SetRes.

### 3.6

`UGameEngine::Tick` calls the active level at Engine.dll `0x10422FF2`. `0x10423012` and `0x10423042` handle other levels. `ULevel::Tick` (`0x10439A90`) advances level time before clamping actor delta to 0.0005–0.4 seconds. At 2,400 FPS that minimum alone advances actor deltas 20% too fast. The ASI replaces only the primary dispatch with fixed steps. Input processed by the player controller shares the simulation rate. The reference is the observed 60 FPS limiter, not proof of an original design target. Draw-time scripts are outside this hook.

The stock and Master_64 Prison Steed maps differ at one byte (zero-based 186153), in the Z float of `AutoLadder513`. Match name and original XYZ on world entry. `ULevel` actors are at +48, count +52; `FarMoveActor` (`0x10430AA0`) reads location at +336. The Shrek-2.2 clone has identical Engine.dll, KWGame.u and SHGame.u; its 120 FPS cap is not used.

### 3.5

**Built and packaged; not deployed.** The 3.5 `build/Shrek2Widescreen.asi` SHA-256 is `f572926b82d3f4f323cbe5652042baf87e948c0d6507d5fafa332c88bb5ef83a`. The English Faugus ASI identifies itself as **3.4** (`04e9a3449c0bdd9fbdea5c1f82cae2cfa7700f8479bee2a14f25d7e085d3688e`), also the last launch in its log. The 3.5 runs used a disposable Wine profile and game copy under headless Gamescope/DXVK. Earlier deployment and restart instructions below are historical.

#### Rendering and menus

- The long `pc_dnk_SwampMove_14` line was submitted at x = −169 on a 1440×1080 canvas. Style 2 dialogue is positioned by script before `WrappedPrint`. Measure the final face, center within a safe width and split an oversized single row without rewrapping pre-split rows.
- The loading, saving, solid loading and timeout cards are DXT5 images in `SH_Hud.Loading_Elements`, not text widgets. Leave the source HUD in English and reuse the card's blank inner strip under live Russian lettering.
- For dialogue, use 96% of the physical clip width. The canvas transform still adds the 4:3 book margin. At 1920×1080 the first centering attempt put the ink midpoint at x=1200 instead of 960. Subtract half the difference between ClipX and canvas SizeX (`+0x64`) from OrgX for this draw only. For scaled bitmap rows, measure at the final scale: summing truncated glyph advances is not the same as scaling their sum. Native strips scale as one run.
- Atlas bleed and clipping are separate. Keep samples inside the cell, trim detached edge pixels and clip destination tiles after scaling, without shortening the pen advance. Preserve joins between native strips. [SilentPatch's pixel-alignment discussion](https://silentsblog.com/2026/07/31/silentpatch-2026-update/#grand-theft-auto-iii) is a reference, not evidence about this engine.
- Original uses the shipped Latin bitmap for matching Cyrillic shapes (including М → M and С → C) in mixed menu runs. The round M is also present in English. Book Ink supplies missing forms; these and the rendered popup captions are adaptations, not recovered Cyrillic artwork. Russian uses Tahoma. Retain the base `SH_Fonts.utx` and `SH_Hud.utx`; the four differing HUD cards are `loading`, `loading_solid`, `saving`, `timesup`. Replace only the inner 192×34 region at (32,14) of each 256×64 card. Stretching a full-height strip visibly broke the rails.
- Potion Menu uses a reflected `SHOptionLabel` like Jump, not slider caption text. The seventh button has its own field and the label uses `menuitems_S2W`. Advanced still draws the original tab underneath, so hiding its tiles alone does not hide scripted help. Suppress bottom-bar text on both canvas print paths while Advanced is open. This leaves the bar blank; it does not add custom descriptions. On the regular Game page, Jump, Potion Menu and Attack all retained “View Game Options” after returning via the tab.

#### Live settings and speech

- `execLocalize` resolves keys before wrapping. Keep control strings in their original form and translate at draw time, including joined key names. Cache imported UTF-16 tables rather than repeatedly reading missing virtual-key entries through Wine's profile API. Select the face at draw time and keep generated fonts rooted. Existing cached artwork is not evidence of a text-switch failure.
- At `execDynamicLoadObject`, try `S2Dub.<id>` with `Russian\Voice\AllDialog.uax` for top-level `AllDialog.<id>` requests when Russian voice is active. The separate name prevents reuse of an already loaded English object. On lookup failure retry the original request. The `S2Dub` package was observed in the game log; this does not prove which sample played. The 78 English-only exports audited below are **not** 78 proven silent lines. No replacement recordings were added.
- Wait for profile creation before applying High. A pre-existing custom profile is not equivalent to a missing profile. The posted apply handler must call `advancedConfig::load()`, not the display loader. Core `StaticExec` dispatches `SET` to `GlobalSetProperty` for instances, defaults, change notification and persistence. Refresh the device for graphics changes; D3D9 presentation parameters carry V-Sync and buffer count on create/reset. A brief blank during refresh is possible.

#### Verification and remaining limits

| Check | Evidence |
| --- | --- |
| Release | `make -j4 release test test-layout test-scale test-close` passed with the sandbox System directory. Both ZIP integrity checks passed. Layout included 1024×768 through 5120×1080; render-scale checks included x4 at 1920×1080. |
| Dialogue | The isolated intro requested `pc_dnk_SwampMove_14` and `_24` early. English 1440×1080 and Russian 1920×1080 captures show the jump prompt on two centered rows and the long Russian clover line within the viewport. Russian 4:3 was also checked during development. See [dialogue](screenshots/3.5/dialogue.png). |
| Book and cards | [English/Russian keys](screenshots/3.5/keys.png), [Advanced hover](screenshots/3.5/advanced.jpg) and [Russian loading](screenshots/3.5/loading.png). Autosave created a slot, but the captured transition showed a character animation, not proof of the saving card. Solid loading and timeout were not separately captured. |
| Settings | A new profile showed High: 16× anisotropy, V-Sync and triple buffering on, mip bias −1. Switching to Low without exiting gave 1×, both off, bias +0.25. Confirmed text changes in the running book. Settings writes alone do not prove every audio, input or rendering effect. |

Not verified across all languages, every resolution or native Windows. No global water/flower fix: the geometry experiment remains reverted. Do not infer a new 8K gameplay test from the x4 surface check. Screenshots and IDA databases are local project evidence, not release ZIP contents.

#### IDA handoff for 3.5

Search regular comments for `[Shrek2 3.5]`. Addresses are stock virtual addresses, not ASI addresses. The script edits live in `src/menu.hpp`, not in a modified retail package.

| Database under `analysis/` | Sites | Anchors |
| --- | ---: | --- |
| `Core.dll.i64` | 4 | Localize `1013F990`, dynamic load `1013FFCD`, SET `10166300`, property update `10165290` |
| `Engine.dll.i64` | 9 | WrappedPrint call `103FB510`, DrawString `103FA1B0`, tile `103F88A0`, canvas slots `10654EEC/10654F0C/10654F10`, strip X `103FA4ED`, frame reset `103F8720`, movie open `10459C98` |
| `GUI.dll.i64` | 3 | Tab draw `1001EC40`, post-render `10021AFF`, slider caption `10024A00` |

### 3.4

- The water and flower vertex edits below were reverted. Moving one sheet exposed more seams and did not fix the other coincident surfaces. No global depth bias is applied.
- The Russian and English executables here are identical, but the Russian DLLs and script package are not. Check the five offset-sensitive files, not the executable hash. The file redirect still needs the executable's `CreateFileW` import.
- Retail WinDrv `0x1110419F` requests weight 700 instead of 400. Russian SAPFont names Tahoma. Book Ink is an independently drawn, private memory font; English Original continues to use the game's bitmap atlases.
- Engine `0x103FA2C9` measures a complete native run through viewport `+0xD0`. `ClippedStrLen` truncates character widths individually. Native drawing at `0x103FA4ED` adds the unscaled 256-pixel strip offset to the scaled line. Use the same horizontal scale as `0x103FA4BD`. The scratch bitmap must hold the unscaled source run, not just the output width. Pin cache hits until the frame reset at `0x103F8720` so later hover text cannot overwrite submitted tiles.
- `Tab_OptionsGame` discovers automated buttons by reflected field. Give the seventh button its own field, not a second element of `btnKeyAttack`. The Game page uses `LoadPotionSelectMenu`; the skip command no longer falls through to opening potions. Tutorial text is resolved by localization ID before line wrapping.

### 3.3.2 source changes

`SH_Fonts.utx` has detached ink **inside** the DXT5 `SHBigInkFont_PageA_New` cells. For example, F (204,85,15,27) and R (178,113,16,27) have peak alpha 223 and 194 in column zero and zero in column one. Insetting UVs alone still leaves the dots at 2×. Trim that column from the affected quads, preserving the advance and the right edge.

- IDA: GUI `0x10024A00` is the caption call after the slider track and thumb. Both use `options_button` (64×64), but the brightness track at 1080p is only 20 pixels tall. Engine `0x103F6DD0` crops the source when the target is shorter than the material. Generate slices at reference size and scale the result, not just the seams.
- `DrawTextJustified` at Engine `0x103F5740` submits `Видеодрайвер` in a 0×0 box and `Аппаратное обеспечение` in a −18×0 box in the 1080p Wine trace. Skip empty rectangles before native drawing. `0x103FA1B0` clips bitmap glyphs before scaling; clip the scaled tiles to the original bounds and keep supersamples inside the atlas cell.
- The first swamp's `Model1` water quad starts at serialized object offset `0x10756`. Its four upward vertices are at Z −296, under parts of the pond beds at roughly −295 and −293. DXVK draw isolation showed the terrain occluding it. Engine `FBspVertexStream::GetStreamData` at `0x10347E60` copies 40-byte vertices. Change only the matching quad in the upload. `FStaticMeshBatchVertexStream::GetStreamData` at `0x104A50B0` concatenates inclusive section ranges. The eight-vertex `3_The_Hunt_SM.flower_patch_blue` cards dip 6.52 units below their pivot. Avoid changing global depth bias or disabling depth writes.
- Speech audit: the English and Russian `AllDialog.uax` contain 2,947 and 2,874 exports respectively, with 2,869 matching IDs. The 78 English-only IDs comprise 71 bump lines and seven scripted lines. `BumpSet.int` references `pc_pst_bumpline_264` and `pc_pst_bumpline_1172`; `Cutscenes/PrisShrek_MongoIntro.int:22` references `pc_shk_ShrekEscPrison_2`. No direct references found for the other 75; dynamic use cannot be excluded. Russian-only IDs are `bgy_bumpline_3295`, `elf_bumpline_695`, `pst_bumpline_1087`, `pst_bumpline_289`, `pst_bumpline_311` (all prefixed `pc_`). None is a direct replacement. The other 25 sound packages match. Keep the original fallbacks rather than assigning different takes by subtitle similarity.

### Previous deployment

**3.3.1 is installed in English Faugus.** The ASI SHA-256 is `360bdfabb3a26ad0ec046fd6d89d771e2a01f13955307b30691f94b2efbcb011`. `System/Russian` is a private import, not part of either ZIP. Keep the English originals. Use Options → Game → Advanced for independent text and voice settings. Restart to apply.

The latest live 3.3.1 launch reports Russian text and voice, Custom quality, borderless 1920×1080 with a 3840×2160 scene, and D3D9 StretchRect movie playback. The installed INI selects Screen Edges. These are launch and configuration observations; the visual checks below used an isolated Wine copy.

### IDA handoff for 3.3.1

Search for `[Shrek2 3.3.1]` in the local databases. These 22 comments describe the stock instructions and data used by the ASI, not changes to the game binaries. The existing GUI comment at `0x10021AFF` is retained. The renderer database has no new sites for this update.

| Database | Sites | Start here |
| --- | ---: | --- |
| `analysis/game.exe.i64` | 3 | Archive open `0x10907488`, size probe `0x10907D75` |
| `analysis/Core.dll.i64` | 3 | Font decision `0x10158930`, cache `0x101D658C`, global language `0x1015F830` |
| `analysis/GUI.dll.i64` | 4 | Font selection `0x10019C28`, Advanced draw `0x10021AFF` |
| `analysis/WinDrv.dll.i64` | 3 | Native font construction `0x11104010`, rasterization `0x11103F70` |
| `analysis/Engine.dll.i64` | 9 | Native and bitmap draws `0x103FA51C` and `0x103FA8E5`, sound serialization `0x103EB8C0`, movie open `0x10459C98` |

The previous Engine, GUI and WinDrv databases are backed up in `build/ida-pre-331-vjvb5noc/`. Keep databases and backups out of both ZIPs.

### 3.3.1 Russian Advanced menus and HUD counters

Russian text localizes all three Advanced pages without translating saved setting values. IDA shows Engine.dll drawing native strings at `0x103FA51C` from an atlas cache at `0x107E3E18`. The allocator at `0x103F9C60` stores each texture pointer at the start of a 16-byte entry. These textures lack the bitmap materials’ `Font` names. Match the live atlas within the same counter bounds used for bitmap digits.

Wine at 1920×1080 with x2 render scale: verified all three Russian pages and the coin and potion numbers in both HUD positions. See `screenshots/ru-advanced-*.jpg` and `screenshots/ru-hud-*.png`. The package and scale checks passed.

### 3.3 Russian text and speech

- IDA: game.exe `0x10907440` and `0x10907D30` both open read handles through CreateFileW on Unicode Windows. Redirect those reads only. Core.dll `0x10158930` caches NeedSAPFont at `0x101D658C`. Enable that cache for Russian text without changing the engine package language. GUI.dll `0x10019B40` uses SAPFont. Engine.dll `0x103F8BC0` checks font +0x74 for native glyphs. Some HUD subtitles still request bitmap fonts. For Cyrillic in those calls, use WinDrv's CreateNativeFont (viewport +0xC8, `0x11104010`) for measurement and drawing.
- Engine.dll `0x10459C98` opens Bink movies by name. Other BinkOpen sites pass sound buffers. REA PE import evidence: game.exe `ev_5856e8b96c07b505848df5043c39c11ea45e48db1263fc85690704d85a1ac447`, Engine.dll `ev_ec2648c4626dc05cd56497442ca22010a68c61ee0acfc5736999f1d956d43ca0`.
- All 5,592 translation keys match. The importer keeps the English speech package identity and export order. Verified every payload and relocated lazy end against the sources: 2,869 Russian recordings, 78 English fallbacks. Five Russian-only IDs have no matching English export.
- Wine, headless Gamescope, 1920×1080: checked the main and pause menus and persisted selections. For `pc_dnk_CarHijack_61`, recorded gameplay audio correlated with English at 0.971 under Russian subtitles and Russian at 0.988 under English subtitles. See screenshots/language-*.jpg. Package and scale tests passed. Native Windows, commercial playback and full-game coverage remain unverified.

### Previous 3.2 installation

**3.2 was installed in the English Faugus copy.** The installed ASI and local build have SHA-256 `bf58e8df752a80715429aa99fb43ad07851e90c82ecc85f09c3cc46543c5f5ab`. The latest launch block reports successful Engine, WinDrv, D3D, SHGame.u, GUI and D3D9 initialization. These are observations of the installation at handoff. The isolated test results below describe other settings.

| Live setting | Verified value |
| --- | --- |
| Display and rendering | Borderless Fullscreen, 1920×1080 output, x2 scene at 3840×2160, Screen Edges HUD |
| Quality | Custom. V-Sync is off, which differs from High. Anisotropy is 16x and triple buffering is on. |
| Playback | The log reports D3D9 StretchRect from 800×600 to 1920×1080. EAX and 3D Sound are enabled in the INI. |
| Input | Space is Jump. Ctrl is BypassCutscene and StopMoviePlayback, which also opens the potion selector during play. |

**Configuration layers.** System/Default.ini and System/DefUser.ini match their original .bak files byte for byte. The generated Documents/Shrek 2 profiles were rebuilt from those templates with save metadata, save path, active slot, sensitivity and volume retained. The save checksum matched before and after migration. The old plugin and five INIs are in `Widescreen backups/pre-stock-dgd_p0ep` beside System. That folder contains historical slot metadata. Avoid restoring it over more recent progress.

The installer updates the ASI. The ASI applies the settings in `src/advanced.hpp` to the generated profiles at startup. It does not read Master's ZIP. First launch with a stock profile defaults to High. Low, Medium and High map the 20 varying settings from Master_64's Low, Mid and High profiles. Independent preferences such as EAX and controls are separate. A managed quality override can produce Custom even if the corresponding field is hidden. Numeric formatting alone does not. Re-selecting a preset resets its quality group. For hand edits, let pending changes apply first, quit, edit the Documents profile and relaunch.

### 3.2 Borderless resolution, quality presets and input

- In borderless, SetRes honors the requested viewport size. Keep the monitor-sized popup and present the entire D3D9 backbuffer to the entire client. With the original destination rectangle a smaller image only updated the top left. Map client positions back to viewport coordinates after WinDrv handles mouse motion. Separate BorderlessWidth and BorderlessHeight from the framed window settings.
- UCanvas::DrawTileStretched at Engine 0x103F6DD0 uses fixed pixel margins. The +0x9C vtable hook tracks the current nine-slice material and moves the inside edges according to height/1080, limited to half the available dimension. Dropdowns use SHOptionsBtnSolid and the native selection material without an extra light fill.
- Intercept D3DDrv at 0x1002442D before locking the output. Upload each Bink frame into a cached movie-size D3D9 surface and StretchRect it to the backbuffer. Release on Reset or teardown. Retain the CPU fallback. At 7680×4320 the log confirmed the GPU path for an 800×600 movie. Actual frame rate was not measured.
- Advanced settings are in src/advanced.hpp. Low, Medium and High track Master_64's 2024 Low, Mid and High profiles. Compare numeric values independent of decimal formatting. Custom is derived from the active quality fields, including technical and texture settings. A preset resets the whole quality group. Changing one field queues only that field. Read and consume pending changes on the next launch before UE caches config. Independent controls and EAX preferences survive preset changes. Keep the native texture choices distinct so the stock UI can still identify High.
- BypassCutscene also invokes the potion selector during play. Move the full binding and StopMoviePlayback to Ctrl and use Jump alone on Space. Keeping BypassCutscene on Space opened potions on a jump.
- The package, layout, close and D3D9 test targets passed. The D3D9 harness covers movie upload and Reset, preset selection, manual edits before and after initialization, and preservation of a custom bias across V-Sync changes. Wine with headless Gamescope and d3d8to9 confirmed an 8K borderless client with 1920×1080 presentation after Apply and Keep Settings. A restart used the saved dimensions. The isolated stock profile matched all 20 varying High settings. Checked the three pages and changed 16x to 8x (screenshots/advanced-32-custom.png). Tested Ctrl in a saved game. Sound output, physical controls and native Windows remain unverified.

### 3.1 Native book, dropdowns and mouse

- IDA shows UGUITabControl::Draw dispatching the active tab at GUI.dll 0x1001EC40. drawTab suppresses only the two Video panels' tiles while Advanced is open. Their draw calls still supply the live dropdown material and caption style. The original book, tab row and Back button remain visible. Add future settings to the Choice list. The original help text in the footer can still reflect the underlying page.
- The GUI.dll test at 0x10021B17 skips the software cursor on Windows-pointer viewports. cursorTest masks that check only in borderless. Keep the viewport flags for NativePreRender input, hide the system cursor over the focused client and let the normal game cursor draw.
- Fullscreen also reads absolute client positions at WinDrv.dll 0x1110A416 and GUI.dll 0x10021B95. The 3.0 pointer adjustment required viewport flag 1, which excluded fullscreen. Both absolute movement and GUI axis input now use width/1920 and height/1080. Large jumps reset the accumulator, and movements at the edges are clamped.
- Tested in an isolated English Wine copy with d3d8to9 under headless Gamescope. Synthetic fullscreen input of (+96,+54) moved (900,500) to (996,554) at 1920×1080 and (1050,590) to (1178,662) at 2560×1440. At 1440p Left changed Fullscreen to Borderless Fullscreen. Two Down presses and Enter in the scale list selected x1.5 and logged 3840×2160. In pause the HUD dropdown saved Centered and the book Back button returned to Video. See screenshots/advanced-31-fullscreen.png, advanced-31-borderless.png and advanced-31-pause.png. All four test targets passed. Native Windows, DXVK and physical input remain unverified.

### 3.0 Advanced video and scaling

IDA Pro analysis used temporary copies of GUI.dll.i64 and the supported WinDrv, Engine and D3DDrv DLLs. That 3.0 pass left the project database unchanged.

- GUI NativePostRender at 0x10021AFF runs after the menu stack and before the cursor. The slider caption hook exposes Advanced on either Video page. The panel owns clicks and Escape while open. Add future plugin controls to drawAdvanced and hudInput. The underlying menu can still display its last help text in the footer.
- GUI NativeKeyEvent at 0x10018A80 applies relative axes 228/229 to controller +0xAC/+0xB0 using sensitivity at +0x128. Scale the delta before forwarding. WinDrv at 0x1110A416 also samples the system cursor for absolute input. Adjust small pointer movements in focused menus with the Windows cursor active. Both paths use viewport height divided by 1080.
- GUI font selection uses a reference book width of 1440. Engine UCanvas vtable at 0x10654E78 slots +0x94 and +0x98 measure and draw clipped text. Five WrappedPrint callers cover wrapped measurement and drawing. Scale both axes by canvas height divided by 1080. Bitmap rounding can still change individual glyphs.
- D3DDrv UD3DRenderDevice vtable at 0x10078020 slot +0x74 points to SetRes at 0x10001672. src/display.hpp requests a windowed device and monitor bounds for borderless. The WinDrv window pointer is at viewport +0x198 with HWND at +4. Follow ResizeViewport at 0x11107040 by holding viewport +0x1A8 during window placement. Without that guard WM_SIZE triggered 33 nested SetRes calls on a return to borderless. The guarded 1440×810 to 1920×1080 test showed one switch.
- Wine with headless Gamescope and d3d8to9 showed Advanced from both menus at 2560×1440. In pause, selecting Screen Edges and x1.25 saved both settings and logged 3200×1800. The mode cycle reached fullscreen, 1920×1080 windowed and borderless. Gamescope kept the outer surface fullscreen during that cycle. A separate windowed launch confirmed a 1440×810 client at (240,148). See screenshots/advanced*.png. All four automated targets passed. Check physical pointer feel, multiple monitors, DXVK, native Windows and 4K in-game separately.

### 2.9.2 device limits

**2.9.2 was installed and verified by file hash.** The previous ASI is preserved in `build/Shrek2Widescreen-2.9.1.backup`.

The CreateDevice hook in `src/scale.hpp` calls IDirect3D9::GetDeviceCaps with the wrapper's adapter and device type before creation. It caches the two texture limits for the active device. A failed query retains the x4 ceiling. Both ScaleMenu and allocation use the same rounded pixel calculation, stepping down by 25 percentage points until both dimensions fit. The menu uses the physical viewport width and canvas height. Allocation checks the actual backbuffer after mode changes and saves a reduced scale if necessary. Native x1 needs no extra targets. The existing x1 fallback handles allocation failures including insufficient VRAM.

All four make test targets passed. The standalone Wine harness compared cached limits with the driver, simulated width and height restrictions, checked rounding, one-, five- and nine-entry lists, scrollbar visibility, selection and reduction to x2 and x1. The x4 readback at 1920×1080 remained 16/255. In-game, DXVK and native Windows checks for this change remain pending.

### Previous deployment

**2.9.1 launched twice in English Faugus.** Checked on 25 December 2026. Both latest launch blocks in `System/Shrek2Widescreen.log` report the Engine, WinDrv, D3D, SHGame.u and GUI hooks, followed by `Render scale: Direct3D 9 device active` and `Render scale: 3840x2160 -> 1920x1080`. The current INI has `[Video] RenderScale=200` and `[HUD] Position=Screen Edges`. The allocation message records surface dimensions. Visual checks came from the separate Wine copy.

| Item | Verified state |
| --- | --- |
| ASI | At deployment the 2.9.1 build, runtime ZIP and English installation matched SHA-256 `9c6ac3d75bc64a3da5890b6c33cedf2115762119ee17f384c05d0859f34d71a5`. |
| Loader and wrapper | The installed winmm.dll matches the packaged Win32 loader. The separate d3d8.dll matches the d3d8to9 build identified below. |
| Rollback | Close the game and copy `build/Shrek2Widescreen-2.9.backup` over `System/Shrek2Widescreen.asi`. Backup SHA-256 is `0ab019c8705a0bf56c90266e4ab019c8f4c337d933322969f96ba2dac4d6b967`. Keep the wrapper, loader and settings. |
| Scope | The English installation was checked. The Russian installation and native Windows remain unverified. |

### IDA Pro databases

Open the local `analysis/*.i64` files in IDA Pro. Each holds a separate 32-bit module. The table below covers the earlier 3.2 pass. The recorded input SHA-256 values match the installed originals. Addresses below are preferred virtual addresses. GUI and D3DDrv share a preferred base, so select the correct database first.

| Local database | Base | New site / function comments | Key addresses |
| --- | --- | --- | --- |
| GUI.dll.i64 | `0x10000000` | 9 / 2 | Tab dispatch `0x1001EC40`, Advanced draw `0x10021AFF`, software cursor `0x10021B12`, input `0x10018A80` |
| D3DDrv.dll.i64 | `0x10000000` | 7 / 1 | SetRes slot `0x10078094`, movie intercept `0x1002442D`, fallback `0x10024433`, completion `0x100244F1` |
| Engine.dll.i64 | `0x10300000` | 4 / 1 | Canvas slot `0x10654F14`, nine-slice drawing `0x103F6DD0`, tile coordinates `0x104B6780` |
| WinDrv.dll.i64 | `0x11100000` | 5 / 1 | Pointer sampling `0x1110A41D`, client conversion `0x1110A436`, X/Y stores `0x1110A447` and `0x1110A455`, guarded resize `0x11107549` |

Search for `[Shrek2 3.2]`. All 30 new comments were checked after saving, closing and reopening the four databases. The original 35 GUI annotations were compared by address, comment type and text before and after. Keep these local databases out of the release archives. A pre-edit GUI copy is in `build/GUI-before-3.2.i64`.

#### Earlier GUI annotations

Open `analysis/GUI.dll.i64` from the local project. This is the IDA database for the original **32-bit GUI.dll** at image base `0x10000000`. The input SHA-256 is `8a964d576f315ddc6a3bbcf4b86d44c36a7d86ae70a350f7bf78a75f38fe7e08`, matching the English installation. The database was saved, closed and reopened in IDA Pro. All 28 instruction comments and seven function comments tagged `[Shrek2 2.9.1]` were verified after reopening. The database preserves stock code and names. The ASI applies its hooks in memory at launch. Keep the database local and outside both distribution ZIPs.

| Jump to | What to inspect |
| --- | --- |
| `0x1001E1D0`, `0x1001D830` | Combo placement, eight-row default, font measurement and row height |
| `0x1001D970`, `0x10024440` | Selection material, color, row alignment and caption drawing |
| `0x1001D290`, `0x1001D120` | Scrollbar sizing and track drawing |
| `0x10024A00`, `0x10018A80` | ASI caption and input hook sites for the added Video controls |
| `0x10021ACD`, `0x1001D9A4` | Per-frame state reset and input priority for stock lists |

The remaining annotations cover mouse coordinates, slider release, poster bounds and hit testing. For D3D9 device handling use `src/scale.hpp`. The GUI database covers the menu side of this feature.

## Render scale history

### 2.9.1 Stock dropdown appearance

IDA Pro decompilation of GUI.dll shows UGUIComboBox::PreDraw at 0x1001E1D0 sizing a popup with eight rows by default and placing it above the field on overflow. UGUIVertList::PreDraw at 0x1001D830 measures the font via canvas slot 0x94. UGUIVertList::Draw sets the canvas color at 0x1001DBD3 and calls slot 0x9C at 0x1001DC07 for selection. GUI.u identifies GUIContent.Menu.PulseFill. A Resolution tile trace at 1920×1080 showed full_options_button, BorderBoxA2, BorderBoxD and ArrowBlueUp/Down on a 318×234 popup with a 54-pixel scrollbar. ScaleMenu reuses the GUI styles and materials, centers list text and opens upward to avoid the bottom bars. It handles its own selection and dragging.

Tested in the isolated Wine copy with d3d8to9 at 1920×1080. The main menu saved x2 and dragging reached x4 without changing the selection. After the final nine-pixel inset adjustment, both menus showed x2 selected. See screenshots/render-scale-native-main.png and screenshots/render-scale-native-pause.png. All four test targets passed. Native Windows and additional menu sizes remain unverified.

### 2.9 Render Scale dropdown

`ScaleMenu` in src/plugin.cpp displays four rows with the existing Video box style and drop_down arrow. The GUI frame hook clears the arrow reference before the next page draw. A tile trace at 1920×1080 showed the Texture Detail arrow at canvas (653.49,511.38) with size 39.96 and UVs (0,0) to (64,64). Engine.WhiteSquareTexture supplies an opaque list background across the lower book artwork. Only a press and release on the same row saves a scale.

In an isolated Wine game copy using d3d8to9 at 1920×1080, the main menu loaded x1.25, scrolled via the down arrow and saved x1.5. After loading a save, the pause dropdown showed x1.5 selected. Mouse wheel scrolling reached x4 and clicking outside preserved x1.5. See screenshots/render-scale-dropdown-main.png, render-scale-dropdown-pause.png and render-scale-dropdown-x4.png. All four make test targets passed, including simulated direct selection of all 13 scales on both pages, scroll bounds, Escape, outside dismissal and INI reload.

### 2.8 Render scale to x4

Version 2.8 introduced values from 100 to 400 in steps of 25. Version 2.9 replaced cycling with direct selection. Above x2 a third cached surface at twice the output width and height keeps each linear reduction at or below 2:1. Reset, fallback and final device release drop all three surfaces. The Wine harness checked all 13 menu labels, INI persistence, temporary device references, pixel readback, reset and shutdown. A single white source pixel on black yielded 16/255 at x4 for 320×240, 427×240 and 1920×1080 output. The largest source was 7680×4320. Package, layout and close tests passed. The English 2.8 log recorded allocations up to 7680×4320 at 1920×1080 output. Image quality and sustained gameplay above x2 remain unverified.

### 2.7.2 verification

An isolated Wine copy with d3d8to9 at 1920×1080 showed Render Scale in both Video tabs. See `screenshots/render-scale-main-2.7.2.png` and `screenshots/render-scale-pause-x175-2.7.2.png`. On 2.7.1, temporary Release calls discarded both surfaces every frame. The 2.7.2 hook retains the pair through temporary device references. The test recorded one allocation at 2400×1350 through main menu, swamp gameplay and pause, then one each at 2880×1620 and 3360×1890 after two clicks. The test INI saved 175.

### 2.7.2 Render scale

Zword PE imports show Direct3DCreate8 at IAT RVA 0x12EF58 in the supported D3DDrv.dll. The local d3d8.dll (SHA-256 `900b33cd1cca7b0eefbc5915c3a7c5561946d5e087a5825263a8990e4f3cd706`) imports Direct3DCreate9 at IAT RVA 0x19164. D3DDrv Lock at 0x100013A2 (`e929180100`) jumps to 0x10012BD0. Unlock at 0x10001505 (`e9f61b0100`) jumps to 0x10013100. The calls at 0x10012E79 (`ff9188000000`) and 0x100132BD (`ff918c000000`) match the IDirect3DDevice8 BeginScene and EndScene slots. These observations are static.

`src/plugin.cpp` locates the wrapper import by name. `src/scale.hpp` hooks the resulting D3D9 device, redirects the main scene to larger color and depth surfaces, scales viewports and clears, then downsamples with linear StretchRect after EndScene. The swap chain keeps the selected mode. This path assumes a single game device with a depth buffer and no swap chain MSAA. The INI stores 100, 125, 150, 175 or 200 under Video / RenderScale. The control sits below Object Detail since SHGame.u Tab_OptionsVideo.InitComponent at 0x619CA–0x61A03 assigns btnApplyVideoChanges the same OptionsVideo_L as Resolution in the right column.

`make test`, `make test-layout`, `make test-close` and `make test-scale` passed. The standalone Wine scale harness intercepts its own D3D9 import and simulates both menu owners, verifies labels, combo list priority, click cycling and INI writes and reloads. With one white source pixel on black, the first output channel read 255 at x1, 195 at x1.25, 143 at x1.5, 100 at x1.75 and 64 at x2. The test also switched to a 64×64 target, reset to 427×240 and 1920×1080 and checked the 3840×2160 scene and device release.

Pending in-game verification with d3d8to9 includes both menu layouts with Apply Changes visible, extended gameplay, movies, alt-tab and resolution changes. Check for `Render scale: Direct3D 9 device active` and the selected source and output dimensions in the ASI log.

## Earlier releases

### 2.6.2 Window close

The English Faugus log before deployment showed 2.6.1. The latest game.log included appRequestExit(0) and a completed shutdown. The reported hang was not reproduced in that log. Niri binds Mod+Q to close-window.

Zword identified WinDrv.dll (SHA-256 `adc511b1ad39fbe94054be7b5f5f0838a3caf81f157c4a5b1b53bde5c7039cd3`) WWindowsViewportWindow vtable at 0x1111F6B8. Slot 7 (`40111011`) points to 0x11101140 (`e90b210000`), then 0x11103250 (`8b493c e9cfdeffff`) forwards to the viewport handler via 0x11101127 (`e934750000`). At 0x111086FA (`83f814`) and 0x1110870C (`83f90e 0f87ad1d0000`) WM_CLOSE falls outside the low message jump table. game.exe imports Core.dll appRequestExit at IAT RVA 0x5EB70.

After the six existing checks, modules() requires the exported WinDrv vtable slot to match its WndProc export before replacement. src/close.hpp consumes WM_CLOSE, SC_CLOSE and Alt+F4 once, calls appRequestExit(0) and allows five seconds before ending this process. The fallback needs delivery of a close message to the viewport and cannot rescue an already frozen message pump. In-game Quit has no new deadline.

On 25 December 2026, an isolated English game copy ran fullscreen at 1280×800 on Wine 11.23 with d3d8to9, Xwayland Satellite and nested Niri under headless gamescope. The test sent synthetic Alt+F4 to the outer display and tracked the actual `game.exe` PID by working directory. Times include key synthesis and 100 ms polling.

| Version and action | Result |
| --- | --- |
| 2.6.1 Alt+F4 at save selection | PID 19396 remained alive after 12.3 seconds. The menu was still visible 18 seconds after input. |
| 2.6.1 Niri `close-window` via IPC | The same process exited in 1.33 seconds. The log recorded viewport closure and `appRequestExit(0)`. |
| 2.6.2 Alt+F4 on four launches | All four processes exited normally in about 1.31 seconds, including PID 21339 at the matching save-selection screen. None needed the timeout. |

The old version ignored Alt+F4 but still responded to the next close request. This test did not establish a shutdown deadlock or reproduce a Mod+Q failure. The [test report](close-test.md) lists the local logs in `build/close-test/`. Compare `oldalt.png`, `oldmod.png` and `matchedalt.png` in `screenshots/close-test/`. Logs and screenshots stay outside the release archives.

`make test`, `make test-layout` and `make test-close` passed. The standalone Wine harness verified ERROR_TIMEOUT on a simulated stall. Remaining checks include physical Mod+Q in Faugus, the Niri close action on 2.6.2, both shortcuts during gameplay and intro playback, and native Windows.

## Historical handoff (superseded by Current status)

Work from the loose source files in `/mnt/sata-hdd1/ext4/Projects/ChatGPT/Shrek 2`. Both ZIPs are generated outputs. The English Faugus launcher path `/home/reient/Games/Faugus/Library/Shrek 2/System` resolves to `/mnt/sata-hdd1/ext4/.games/Faugus/Library/Shrek 2/System`. Use the [current status](#current-status) for deployment details and the [remaining checks](#remaining-checks) for follow-up work. Earlier release sections describe the builds tested at that time.

### Reproducing the Render Scale checks

1. Use a disposable English game copy, isolated Wine prefix and copied test save. Use the 32-bit d3d8to9 wrapper, `WINEDLLOVERRIDES="winmm,d3d8=n,b"` and 1920×1080 output. Record the newest ASI launch block separately from earlier runs.
2. Open **Options → Video → Advanced → Render Scale**. Compare the list with Resolution. Expect eight centered rows, a dark panel, an inset animated selection and a draggable scrollbar. The popup opens above the field only when it would exceed the available space below.
3. Select x2. Confirm `RenderScale=200` in the ASI INI and `3840x2160 -> 1920x1080` in the log. Load a save and reopen the same page from pause. Compare with the local main and pause captures listed above.
4. Drag to x4 and dismiss with Escape or a click outside. Browsing must leave x2 active. A second Escape should return to Video. Relaunch to check persistence. A native Resolution or Object Detail list should take priority over the added controls.
5. For a separate high-scale check, select x4 on hardware with sufficient memory. Expect a 7680×4320 scene, a 3840×2160 intermediate surface and 1920×1080 output. Capture gameplay, check input and watch for repeated allocations or fallback. Restore the original scale after testing.

### Where to look when something breaks

| Symptom or change | Relevant code and constraints |
| --- | --- |
| Missing fixes or unsupported build | Start at `InitializeASI` in `src/plugin.cpp`. Compare the six original file hashes there. Check the newest launch block in the append-only ASI log. Engine, D3D, GUI and the first intercepted package read log separately. A version header alone confirms only entry into the plugin. |
| Missing or outdated Render Scale control | Check the newest ASI version header and installed path. Restart after replacing the ASI. See `Choice`, `drawAdvanced`, `drawSliderCaption` and `hudInput` in `src/plugin.cpp` and the frame hooks in `src/hooks.S`. |
| Needs d3d8to9 or fallback to x1 | Check wrapper loading and the Direct3D 9 device log line. Inspect `hookScale` and `src/scale.hpp`. A failed allocation or reduction logs a fallback and saves 100. Invalid INI values load as x1. |
| Resolution list, Back or Escape | `src/menu.hpp` builds the private SHGame.u image. `src/plugin.cpp` handles file reads, DLL load timing, slider input and the Direct3D mode clamp. Keep the device capability checks. |
| Camera, cursor or misaligned controls | `src/hooks.S`, `src/bars.inc` and the Engine and GUI hook registrations in `src/plugin.cpp`. Keep physical screen coordinates separate from logical book coordinates. |
| Artwork reaches the edge but hover or clicks stop early | Check both popup markers in `src/menu.hpp`, the shared `src/poster.h` value, GUI button bounds and signed mouse X. The engine's nine-slice border adjustment alone cannot change input. |
| Wrong side background | In `backdrop` in `src/plugin.cpp`, preserve full-width pause wood (`Interior_1`). Only the Drive Thru gets two extra translucent side draws. The potion selector already supplies its own shade. |
| Console clipped | Check both bottom tiles in `backdrop` and the prompt-specific `printText` hook. A full-width black strip can still hide a short text clip rectangle. |
| HUD pieces move separately | `src/hud.hpp` classifies material names and tracks adjacent counter digits. `backdrop` applies the actual shift. GUI hooks in `src/plugin.cpp` and `src/hooks.S` handle the Video option. Keep boss matching ahead of the right-side X filter. |
| Movie stretched or cropped | `src/movie.hpp` scales pixels. `src/plugin.cpp` and `src/hooks.S` connect the Bink copy to the locked D3D surface. Verify pitch and actual surface size before changing the scale. |

At **1920×1080** the logical book is 1440 pixels wide, starting at physical x=240. Physical x=0 and 1919 map to logical x=−240 and 1679. The tagged poster button therefore starts at −240 with width 1920. Screen Edges shifts left HUD tiles by −240 and right tiles by +240 without resizing them. Centered skips only the HUD shift. The book, full-width overlays and console retain their own rules in either setting. On odd widths use integer division for the left inset and account for the remainder on the right.

The HUD setting is read on startup. Only a case-insensitive match for `Centered` selects the original layout. A missing or unrecognized value selects Screen Edges. If a click works until relaunch, check for `Unable to save HUD position` in the ASI log and write access to System. Borderless dimensions live in the ASI INI. Check the generated User.ini for the applied key bindings.

### Binary analysis conventions

Use the verified original files when checking a hook. Prefer IDA Pro and REA. Use zword as a fallback. IDA Pro headless analysis worked for GUI.dll during 2.9.1 development. REA evidence IDs below are distinct from the SHA-256 values used for compatibility.

The DLL patch sites in `src/plugin.cpp` are RVAs added to the loaded module base. For static analysis the preferred bases are `0x10300000` for Engine.dll and `0x10000000` for GUI.dll. Follow export jump thunks to the implementation. The SHGame.u marker positions are byte offsets in the package. The community fix's file offset below belongs to a different patching method.

## Background

The [PCGamingWiki article](https://www.pcgamingwiki.com/wiki/Shrek_2:_The_Game#Widescreen_resolution) describes the vertical cropping and stretched UI. The supplied [community fix](https://community.pcgamingwiki.com/files/file/2782-shrek-2-widescreen-fix/) changes a perspective multiplier at Engine.dll offset 0x197F84 for 16:9. [SagaTweaks](https://github.com/rootBrz/SagaTweaks) provided the ASI deployment reference. This game imports winmm through Core early in startup.

## Design

The official x86 Ultimate ASI Loader calls InitializeASI. The plugin checks game.exe, Core.dll, Engine.dll, GUI.dll, D3DDrv.dll and SHGame.u against the original build hashes in src/plugin.cpp. The game executable REA identity is ev_4ac341eb977e52ee8eccab522b186357c54b0dd4a1dd1a3a319a8252a6c156a3. The engine identity is ev_e8dbe30055d219c8e801ae4cb4e790d58c49820f061e88605c75f50a5ce9a888.

- src/plugin.cpp redirects synchronous file reads in game.exe for the verified package identity. The real handle provides the seek position. src/menu.hpp builds the private package image once, preserving other serialized object positions. The two poster tags changed the generated bytes in 2.2 and 2.3. See the Makefile for the expected digest of the current private image. No modified game file is written to disk.
- Engine.dll uses a horizontal multiplier of (4/3)/(width/height) and vertical multiplier 4/3. The book uses a centered canvas of width min(width, floor(4 × height / 3)). src/hooks.S and src/bars.inc implement the perspective, canvas, pointer and overlay adjustments.
- Core loads GUI and D3D dynamically. The plugin handles these modules when present at startup and when Core loads them later. D3D still validates the available display modes.
- Earlier input tracing at 1920×1080 showed Back receiving the press at canvas (192,800) while the focused brightness slider consumed the release outside its rectangle. GUI.dll at 0x22B8D now routes unpressed controls through the bounds check. NativePostRender keeps signed X beyond the book edges. The front-end handler already played sfxClick, so it now returns true directly without replaying the parent sound.

## 2.6.1 Boss and timer verification

In 2.6, the guard for right-side HUD tiles skipped the boss frame and fill. A diagnostic trace on the 1440×1080 canvas recorded boss_transbar and bosshealth_FGM at (144,108) and bosshealth at (252,113.4). Version 2.6.1 moves all three left with the player health bar. The timer code is unchanged.

Tested the release ASI in an isolated Wine prefix with built-in D3D8, fullscreen 1920×1080 and no sound. Used the console to grant potions, activated the ninth potion through Space and triggered ShrekBossEncounterTrigger in 11_FGM_Battle. Opened Beanstalk_bonus directly for its countdown. The test covered HUD rendering, not progression through the fights. In the screenshots, the pink fill at y=129 shifted from x=513–982 to 273–742. At y=67 the blue timer shifted from x=1004 to 1244 and the red countdown from 1005 to 1245. The clock and potion icon stayed with their bars.

## 2.6 HUD position

Screen Edges is the default. The private HUD setting lives in `System/Shrek2Widescreen.ini`, section HUD, key Position. Screen Edges shifts the health assembly left and the potion and coin counters right by the canvas margins. Centered bypasses the shift. The renderer keeps sizes unchanged. A 1920×1080 tile trace showed coinbag and Potion1_Hud followed by separate font tiles for digits and shadows. `src/hud.hpp` tracks these within the preceding counter rectangle. The inventory, subtitles and menu layouts retain their own coordinates.

Zword disassembly of GUI.dll identified the slider caption call at RVA 0x24A00 (`e8c0d3fdff`). The hook draws a toggle with the current game style only for Tab_OptionsVideo and Tab_InGameOptionsVideo. NativePostRender at 0x21ACD (`895e48 c6465401`) resets the hit region each frame. A visible GUIVertList at 0x1D9A4 (`8b86a4000000`) takes priority. NativeKeyEvent at 0x18A80 (`6aff 64a100000000`) handles left-button press and release for the toggle. Writes happen on a completed click.

## 2.5 Console

Engine.u export 5427 (Console.Typing.PostRender) draws ConsoleBK, ConsoleBdr and a ConsoleFont line beginning with `(>`. The bottom tiles can already have physical width despite starting at the centered canvas origin. Place both edges at the physical bounds. Zword shows the WrappedPrint call in Engine.dll at RVA 0xFB510 (`e8 e4 6b f0 ff`). For the prompt only, shift OrgX by the mouse inset and set ClipX to viewport width during that call. Restore both fields before returning. The release leaves ConsoleKey unchanged.

## 2.4 FGM Drive Thru shading

For the full-canvas FGM_Drvthru_Main3 tile, draw the potion selector’s 64×64 `FGM_Potion_Menu.potion_menu.black_screen` texture over each exposed side margin. Keep the original shop tile and controls intact. The pause book still uses Interior_1. At 4:3 the canvas fills the display and the hook skips both extra draws.

The shop and selector share a package, but a fresh shop visit can find the shade unloaded. In a Wine diagnostic run, StaticFindObject returned null for the shade while the shop texture was resident. StaticLoadObject resolved the shade. The hook looks it up again each frame to avoid holding an Unreal object past garbage collection.

## 2.3 Pause book and Wanted gallery

The gallery opens SHInGameMenuPosterPopUp, which has its own PosterBtn. Its InitComponent assigns WinLeft at 0x931B3. Mark this float in the private image just like the gameplay poster. The gallery thumbnails and Back control keep their original positions. The package test checks both WinLeft property references and marker values.

A diagnostic tile trace during pause and in the gallery showed Interior_1 filling the logical canvas with UVs (0,0) to (256,256). The engine hook expands this full-canvas wood layer to the physical edges before the game draws the book. The artwork, black bars and input use their existing paths.

## 2.2 Wanted poster selection

In the verified SHGame.u, ShrekController.LoadInGameWantedMenu opens SHInGameWantedPoster. Its InitComponent assigns PosterBtn a normalized rectangle (0,0,1,1). The private image tags only its WinLeft float at 0x94112 with POSTER_LEFT_BITS. Version 2.2 missed the separate popup used by the gallery.

Zword disassembly of GUI.dll (SHA-256 `8a964d576f315ddc6a3bbcf4b86d44c36a7d86ae70a350f7bf78a75f38fe7e08`, image base 0x10000000) shows these RVAs and original bytes.

- GUIButton.Draw calls ActualWidth at 0x2364C (`ff527c`) and ActualLeft at 0x23663 (`ff9284000000`). UpdateBounds caches left at 0x16FCA (`898ea8000000`) and right at 0x17002 (`d99eb0000000`). PerformHitTest compares X with those fields at 0x1A644 (`d896a8000000`) and 0x1A651 (`d89eb0000000`).
- At 0x1A7FC (`db828c000000 d84e78`) and 0x1AABE (`db828c000000 d84e74`), replace the viewport load and multiply together. The tagged button gets physical width and the negative integer mouse inset. Other components still multiply the logical canvas width by their own normalized width or left. This keeps both frame states and hit testing on the same coordinates.

## 2.1 rendering changes

At Engine.dll RVA 0x1B67D1, the canvas transform gives both physical and logical bounds. The Wanted page uses nine BorderBoxD tiles with 32-pixel margins. Move outer columns and widen the middle column. The potion selector uses a single black_screen material. Versions 2.1–2.3 sampled blank wood from FGM_Drvthru_Main3 to cover the side margins. Version 2.4 replaces those panels with translucent shading.

D3DDrv.dll RVA 0x244A8 follows the render surface clear. The ASI calls the existing Bink copy routine with a 32-bit scratch buffer and bilinearly scales into the locked target, respecting pitch and the actual surface dimensions. Control returns at 0x244E7 for UnlockRect. This leaves playback timing and audio under game control. The host tests exercise scaling, padding, RGB565 conversion and pillarboxing.

## Verification record

| Scope | Environment | Observed result |
| --- | --- | --- |
| 2.9.1 live activation | English Faugus, d3d8to9 | Two launch blocks reported x2 at 1920×1080. The installed ASI matches the packaged build. |
| 2.9.1 menu | Isolated Wine, d3d8to9, 1920×1080 | Both Video menus showed x2. Dragging reached x4 without committing it. |
| 2.9.1 scale harness | Wine, standalone Direct3D 9 | Simulated both menu owners, exercised all 13 scales and checked output pixels, reset and device release. |
| 2.6.2 window close | Wine 11.23, nested Niri, d3d8to9 | Reproduced ignored Alt+F4 on 2.6.1. All four 2.6.2 attempts exited normally. See [Window close](#262-window-close). |
| 2.6.1 boss and timers | Wine/Xvfb 1920×1080 | Compared Centered and Screen Edges with the Fairy Godmother bar, active potion and Beanstalk countdown. The pause-menu toggle worked during the countdown. |
| 2.6 HUD | Wine/Xvfb 1920×1080, built-in D3D8 | Verified edge and centered layouts with health, coin and potion counters, saved Centered across relaunch, switched to Screen Edges from the main menu and back to Centered from pause. An open resolution list and the Sound tab prevented activation. |
| 2.5 console | Release ASI, Wine/Xvfb 1920×1080, built-in D3D8 | Tab opened the console in the isolated save. At both x=0 and x=1919 the rule was green at y=1054 and the background black at y=1079. A 160-character test line passed the old 1440-pixel boundary. Escape and Tab restored an empty prompt. |
| 2.4 Drive Thru | Wine, Xvfb, 1920×1080, diagnostic shortcut | Opened the shop before the potion selector. Side samples at (145,420) and (1790,800) changed from RGB (87,35,17) and (144,77,46) to (18,7,3) and (29,16,9). Inventory stayed aligned and Cancel returned to gameplay. |
| 2.3 pause gallery | Wine, Xvfb, 1920×1080 fullscreen, built-in D3D8 | Loaded the test save, paused, selected Wanted Posters and opened Pied Piper. The frame reached both edges and the wood covered the scene. Clicks at (1780,657) and (94,540) each dismissed the poster to the gallery, reopening between checks. |
| 2.2 layout | Wine, standalone Win32 harness | Checked every horizontal pixel against the poster bounds and a normal centered control at 1024×768, 1365×768, 1366×768, 1920×1080, 2560×1080, 3840×2160 and 5120×1080. |
| 2.1 movie playback | Wine, 1920×1080 and 2560×1080 | The 800×600 intro occupied a centered 1440×1080 rectangle. The side margins were 240 and 560 pixels respectively. Letterboxing encoded in the movie stayed visible. |
| 2.1 Wanted | Diagnostic build, 1920×1080 | Opened the page directly without a poster actor. The tint reached both edges and the corners stayed intact. |
| 2.1 FGM Drive Thru | Diagnostic build, 1920×1080 | Opened the shop directly. Side panels covered the exposed scene, inventory aligned with the shelves and Cancel returned to gameplay. |
| 2.1 Space menu | Release build, 2560×1080 | Shading covered the display. The potion row stayed centered and Cancel returned to gameplay. |
| Earlier ASI baseline | Wine, 1920×1080 → 2560×1080 | Resolution selection, confirmation and persistence across relaunch passed. Also checked both cursor margins, Back, Escape, pause options, HUD, level loading and Quit. |
| Earlier file patch | Wine, 1024×768 and 2560×1440 | Legacy coverage only. Full gameplay at these modes remains unverified on the current ASI. |

The diagnostic shortcuts were confined to the test copy. The release uses the game's normal menu entry points.

### Reproducing the boss and timer checks

1. Use a disposable copy of the supported game, a separate Wine prefix and copied test saves. Direct map loads can autosave. The previous temporary paths were `/tmp/s2test/System` and `/tmp/s2wine`. They may have expired. Keep the test configuration and any diagnostic ASI out of the live installation.
2. For the original baseline use the release ASI and Win32 loader, Wine's built-in D3D8, `WINEDLLOVERRIDES="winmm=n,b"` and fullscreen 1920×1080. For a wrapper comparison use the separate 32-bit d3d8to9 DLL and the override in README. Record which renderer was actually used.
3. In the test prefix's `Documents/Shrek 2/game.ini`, set `ConsoleKey=9` under `[Engine.Console]` to use Tab. Launch `wine game.exe 11_FGM_Battle.unr -nosound` from the copied System directory. Skip the intro with Space. Check the ASI log and the game's `Documents/Shrek 2/game.log`. Xvfb previously fell back to 1280×1024 despite a 1920×1080 request. Confirm both `Enter SetRes` and `Best-match display mode: 1920x1080x32@60` for the recorded setup.
4. Open the console with Tab, enter `addpotions 5` and press Enter. Open the Space selector, choose potion 9 and use it **before** starting the boss encounter. Potion use can be unavailable once the fight starts. Run `causeevent ShrekBossEncounterTrigger` from the console.
5. Capture both settings via **Pause → Options → Video → HUD Position**, returning to gameplay each time. Compare the boss frame, fill, player health, potion icon and blue timer against the measurements in the 2.6.1 section. The remaining fill can change between captures.
6. Run `open Beanstalk_bonus` in the console. Repeat the toggle with the red countdown visible. Verify the clock and bar move together. These shortcuts demonstrate rendering and potion activation. They bypass normal progression and shop checkout.

Screenshots live in `docs/screenshots/` in the repository. Compare `boss-potion-edges.png` with `boss-potion-centered.png` and `bonus-timer-edges.png` with `bonus-timer-centered.png`. Earlier captures include `hud-option-1920x1080.png`, `hud-edges-1920x1080.png`, `hud-centered-1920x1080.png`, `console-1920x1080.png`, `drive-thru-1920x1080.png` and `wanted-pause-1920x1080.png`. The version table above gives the scope of each run.

### Automated checks and packaging

From the project root on Linux, use the toolchain listed in README. Adjust the System path on other machines.

```sh
SYSTEM="/mnt/sata-hdd1/ext4/.games/Faugus/Library/Shrek 2/System"
make test SYSTEM="$SYSTEM"
make test-layout
make test-close
make test-scale
make release
sha256sum build/Shrek2Widescreen.asi "$SYSTEM/Shrek2Widescreen.asi"
unzip -p Shrek2-Widescreen.zip Shrek2Widescreen.asi | sha256sum
```

- `make test` runs `src/check.cpp` against stock SHGame.u, checks both poster property references and tags, exercises HUD classification and movie pixel conversion, compares the generated image to SHA-256 `40780f7dbd6010aac50e324ba0ef2fbaaa770855630eabd2ea8915d3a7a26d33` and checks the ASI export. Review package changes before updating that digest. The six-file compatibility check runs at game startup.
- `make test-layout` separately runs `src/check_layout.cpp` in Wine. It exercises the real x86 button and mouse hooks with synthetic objects. The seven resolutions in the table cover poster bounds and horizontal input only.
- `make test-close` runs the Wine viewport message and five-second timeout checks. The simulated stall returns the low byte of ERROR_TIMEOUT.
- `make test-scale` uses simulated GUI objects and a real Direct3D 9 device under Wine. It covers selection, scroll limits, dragging, paging, dismissal, INI persistence, offscreen targets, pixel readback, reset and release. In-game screenshots are a separate check on fonts, artwork and draw order.
- `make release` checks the cached `build/winmm.dll` or extracts it from the official Win32 loader ZIP supplied with `LOADER_ZIP`. A clean source extraction needs that external loader for packaging. Both ZIPs include install.sh. The runtime ZIP contains the ASI, loader, license and README. The source ZIP contains the Makefile, the Markdown files in docs, src and third_party. Neither includes d3d8to9, saves, screenshots or game assets. Packaging leaves the installation untouched.
- For a future deployment, close the game, preserve the previous ASI outside System and compare the built, archived and installed hashes after copying. Record the newest log block separately from the file comparison. Keep the existing loader, wrapper and user INI when updating only the ASI.

### Remaining checks

1. Check 3.2 at 4:3, ultrawide and 4K output. Verify the list with Apply Changes visible, then test resolution changes, Alt+Tab, movies and extended gameplay above x2. Record actual output separately from internal render size.
2. Repeat the HUD toggle and both timed displays. Check other boss variants, low-health effects and the Video control at additional aspect ratios. Only Fairy Godmother has gameplay evidence for the boss bar.
3. Open a Wanted poster from a real gameplay interaction. Check the centered artwork and yellow outline at both edges. Dismiss from the left margin, reopen and dismiss from the right. Repeat separately from the pause gallery and check that wood hides the scene.
4. Enter the Drive Thru normally before opening the potion selector, buy a potion and use that purchase. Check side shading, button alignment, inventory count and return to gameplay. The diagnostic shop visit covered Cancel and the boss test used granted inventory.
5. Measure movie FPS at 8K with and without the GPU path. With sound enabled, check EAX, the FGM commercial, movie audio synchronization and one audible click per Escape press.
6. Repeat menu, HUD and movie checks on native Windows and in-game 4K. Other game builds remain outside the verified hash list.

### Save-menu corrections (2026-12-31)

See [SAVE-MENU-FIXES-2026-12-31.md](SAVE-MENU-FIXES-2026-12-31.md) for the numbered Russian delete prompt and slot-six native hover/pressed material restoration, with isolated menu and full native regression evidence.

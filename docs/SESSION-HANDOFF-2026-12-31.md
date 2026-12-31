# Shrek 2 — verified development checkpoint, 31 December 2026

**Current baseline:** 4.0 development revision, normal-game and project ASI SHA-256 `77ab292877a2bfcec95a5619612e8e8a6a10c4951634988e3c1ec3462c5f45c9`. Installed 19:11 MSK after game closure, prior installed hash `0c4cca43…` backed up. No changes to saves, original packages, or alternate installations. This supersedes the December 30 handoff and earlier audit deployment snapshots. Runtime and source archives are rebuilt from this source.

## Validated fixes and coverage

- Native variable-timestep world, camera, animation and input; no artificial 60 Hz simulation or frame duplication. Preserve the baseline 60 FPS behavior where a narrowly scoped high-rate correction is required.
- Barrel sticking: owner confirmed the actual bug fixed. Engine floor sweep 0x10486E37; same-base platform_water_sm, 0.495 bevel normal in actual KWMover0 contact trace, narrowly accept 0.49 above 65 FPS. 720 Hz first movement pulse 6.55 → 68.87 units; stock 60 identical. Other meshes are not blanket-patched. [Investigation](RAFT-INVESTIGATION-2026-12-31.md).
- Continuous spin: fractional native rotator carry restores 15000 units/s collectible spin. [Audit](FPS-AUDIT-2026-12-31.md).
- Mongo crumb probability follows elapsed time, preserving native RNG at 60 FPS; moving metal platform/elevator carry verified. [Audit](FPS-AUDIT-2026-12-31-1704.md).
- Geyser damage eligibility grace restored to 100ms at high FPS; actual prison/factory native tests. [Audit](FPS-AUDIT-2026-12-31-1729.md).
- Camera small mouse/stick yaw and pitch: native fractional carry on exact BaseCam cast sites, preserving stock 60 and sparse input. [Audit](FPS-AUDIT-2026-12-31-1823-camera.md).
- Thrown potion rotation: exact native stock controller sites, separate per-actor/axis fractions; tested 60–4000 FPS. [Audit](FPS-AUDIT-2026-12-31-1827-bottle.md).
- Original save menu: Russian dynamically numbered delete label localized, sixth slot hover/pressed materials corrected in both stock script paths. Actual native GUIStyles tested all six with empty and occupied slot six. [Audit](SAVE-MENU-FIXES-2026-12-31.md).
- Console remapping, visibility margin, broad factory alarm lighting radius, native cutscene recovery, and prior UI/depth/render corrections retained.

## Verification and limits

Full native suite (menu package/HUD/movie, layout, scaling, close timing, and native Engine regression) passed. All practical 20 campaign/bonus map startup paths covered (not a full playthrough). Controlled jump and attack timing/first damage latch, projectile partial impacts, native Karma solver phase duration and Chain motion checked. Camera shake, sliding location history and certain particle candidates did not justify changes. See [static scan](FPS-AUDIT-2026-12-31-1812-remaining.md), [camera/sliding](FPS-AUDIT-2026-12-31-1738.md), [gameplay](FPS-AUDIT-2026-12-31-1840-gameplay.md), and [Karma/remaining](FPS-AUDIT-2026-12-31-1841-karma.md). A native HeadLookManager integer cap candidate remains unproven at 60/1000 FPS; retry the existing isolated diagnostic with the initial rotation set before entering the state. Full campaign, physical controller validation, native Windows, audio playback timing and exact enemy AI/contact parity remain open. No speculative patches for these.

## Continuation method

Use actual native Engine/KWGame/SHGame/Core code paths, same initial state and elapsed time, compare 60/high/mixed FPS, inspect first divergent branch and timing semantics. Keep user game and saves separate from scratch diagnostics. Do not copy MTX offsets/patches; only adopt its methodology. Document exact addresses, tests, results and unresolved behavior in findings and local IDBs. Build fresh from committed source; verify artifact hash and regression suite. No original retail asset, IDB, scratch recording, personal saves or diagnostic binary should be committed. See [FINDINGS](FINDINGS.md) for historical details, [README](README.md) for build/install instructions.


## Chained attacks: all playable heroes

Extended rootBrz's native BaseChange rewrite (6e5ed07) from PIB-only to the currently possessed ShHeroPawn; preserve enemy and boss exclusions, native first-contact damage, and normal bounce and LandAnims cleanup. A chain cannot transfer through possession or level changes. See [air attack](air-attack.md) for controlled tests. Actual Donkey and PIB chain entry verified; human Shrek native contacts and ogre Shrek eligibility/attack-state entry confirmed, with full ogre contact/ordinary gameplay still pending.

## 23:33 MSK visual-preserving chained-attack correction

Supersedes the earlier forced-state chain implementation. User supplied stock ogre Shrek video showing original arms-out impacts and repeated blue rings circa 4.2–9.5 s. Preserve the actual hero state, native JumpOffPawn, LandAnims during the airborne bounce and native Body_Slam effect. Override only victim DamageEnemy IsInState decisions (Core GNatives[0x119], 1162-byte node +828/+848 on matching hero/victim controller), creature real TakeDamage first operand via existing VM call/cast. Restore class-default LandAnims after actual grounded tick. Shrek 60/720 physical input fixture confirmed three native stock Body_Slam spawns and three real enemies removed; matched 60 off retained the second/third enemies with identical first three animation names/rates/tween and bounce speed. Three actual native screenshots show blue rings on first/second/third impacts. Puss 60/720 real rat collisions and ordinary subsequent jump also passed; Donkey direct contacts passed. Detailed [air-attack.md](air-attack.md). Both IDBs annotated and saved. User gameplay manual validation and native Windows remain open. Never commit test screenshots, proprietary assets, saved game files, IDBs or diagnostic builds.

### Final ground landing correction

See [air-attack.md](air-attack.md). Original stock attack path emitted an extra Body_Slam on ground after the chain. Guarded APawn::processLanded (0x10487FD0) now restores default LandAnims before an actual post-rebound non-enemy landing callback. Enemy impacts and explicit ground attacks remain unchanged. Actual ogre Shrek 60/720 FPS, one-hit and three-hit tests passed; the Engine IDB is annotated and saved.

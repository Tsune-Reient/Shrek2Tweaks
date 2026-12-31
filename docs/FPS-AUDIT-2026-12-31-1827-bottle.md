# Shrek 2 FPS audit pass 5 — potion spin, 2026-12-31 18:27 MSK

Current production and regular game ASI `0c4cca433dd5648a4e7162312e609428210b8802593f21b93bca18760c798caf` identical to independently tested candidate. Previous camera-only build `3d21438b1c1633648eb0d66c1477980e79f2541225af645fdf4c9fd7fc511313` backed up at System/Shrek2Widescreen.asi.bak.rkXWatq5. Only plugin.cpp/check_scale.cpp changed; all previous fixes retained. No release archives, Git push/commit or normal asset edits.

## Actual confirmed native script

Actual Swamp PotionBottleSix0, PotionBottleController0, native RotSpeed65535 at offset4532. Direct inactive state Tick did not execute due state probe-mask gate in Core ProcessEvent (0x101406D0); corrected diagnostic first entered actual stateBeingThrown through stock GotoState(0x1013C730) using real UState FName, then called native Tick with matched dt. No forced speed or angle delta; real SetRotation output recorded. Disk SHGame.u 0xB6F19/33/4D, expanded length170, cast operand43/83/123. FloatToInt of RotSpeed*dt truncates each of three axes independently. First standalone native Core test and actual game results agree.

| Simulated FPS | Stock angular units per axis / second | Corrected |
|---:|---:|---:|
|60|65520|65520|
|144|65520|65534|
|240|65520|65535|
|720|65520|65536|
|960|65280|65535|
|1000|65000|65535|
|4000|64000|65535|

Corrected within one unit of nominal65535; sequential direct test changes rate and artificially restores rotation between cases, retains fractional remainder across high-rate cases. Fresh-state unit test verifies within one unit too. Cosmetic spin correction, not a change to throw trajectory, impact, damage or actual measured display FPS. Native controller state activated in controlled isolated game; ordinary thrown-potion gameplay untested.

Scoped native cast handler extended only to exact function/state/class, code length, 3 positions, opcode, dynamic cast/instance property references and local DeltaTime property. Original native multiplication handles the expression, same integer result semantics except accumulated fast-frame fractional part. Separate map keyed controller with per-pawn identity and independent three axis carries, stale/inactive/mode resets, <=65 stock untouched. No global numeric approximation or altered normal rotation. The existing camera hook stays separate in state and behavior. Warning-only pointer arithmetic fix rebuilt byte-identical to candidate.

Full make test test-layout test-scale test-close explicitly reached NATIVE_SUITE_OK final, including 6 high-rate bottle cases and previous signed/sparse camera, 4000Hz geyser and existing layout/graphics tests. Ordinary uninstrumented Swamp smoke booted and reported camera correction active; no bottle activation expected during intro. Timed wrapper stop at18s. Build and regular ASI exact matched, game closed before swap. User's other game remained running; guarded low-resolution tests never exceeded resource threshold.

Evidence ~/.cache/shrek-full-fps-audit.CkxIGaxL: bottle-state.txt, bottle-candidate.txt, bottle-native-final.log, bottle-production-smoke-asi.log, bottle-production-build.log, bottle-installed-backup.txt. Core IDB comments saved at execFloatToInt and ProcessEvent, final lease closed; SHA 1d8dd45266c647481e96694a977e82e32834e95b8e10f84cd76f87868aa32a4f.

Remaining tests: actual controlled combat, jumps and scripted interaction, followed by other actionable candidates in FPS-AUDIT-2026-12-31-1812-remaining.md. Previous FPS-AUDIT-2026-12-31-1823-camera.md documents camera results and still-unverified synced target/boss gameplay.

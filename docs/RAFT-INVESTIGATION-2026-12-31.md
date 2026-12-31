# Barrel raft independent investigation — 2026-12-31

**Deployment supersession (afternoon 31 December):** owner-confirmed barrel correction installed in normal game at 16:29. Latest installed build `bc769228…` also includes the tested continuous spin fix; see [FPS-AUDIT-2026-12-31.md](FPS-AUDIT-2026-12-31.md). Earlier text about old installation is historical.

## Owner retest — 31 December, 16:26 MSK (supersedes pending retest below)

Maksim confirmed the sticking is fixed. The fresh passive recording (15:34 MSK, corrected recorder ASI `0ddc31d2…`) independently supports the narrow correction: 228,957 rows, 16,500 distinct frames, median 657.4 FPS. 14,582 KWMover0-based frames (14,436 above 120 FPS), median 656.2 FPS. All 22 high-rate same-actor floor hits in the former missed `[0.49,0.5)` band were corrected to normal.z=1; 613 same-actor high-rate floor hits total corrected from z<0.7. Four high-rate native steep events on KWMover0 remained, all genuine steeper contacts (z=0.460693 three times and 0.427059 once), intentionally not flattened; eight slow-rate KWMover0 steep events and one high-rate StaticMeshActor339 steep event also remained. Not a claim of all collision parity. Retest recording preserved as `user-raft-retest-20261231-1534.txt`, SHA256 `ae91e95960d272e71f26ecf1c54057c918200125d35424d5a8a7bfdb872ccc47`. Original baseline preserved separately.

**Scope:** the walking-floor hook is global in engine code but the correction is not universal: it applies to any actor whose mesh name is exactly `platform_water_sm`, independent of actor/level name, only when already based on that actor and the same floor hit passes the angle/distance/dt guards. Other platform meshes may have analogous high-FPS collision issues. Do not remove the mesh/base/geometry guards or globally flatten steep normals; audit shared displacement/dt velocity reconstruction and legitimate slopes/steps separately, with actual 60/high/mixed FPS native tests. Production candidate `735c365e…` remains built; confirmed installed ASI `daff3eea…` and original release packages still old. User feedback validates the isolated candidate, not deployment.

**Status: OPEN.** No production code, live map, live save or ASI was changed. The 60/240 Hz controlled route demonstrates a trigger activation difference, not yet the user-reported walking lag.

## Reproduction and evidence

- Reused Astra’s `build/audit.IN4oVA` isolated diagnostic, copied to `~/.cache/shrek-raft-review.9GNncaZA` (local only). The original copied map differs from the live map by 40 bytes, including relocated spawn coordinates and a `Cut`→`Off` change; this is a controlled route, not ordinary uninstrumented navigation. Live map SHA starts `f681382f`; diagnostic map `f1d8789e`.
- Scratch instrumentation logs nonblocking sweep candidates at Engine VA `0x10432194`, BeginTouch at `0x103E3E10`, base, movement, native tick, floor contact and mover keyframe events. Actual game under CachyOS Proton in headless Gamescope, forced simulation steps 1/60 or 1/240, matched 12 Hz input route; not a benchmark of actual rendered FPS. All runs exited 0.
- `PIB0` cylinder radius 10, height 19. `Trigger1` position (-22.775299, -5875.651367, -720.113159), radius 60, height 60, Event `Barrel_Across`. `KWMover1` Tag `Barrel_Across`, mesh `platform_water_sm`, starts (-16,-5864,-760).
- Original route: both land on KWMover1 at simulation t=1.85s. 60 Hz hits Trigger1 at 1.833333s (native candidate time .8104 < corrected blocking time 1; BeginTouch); mover first movement 1.85s. 240 Hz never has Trigger1 as a sweep candidate or BeginTouch; closest sampled distance ~72.37 units vs combined radius 70. Both have Bump, so Bump is not sufficient. Mover never moves during the 11.33s 240 Hz route. Pawn positions differ ~2.26 units already at 1.7333s before landing and ~7.72 units at 1.8667s. This is a trajectory/contact divergence, not proof the trigger code or native brush interpolator is defective.
- Extending the same forward input by two 1/12s input intervals makes both rates activate. 60 Hz Touch 1.833333s, first movement 1.85s, KeyFrameReached 6.85s. 240 Hz Touch 1.945833s, first movement 1.95s, KeyFrameReached 6.95s. Both traverse the first interpolation segment in exactly 5s after first movement. Both remain based during the measured travel; relative displacement is steady while idle on the first straight leg (4.5–6s), and drifts on the later turning leg in both rates. Do not equate this with resolving the ordinary gameplay lag.

## Native code observations

- `ULevel::MoveActor` `0x10430EF0`: the nonblocking contact loop at `0x10432190` checks candidate hit time at `0x10432194` against corrected blocking hit time, followed by IsJoinedTo/IsBlockedBy and BeginTouch at `0x104321D3`. In the tested high-rate route the Trigger1 candidate is absent; the conditional itself is not shown defective. No global collision change or arbitrary trigger enlargement is justified.
- `AMover::physMovingBrush` `0x104D9CE0` integrates interpolation alpha at +1968 using dt * rate (+1972), handling leftover time after passing 1. Actual matching elapsed keyframe times support native interpolation correctness in this test.
- Walking `0x104864D0` invokes native calcVelocity then uses the updated velocity in integration; discrete integration differences accumulate even before the raft. Investigate actual native velocity/contact behavior only where proven. A narrow 60 Hz correction may not be transplanted blindly; preserve current native variable timestep.

## Next

Reproduce the *specific live symptom* with the original map and normal gameplay from a save/checkpoint, contrasting rider lag after successful activation versus failure to activate. Match actual FPS and input in 60/144/240/mixed runs. Inspect first diverging floor/velocity or moving-base state; do not claim a fix from a controlled modified-spawn test. Keep existing seam and unrelated fixes intact until a regression demonstrates the faulty path. Four targeted IDA annotations saved at 0x10432194, 0x104321D3, 0x104D9CE0, 0x104864D0; prior comments retained. Original IDB backup in same scratch directory.

## Logs (local only, not for redistribution)

- `trace-60.txt` SHA256 `30fbbd6ae543fdbde2cd7dd0b238da21a45a2dba9cdb5a91a63676ec3cf9a040`
- `trace-240.txt` SHA256 `cc72e076432928f26604da7048d5ce8fc0be9c8c127a34b237d07df890b36096`
- `trace-extended-60.txt` SHA256 `4522942dee55948070a22c11f6e92e7ea90d9b5f21122738509ffbf40681d334`
- `trace-extended-240.txt` SHA256 `229b7d709d52e834e68d28abb03fcf2ed572239528ea8e7999aeb01f5c677ee8`
- `trace-geometry.txt` SHA256 `3d275862cfe4513ace5fd96d7520ff9821fc177cbddd36df657efbff0e6a664a`

Scratch `game/System/geometry.txt` holds the trigger geometry. Repo and live ASI still SHA256 `daff3eeae2d8bf04f39124a2a2ed9e45f1317fa4104274059a4e0caacd9291f6`. Keep game assets and test binaries local.

## Owner clarification and stationary deck tests (06:15–06:25 MSK)

Owner clarified **Puss lags/sticks even if the raft is stationary**. Missed activation is separate; don't change trigger behavior. In controlled tests the trigger event was disabled *only in scratch memory*, with modified scratch spawn coordinates and actual native pawn input. Current production ASI and existing seam hook remained unchanged.

| Target and test | 60 Hz pulse displacement (units) | 144/240/mixed Hz |
|---|---|---|
| KWMover1 center, 6 W/S/A/D pulses (0.25 s + idle) | 68.03, 68.03, 62.11, 68.02, 68.03, 68.03 | 144: 69.77–69.86; 240: 70.22–70.39; mixed: 68.99–69.02 |
| KWMover0 (Barrel_Up), 4 pulses | 29.26, 42.39, 67.68, 68.02 | 240: 36.64, 44.35, 68.42, 78.36; loses contact after the third pulse, not a pure stick reproduction |
| KWMover3 (Barrel_Down), 4 pulses | 68.02, 68.02, 26.69, 48.56 | 240: 70.39, 70.39, 63.12, 67.12 |
| StaticMeshActor439, 4 pulses | 68.02 each | 240: 70.39 each |
| KWMover1 final saved pose (576,-6272,-760; yaw15360) | 45.26, 68.03, 38.52, 68.02 | 240: 70.38, 68.37, 70.21, 64.70; not a consistent loss of movement |

- Fine collision mesh scan (3-unit spacing, 4,224 samples; 2,293 raft hits) found 62 normals below 0.5, mostly sides. Low-normal region near x=-61..-79, y=-5849 (z normal .455) tested with S/W pulses from nearby spawn. All four rates fell off the deck; no high-rate-only sticking identified. Don't extend the normal-clamp to sides blindly.
- Center at 60 there was one steep branch/slide; 144 raw two steep normals and 240 raw four, all normalized by the existing ASI floor hook. Actual 60/144/240/mixed pulse distances support that the hook works on these selected paths. At 240 KWMover0 produced repeated shallow patches (191 of 194 raw steep normals corrected); contact loss differs between rates; treat as separate regression candidate, not resolved. Real live complaint remains **OPEN**.
- First attempt at final pose did not update BasePos/BaseRot, native actor reset to its start pose and pawn fell; discarded these two runs. Second attempt copied exact pose from Save4 without editing original save and updated scratch Location/ColLocation/Rotation/BasePos/BaseRot. Verified actual mover pose in output.
- Additional IDA note appended at `0x10486E37` (existing `[Shrek2 FPS audit]` retained). Production source, game map, original saves, normal ASI all unchanged.

### Passive diagnostic for actual user input

A separate recording ASI (`4e291e1d10a2f3d3baa7c73ab13136f9cf4b6ca3e162a97d08a6c5e7d62e8588`) in the local scratch game logs real elapsed native dt, acceleration, position, base, movement calls, raw/adjusted floor normals, steep branch and velocity reconstruction while near any `platform_water_sm` actor. It does NOT force input, frame duration, activation, geometry or base. Guarded every displaced instruction before instrumentation. Smoke test under actual ~144.15 median FPS generated 55,442 lines across 4,268 frames, then controlled timeout; no crash observed. Restored test copy of map byte-for-byte to live pristine map `f681382fee8e71f8335c1f992e6c065fb0c3d6362d0223f54d04ab485a267274`, copied current original saves matching all `.usa` hashes and settings. This uses separate prefix/owned game copy; no publicly distributed binaries.

Run `bash ~/.cache/shrek-raft-review.9GNncaZA/run-live-trace.sh`, load the relevant save or level, reproduce sticking at normal high FPS using the same controller/keyboard and route, exit. It writes `game/System/raft-live-trace.txt` under that scratch root. Compare actual culprit path against 60; only then implement a minimal verified native change. No further speculative patch was made.

- `trace-stationary-0.txt` SHA256 `5c4104d9b8f52efc1d8c45ff76ce61108ba45f6b8d264771aa6ab28733ce4365`
- `trace-stationary-144.txt` SHA256 `68a923bece090d9dd885d46c0cbb6ac11f9cd472c0aecece17c010705aed015f`
- `trace-stationary-240.txt` SHA256 `a588af5feac6f8f1caa79386943865a0e24bfed916186124f3993b162349f3b7`
- `trace-stationary-60.txt` SHA256 `82b2bcb5f008aafd50571705187162c01ac4e217c2e29944351a425af357f00b`
- `trace-KWMover0-240.txt` SHA256 `a0beb8387a1d971d71056a58530ea59f9058aa821434e98595d136332914d97c`
- `trace-KWMover0-60.txt` SHA256 `0b920a2469c99539ded22bff0551ef542bba4384765646789f83286ef9587cb9`
- `trace-KWMover3-240.txt` SHA256 `645e8a90c3e72a68e158a599e119d9d8c8daac0d3fd03b2d5e0b414c7e3b02a4`
- `trace-KWMover3-60.txt` SHA256 `c81cfea678e8746074f5a221245e8fd7ada4761b23fb9e4ee9531d168ebf38eb`
- `trace-StaticMeshActor439-240.txt` SHA256 `360478bdbb6c6921cabb46e713af9670185aaaf38b5f668545d4757c2f79940f`
- `trace-StaticMeshActor439-60.txt` SHA256 `f1aa67dacc72635a92eed6958fa4e84a38cb52fa6a2da7423a72e9d8989867a4`
- `trace-low-seam-0.txt` SHA256 `6cf876191bab68c3c8bb693fb9c775f18902bb9998cd6ba7fe96a896964eb2a9`
- `trace-low-seam-144.txt` SHA256 `5b7d151845e0c6b85d8facc756820c348344c2919b127ba99ffaaebec977caec`
- `trace-low-seam-240.txt` SHA256 `36c7736c94a0d227a93268395b9ece990fbba0d2edc8b2c4634da954017fc3cd`
- `trace-low-seam-60.txt` SHA256 `7cc53869957258d9c37cce1cd8a9931e404d21e249b81f2c96ab3b149eec8080`
- `trace-raft-final-240.txt` SHA256 `02c6c2e2cc2e4845dae7264a6ac72d326fdc43ed58a3e1d3419aed2fd812cd02`
- `trace-raft-final-60.txt` SHA256 `08096e3d8d24f3cb4c4d18f2754749f42c6edd293e22bc4ebae633f32fa469a0`
- `trace-passive-smoke.txt` SHA256 `cd71c2181f6d9e283968883958599ca545873be3b7819be076fb6c7c56c2ae4f`
- `raft-fine-grid.txt` SHA256 `04e50d092ca31367277392e4a85b7747745e63f790e0b2aacc59569b0640ebfb`

## Actual owner recording and verified narrow fix (06:32–06:43 MSK)

**Current status: the reported high-FPS sticking mechanism reproduced and fixed in controlled native regression. Production candidate built; ordinary owner retest pending.** All earlier hypotheses about `KWMover1` activation are separate. The actual live target is `KWMover0` (Barrel_Up), mesh `platform_water_sm`, at (240,-4816,-784), yaw -8192. The owner captured the bug in the unforced passive recorder. Log has 250,000 rows, 17,853 frames, median ~742 FPS with a 60 FPS comparison from about 38 to 58 seconds. No game saves/assets shared; raw recording retained locally.

### Exact native failure

- 17 steep-floor events while based on KWMover0 below 1/120s, 16 with `normal.z=0.495087` and one `0.495318`; gaps 1.306–1.960 units. Eight events reversed velocity against still-held input. Original `deckContact` accepted `normal.z>=0.5`, so these narrow bevel contacts evaded it.
- Frame 18558, t=28.63874064, dt=.00142505s: native requested horizontal delta (0.131164,-0.148393); floor normal (-0.616142,0.612583,0.495087) and gap 1.809. `APawn::physWalking` steep-floor projection at `0x10486F82` invokes MoveActor(-7.32106,+7.27877,-18.1173). The geometric correction is clipped by collision, but final displacement is divided by dt at `0x104876B7`. Forward speed projected on unchanged input flips from +138.98 to -375.71 units/s. The next frame continues moving backwards despite held input. Other events show +233.90 to -377.42 and +211.17 to -472.95. Do not globally scale the 24-unit geometry correction or impose fixed steps.
- At 60 the original stock slopes can still slow on some routes; this change keeps that behavior. In the actual 60 FPS low-normal band, dt was 16.37–16.92 ms; 32 of 60 samples were slightly short of 1/60s and would have activated a naive wider threshold. Restrict additional band to `dt < 1.f/65`, leaving the existing 0.5 rule otherwise.

### Implementation and regression

`src/world.hpp::deckContact`: minimum normal 0.49 only below 1/65s, otherwise original 0.5. Retain all other conditions: below 1/60s, same pawn base, only `platform_water_sm`, below walkability threshold, gap at most five units. Actual steep sides below .49 and distant hits unmodified, original 60 rule retained. `src/check_scale.cpp` adds ten boundary/normal/rate tests including .495087/.495318/.490544, 60/61/65/66/144/240/720/960 and .489/too-distant. No other source changes from this task.

| Fixed input from actual KWMover0 approach | Before: pulse 1/2/3/4 (units) | 0.49 candidate |
|---|---|---|
| 60 | 33.85 / 56.36 / 61.36 / 61.68 | exact same world positions in every 300 paired simulated frames |
| 240 | 45.48 / 44.02 / 42.48 / 44.34 | 47.44 / 40.02 / 44.45 / 40.78, steep 2→0 |
| 720 | 6.55 / 119.27 / 96.70 / 18.48 | 68.87 / 68.14 / 68.87 / 66.72, steep 1→0; baseline falls under level, candidate finishes on raft |
| 960 | 29.64 / 47.11 / 28.53 / 45.95 | 72.66 / 46.48 / 94.04 / 49.49, steep 3→0; later route leaves deck, so not full path parity |
| Mixed | 36.43 / 58.58 / 61.63 / 60.08 | exact same paired positions and steep count |

Additional exact guarded candidate replay: 7,286 actual recorded high-rate dt samples quantized to 1/2880s diagnostic scheduler, same input and spawn. 3,538 matched frames, median 720 Hz; first pulse 13.50→55.61 units while still based, steep 1→0. Later scripted route can walk off the deck in both variants; no claim of collision parity or all possible gameplay paths. User’s actual trace and matched diagnostics are actual native engine under Proton, not ordinary live play after the fix.

- Independently built and ran full `make test test-layout test-scale test-close` in disposable Wine/Gamescope prefix. All passed (including original menu hash, ASI export, native Engine.dll hooks/turns, layout, render/depth, close and new deck cases). Actual project production build equals independently validated ASI byte-for-byte, SHA256 `735c365e2f8519461061a25e685879542445fd64f511197c7501e5e8295b1e27`. Actual uninstrumented original-level startup smoke under Proton passed, timed closure. Normal installed ASI remains `daff3eea...`; old runtime/source ZIPs also unchanged. **Do not run the existing installer against the old ZIP thinking it installs this candidate.** No production deployment/commit/publish without user direction.
- Source and previous build backups under local `production-before` in scratch. Added and saved three IDA comments at `0x10486E37`, `0x10486F82`, `0x104876B7`, reopened and verified all; previous comments preserved. Final Engine.dll.i64 SHA256 `2cc340af034d3ad7f29c6c97c6def484e5eccfcf6aa7ae6d537c5e7a99932b7f`.
- Updated isolated passive recorder to corrected ASI `0ddc31d21a6675cc28222c734b1889d97f50a4d1b49b1f11d85f01b550fe225c`. Original map restored and current real saves/settings copied after smoke. Same local `run-live-trace.sh` now runs corrected recorder; original user recording saved separately. User can repeat actual high-FPS input after waking; keep 60 FPS reference unchanged. No model/Qwen calls needed.

### Evidence hashes (local)
- `user-raft-live-20261231-0632.txt` SHA256 `26d4ea7a4446b57f5d9af44d24589e7dad614ac9ffb70d6d63a35a98834b189e`
- `trace-actual-baseline-0.txt` SHA256 `22b075e1bbe1574b1ea67ee466231638f3315008221a222cb92609a6242dabea`
- `trace-actual-baseline-240.txt` SHA256 `eadfdd7039db223359e4e98563b7eb2b151e3a38af54ccf4695352cbdda60642`
- `trace-actual-baseline-60.txt` SHA256 `7537c752ce1680813a4978f0f7447618016d61525d9289925def0c6d625914f9`
- `trace-actual-baseline-720.txt` SHA256 `22d05ad7cb4ee9d041a00415d7d3d099cedf8a40c39374461350327fd77ce6d1`
- `trace-actual-baseline-960.txt` SHA256 `d6f69556325a2bde1c0a7af682b55ce10904bcc489b90734d0047cbbe401b7e4`
- `trace-actual-candidate-0.txt` SHA256 `52c85b6b7ca07bce4dc204e0aa1915fdc84b93e1e7199de27b8ba5b151cb4758`
- `trace-actual-candidate-240.txt` SHA256 `0f65f451f192dc33c02d683b018c88449fd928f4bcd90c233713998593418ce6`
- `trace-actual-candidate-60.txt` SHA256 `36c7953684d1256269900b309157aadb683446211d35dbe0915d75d836682b03`
- `trace-actual-candidate-720.txt` SHA256 `451fbe8de16046a85e9b1697e6285500b6479240cee3d9e02abdb3bdd01f8c1b`
- `trace-actual-candidate-960.txt` SHA256 `08058f5cd26e39c109d6229feed83df05e1f83b414978529638f6b7d7c51b0fc`
- `trace-recorded-baseline.txt` SHA256 `b4aa0798951bf675a55dcf8f7fd4998488817fde90907045eef0ff78427ff0b9`
- `trace-recorded-final.txt` SHA256 `3024c8cf70bb2b5137868e40ba2bf7158ca04aa1766fb1a02082d1deebd5600e`
- `validated-native-tests.log` SHA256 `0bd01d5c33a4a30f6dbe07460b00b8e1a27954f8653f7d2ecd116f2de79d3cd2`
- `production-smoke-asi.log` SHA256 `bdd7238367eeac2241f731f440f6c078acd1a5f5aebcc8b8999258709b7db231`

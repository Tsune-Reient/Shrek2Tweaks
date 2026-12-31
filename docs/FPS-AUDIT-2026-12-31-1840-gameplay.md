# Shrek 2 FPS audit pass 5 — native jump, combat, projectiles, map coverage, 2026-12-31 18:40 MSK

Current production and regular game ASI still `0c4cca433dd5648a4e7162312e609428210b8802593f21b93bca18760c798caf`, camera/potion and all previous fixes. These tests are isolated diagnostic-only; no new production patch warranted by current results. Scratch prison map restored exactly to f681382fee8e71f8335c1f992e6c065fb0c3d6362d0223f54d04ab485a267274, recorder restored after each test. Owner playing another game permitted guarded trials; no process of his was stopped.

## Real player jump and attack timing

Prison test map uses prior known stable KWMover4 flat metal start (actual PIB0; modified spawn and disabled intro/cutscene in scratch only). Same native input route: Jump held 0.5–0.583333s, two Fire presses 2.166667 and 3.666667s; same exact elapsed boundary and stock input dispatch, no physical pad input in probe. Native simulated fixed 60,720 and mixed steps (3,20,12,48,37 units of 1/2880s). Initial native target spawn failed, so this first test is empty-target attack timing, not damage.

| | 60 | 720 | Mixed |
|---|---:|---:|---:|
| Jump apex Z |1286.350220|1285.760742|1286.337280|
| Landing at elapsed seconds |1.133333|1.116667|1.132986|
| First attack active |2.300000|2.300000|2.303819|
| First attack ending |2.666667|2.666667|2.666667|
| Idle again |3.300000|3.300000|3.299653|
| Second attack active |3.800000|3.800000|3.803819|
| Final idle |4.800000|4.800000|4.799653|
| End XY |316.608887,-443.773712|316.770447,-443.978149|316.794159,-444.004822|

Apex difference <1 world unit, landing within normal 60Hz frame, ending XY differences <0.3 units. Native state attack logic runs HitSomebody/MoveAheadABit 44/528/84 times over two attacks, correctly proportional to active update count while state windows remain equal. No extra jump/animation time fix required for this route.

## Actual attack damage and enemy AI

Second controlled test collision-checked native FarMoveActor(0x10430AA0) moved existing Rat1 onto metal floor at distance60 facing player; shorter distances35/45 failed native collision (player obstructed). Native Rat health is float (probe printed bit pattern; decoded 0x40400000=3, 0x40000000=2, 0x3f800000=1). Both runs first attack hit once, health3→2 and bWasHitInThisAttack=1 at elapsed2.383333/2.379167 (60/720); no multiple damage despite 12× per-frame hit queries. In 60 trial enemy hit causes player knockback 3.300–3.733, blocking second Fire. In720 trial player idle at3.3, second attack at3.8 clears latch, hit at3.879167 reduces health2→1; enemy knockback starts4.202778. This is a true divergent gameplay sequence, NOT repeated damage per frame. Actual Rat controller Attack/AttackTaunt use native RandRange (JumpAtHero 0x99832, AttackTaunt state 0x999CE), timers and range decisions; randomized/native trajectories differed, exact reason for enemy attack timing not yet proven. Do not patch damage latch or scale one-shot attack counts. First contact and latch are proven; more controlled AI reproduction would be needed to claim full combat parity.

## Native projectile partial collision

Stock MilkBlob and MilkKnightMilk (PHYS_Projectile6, no bounce bit, extents0) spawned on known controlled metal-start map with native velocity (120,0,-900), actual Engine::physProjectile called directly. Debris is PHYS_Falling2. Both milk types collide and are immediately removed at a partial frame: 60 frame2 hit.Time0.0017565 at z1219.334473; 720 frame24 hit.Time0.555486 at z1218.666504. Contact elapsed about33.36/34.10ms (difference0.74ms); native contact point difference <1 unit. No second loop in contact frame; therefore suspected original-dt reuse in retry at Engine 0x10484FAE/BB/C6 remains static only, not a bug demonstrated in these actual stock projectiles. Do not patch without a real retry path.

## Remaining-map smoke coverage

Guarded mixed-frame startup on unmodified maps: simulated 3,20,12,48,37/2880s repeating; 360 updates over precisely3 seconds each. All 17 remaining main/bonus map startup probes reached MAP_TEST_COMPLETE. Swamp, 8_Prison_PIB and Castle Siege had earlier extensive smoke/native tests. This is not a full playthrough or every cutscene, interaction, input device or native Windows run. Actual per-map actor/physics inventory:
- 11_FGM_Battle: 1537 physics 0:1373 1:29 2:3 5:7 8:9 10:98 13:16
- 2_Carriage_Hijack: 672 physics 0:627 1:10 5:15 8:2 10:16
- 3_The_Hunt_Part1: 1074 physics 0:995 1:13 2:1 5:29 8:6 10:28
- 3_The_Hunt_Part2: 854 physics 0:800 1:16 2:1 5:12 8:7 10:14
- 3_The_Hunt_Part3: 1071 physics 0:994 1:19 2:3 5:18 8:6 10:24
- 3_The_Hunt_Part4: 1828 physics 0:1700 1:23 2:4 5:30 8:37 10:32
- 4_FGM_Office: 195 physics 0:176 1:13 8:4
- 4_FGM_PIB: 1569 physics 0:1326 1:31 2:10 5:86 8:24 10:90
- 5_FGM_Donkey: 1324 physics 0:1277 1:27 2:1 5:5 8:7 10:5
- 6_Hamlet: 1717 physics 0:1550 1:25 2:1 5:67 8:6 10:66
- 6_Hamlet_End: 1937 physics 0:1733 1:5 2:12 5:87 8:10 10:88
- 6_Hamlet_Mine: 1028 physics 0:847 1:16 5:74 8:8 10:81
- 7_Prison_Donkey: 2605 physics 0:2354 1:34 2:12 5:70 8:35 10:84 13:6
- 9_Prison_Shrek: 2552 physics 0:2242 1:33 2:13 5:22 8:46 10:172 13:2
- Beanstalk_bonus: 686 physics 0:381 1:6 5:160 8:1 10:136
- Beanstalk_bonus_dawn: 631 physics 0:326 1:6 5:160 8:1 10:136
- Beanstalk_bonus_knight: 706 physics 0:401 1:6 5:160 8:1 10:136

## Effects and audio static review

Engine UParticleEmitter::SpawnParticles 0x10464710 uses rate*DeltaTime + previous fractional count, floors and returns remainder; UParticleEmitter::UpdateParticles age += dt; UTrailEmitter::UpdateParticle 0x10544360 advances trail ring only on squared displacement vs squared distance threshold (emitter+0x4B4), not blindly every frame; current segment stores level time. Existing native fluid accumulator and emitter timing inspected. No new effect patch warranted; actual particles/trails visual parity remains unverified. ALAudio UALAudioSubsystem::Update 0x1000A930 consumes scene listener spatial transform and updates OpenAL sources; UpdateAmbientSounds 0x1000A500. Limited static review, no demonstrated defect; tests used -nosound, actual audio playback timing and fade remain untested. New annotated ALAudio.dll.i64 saved in project analysis, SHA dbc2ee573d73cf2470a57835e33136d2ffac80eed7455b541a4d50303753c8a5; binary d1e85d937357e3940017758dfb558db2d3ab33372f09120e2b20d2f65099b5ea. Engine IDB annotations saved and closed for jump, contact, projectile, emitter/particle/trail.

## Next / remaining

Actual Karma PHYS13 actor instances found in Prison Donkey, Prison Shrek and FGM Battle. Native world-step and actual impulse trace completed in the [Karma follow-up](FPS-AUDIT-2026-12-31-1841-karma.md); no lost solver time was demonstrated. Remaining limitations: actual full-level gameplay including ladder/swimming/complex fight AI, physical stick and synced target/boss-specific camera behavior, full native Windows, audio playback and visual effect equality. These are not claimed complete. Current source and prior fixes remain unchanged from bottle checkpoint.

Evidence: /home/reient/.cache/shrek-full-fps-audit.CkxIGaxL/combat-60/720/0.txt, contact-60/720.txt, projectile-direct-60/720.txt, map-*.txt, status-*.txt, corresponding logs, dedicated diagnostic sources and builds. Original retail assets never changed or published.

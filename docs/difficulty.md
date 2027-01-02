# Optional difficulty modes

Change **Game → Advanced → Difficulty** at any time. The selection applies globally, including existing saves, and is stored in `System/Shrek2Tweaks.ini` under `[Game] Difficulty`. Missing or unrecognized values select Vanilla. Existing named selections remain valid (Easy now means the newly balanced Easy mode).

| Mode | Standard 5 HP hit | Hits from 100 HP | Ordinary enemy HP loss |
|---|---:|---:|---:|
| Vanilla | 5 | 20 | Original |
| Easy | 9 | 12 | Original |
| Normal | 17 | 6 | Original |
| Hard | 25 | 4 | Original |
| Shrek Must Die | 50 | 2 | ×0.5 (twice effective health) |
| Happily Ever After... or Not | Lethal on a positive accepted hit | 1 | Lethal on a positive accepted hit |

In Shrek Must Die and Happily Ever After... or Not, save fairies are absent and deaths restart the current level rather than restoring a checkpoint. Other modes keep the original checkpoint behaviour. Normal level-start/progression saves still work; no existing save is deleted.

The hit count is a reference for accepted 5 HP hits at 100 HP, not a fixed number for all enemies. Weak attacks scale up to the reference hit; stronger native attacks retain their ordering, but their added damage tapers toward zero as original damage approaches 100 HP. For original positive damage 1–5, scale by the reference hit and round up; for 6–99, add ceil((reference hit − 5) × (100 − original damage) / 95), capped at 99. Native damage of 100 or above stays unchanged. Deliberate one-hit mode is the exception. A damaged hero can still die normally from any sufficiently powerful hit.
There is no modification to gravity, movement, knockback constants, animation rates, original health pickup values or package state code. The optional chain attack still kills through its native path. Boss phases and explicit scripted death/instant-kill paths (including bats and spiders) are not converted into generic HP-based combat. Invalid hits, ordinary non-damaging bounces, immunity, healing and zero-damage events remain governed by the original game. Shrek Must Die uses half of real ordinary enemy damage rather than repeatedly multiplying serialized HP, so changing modes or loading old saves cannot double an already-scaled health value.

## Implementation and evidence

- Core.dll exported `UObject::ProcessInternal` thunk 0x10101997 → 0x1013C380. The original Core `CallFunction` and `ProcessEvent` use this entry after all parameters have been evaluated. The hook matches the actual reflected `SHGame.ShHeroPawn.TakeDamage` (export 770, stock disk 0x45EDB, expanded size 714), first property IntProperty `Damage` offset 0. Only the currently possessed ShHeroPawn is scaled. This includes Mongo's native superclass call; state-specific immunity/early returns and the original death/knockback path are preserved.
- For ordinary enemies, `ShEnemyController.DamageEnemy` (export 3307, disk 0x5E76C, expanded size 1162) uses primitive int-to-float casts at expanded operands +0x15C (HP subtraction), +0x387 (refund on rejected ordinary Crushed contact). The actual Damage integer and damage type remain unmodified. Matching FFrame, function, exact bytecode and reflected local parameter are required. The refund uses precisely the amount actually subtracted, including in the one-hit mode. Boss subclasses are excluded.
- Rat.TakeDamage (export 6714, disk 0x91FB7, expanded size 224) has the actual HP subtraction at operand +7. Engine.Pawn.TakeDamage (expanded size 908) has its HP subtraction at +0x1B6, limited to creature targets. Stock Bat.TakeDamage and Spider.TakeDamage use explicit controller dying states even with HP=1, not ordinary HP subtraction. Scripted instant kills and objectives are left intact; boss-specific routes and props are not modified.
- Existing native chain-attack scope explicitly preserves lethal accepted chain contacts on Shrek Must Die. A normal rejected bounce continues to refund the native damage in all modes.
- All code is in the existing ASI. No engine/script file, save format, or pause point is changed. The verified Core/Engine/package hashes and exact native thunk bytes guard unsupported versions. Vanilla passes through the original evaluator without changing any parameter.

## Initial game tests (Wine/Proton, isolated copy)

The first build used Normal x2, Hard x4 and Shrek Must Die x8; the owner requested stronger damage after playing. These are the original validation results, not the rebalanced values. Other mechanics remain unchanged.

Swamp controlled native ProcessEvent calls, actual Shrek0 100 HP, spawned original PeasantMelee 4 HP and real damage/controller functions. Same original 5 HP hero combat hit and 1 HP enemy hit:

| Mode | Hero HP after hit | Regular enemy HP after hit | Rejected ordinary stomp |
|---|---:|---:|---:|
| Easy | 95 | 3 | 4 |
| Normal | 90 | 3 | 4 |
| Hard | 80 | 3 | 4 |
| Shrek Must Die | 60 | 3.5 | 4 |
| Happily Ever After... or Not | 0, stateHeroDying | 0, stateFaint | 4 |

Additional original-map direct native event checks: Puss on Shrek Must Die (100→60, Rat0 3→2.5) and one-hit (100→0, Rat0 3→0, native controller Dying); Donkey, human Shrek, and Mongo on Hard (each 100→80); Puss boss on one-hit mode (100→99 on a valid boss hit, stock phase semantics preserved). Bat and spider native dying-state behavior unchanged.
Physical native three-target chain test: Shrek Must Die at 720 FPS and one-hit at 60 FPS both removed all three targets, preserved the original `jumpattacktoidle` 1.2 rate / .01 tween, three native blue Body_Slam effects, and normal `JumpLandToStand` after the rebound chain. A fourth ordinary non-attacking bounce left its target alive. Hero death followed the original one-hit logic when a surviving enemy later attacked.
Native full suite: damage helper tests, INI persistence, selector, existing menu/layout/scale/close and chain tests. No full campaign or native Windows gameplay playthrough yet.

## Rebalanced difficulty (owner gameplay feedback, 2027-01-01)

Changed only the received-damage multipliers to Normal x8, Hard x12 and Shrek Must Die x16; Easy and Happily Ever After... or Not, enemy effective health, all native state/animation/physics logic, and existing save/INI values are unchanged. Repeated the actual Shrek0 100 HP, 5 HP stock combat-hit case: Normal 100→60, Hard 100→40, Shrek Must Die 100→20. Enemy ordinary damage and rejected stomp results remained 4→3 / 4→4 on Normal and Hard, and 4→3.5 / 4→4 on Shrek Must Die. Full native menu/layout/scale/close and damage regression suite passed. Balance awaits the owner's manual gameplay review.

## Hit-count rebalance and hazard verification (2027-01-01)

After manual review, the user requested distinct Vanilla, Easy, Normal and Hard modes with 20, 12, 6 and 4 reference hits. The prior flat multipliers were too aggressive for harder hazards. The damage curve above retains the original death paths, original damage source, and current HP-independent scaling. Native helper tests cover every original damage integer 1–99, monotonic ordering by hit and difficulty, no newly lethal single hit at full 100 HP, original lethal hits, and unchanged healing/rejected crushes. The full native menu/layout/scale/close suite passed.

On the original Hunt Part 3 level, actual Snapdragon10 has DamageAmount=15 and touchDamageAmount=5; the stock Snapdragon.DamagePlayer script (export 8184, disk 0xCD6CD; reflected HitLocation and DamageType parameters) ran against actual Donkey1. Vanilla HP 100→85; revised Normal HP 100→74, both stock stateKnockBack. The previous ×8 Normal would have turned 15 into 120. This is a controlled native script call, not a full playthrough.

All six modes passed actual Shrek0 controlled native damage checks (100→95/91/83/75/50/0), ordinary enemy HP 4→3/3/3/3/3.5/0, and rejected ordinary stomp HP 4→4 in every mode. One-hit hero death used the stock stateHeroDying path.

## No-checkpoint modes (2027-01-02)

- In Shrek Must Die and Happily Ever After... or Not only, intercept the reflected stock SavePointFairy.Touch, SHSavePoint.Touch and KWGame.SavePoint.Touch functions (225/331/129 expanded bytes). The fairy and its owned visual effects are omitted at Engine FDynamicActor::Render (verified 0x1030499E thunk to 0x1049C710). No persistent visibility/collision flags, save format, difficulty damage curve, or original package bytes are changed. Returning to a lower mode restores normal rendering and touch handling.
- Core GNatives[7] (0x10133B30) still evaluates the original conditional of ShHeroPawn.stateHeroDying (532 bytes); for the possessed hero at operand +0x15F only, select the stock fresh-level branch +0x1E0. Death animation and travel scheduling are untouched. A loaded .usa overrides LastURL with the save path, so merely issuing the stock ?restart incorrectly reloads the same checkpoint. At the two exact death-state string operands (+0x14E and +0x1F4), Core GNatives[0x1F] (0x1013D0E0) uses the persisted LevelInfo.LevelEnterText original map identifier when the loaded package differs. Require a simple name and matching existing Maps/*.unr. The retail save format, native travel type and other URL options are preserved. Unknown/custom map identifiers fall back to the original travel behavior rather than constructing an unverified URL.
- Real isolated Proton-CachyOS/DXVK tests: Vanilla fairy Touch saved slot 1 and native death reloaded Save1 at the checkpoint. Shrek Must Die blocked Touch and actual fairy draw, retained normal intro save, and native death returned to fresh Swamp at the original start (100 HP). Happily Ever After... or Not loaded the Vanilla-created Save1, then restarted the original Swamp (not Save1). An isolated read-only copy of an existing Puss prison save also returned to 8_Prison_PIB (not 7_Prison_Donkey or the checkpoint), at the original level-start coordinates (-1474.77, -3811.63, 286.71), full health; a subsequent death returned to the same start. The original source save hash was unchanged. All native package, layout, render-scale, difficulty, chain, close and branding regressions passed. Actual native Windows and every individual map were not tested.

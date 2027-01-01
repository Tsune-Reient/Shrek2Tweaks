# Optional difficulty modes

Change **Game → Advanced → Difficulty** at any time. The selection applies globally, including existing saves, and is stored in `System/Shrek2Widescreen.ini` under `[Game] Difficulty`. Missing or unrecognized values select Easy.

| Mode | Damage received by possessed hero | Ordinary enemy HP loss |
|---|---:|---:|
| Easy | Original | Original |
| Normal | ×8 | Original |
| Hard | ×12 | Original |
| Shrek Must Die | ×16 | ×0.5 (twice effective health) |
| Happily Ever After... or Not | Lethal on a positive accepted hit | Lethal on a positive accepted hit |

There is no modification to gravity, movement, knockback constants, animation rates, original health pickup values or package state code. The optional chain attack still kills through its native path. Boss phases and explicit scripted death/instant-kill paths (including bats and spiders) are not converted into generic HP-based combat. Invalid hits, ordinary non-damaging bounces, immunity, healing and zero-damage events remain governed by the original game. Shrek Must Die uses half of real ordinary enemy damage rather than repeatedly multiplying serialized HP, so changing modes or loading old saves cannot double an already-scaled health value.

## Implementation and evidence

- Core.dll exported `UObject::ProcessInternal` thunk 0x10101997 → 0x1013C380. The original Core `CallFunction` and `ProcessEvent` use this entry after all parameters have been evaluated. The hook matches the actual reflected `SHGame.ShHeroPawn.TakeDamage` (export 770, stock disk 0x45EDB, expanded size 714), first property IntProperty `Damage` offset 0. Only the currently possessed ShHeroPawn is scaled. This includes Mongo's native superclass call; state-specific immunity/early returns and the original death/knockback path are preserved.
- For ordinary enemies, `ShEnemyController.DamageEnemy` (export 3307, disk 0x5E76C, expanded size 1162) uses primitive int-to-float casts at expanded operands +0x15C (HP subtraction), +0x387 (refund on rejected ordinary Crushed contact). The actual Damage integer and damage type remain unmodified. Matching FFrame, function, exact bytecode and reflected local parameter are required. The refund uses precisely the amount actually subtracted, including in the one-hit mode. Boss subclasses are excluded.
- Rat.TakeDamage (export 6714, disk 0x91FB7, expanded size 224) has the actual HP subtraction at operand +7. Engine.Pawn.TakeDamage (expanded size 908) has its HP subtraction at +0x1B6, limited to creature targets. Stock Bat.TakeDamage and Spider.TakeDamage use explicit controller dying states even with HP=1, not ordinary HP subtraction. Scripted instant kills and objectives are left intact; boss-specific routes and props are not modified.
- Existing native chain-attack scope explicitly preserves lethal accepted chain contacts on Shrek Must Die. A normal rejected bounce continues to refund the native damage in all modes.
- All code is in the existing ASI. No engine/script file, save format, or pause point is changed. The verified Core/Engine/package hashes and exact native thunk bytes guard unsupported versions. Easy passes through the original evaluator without changing any parameter.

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

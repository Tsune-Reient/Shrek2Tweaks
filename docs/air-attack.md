# Playable heroes' chained air attacks (rewritten 2026-12-31)

Code: `src/air_attack.hpp`. Option: `[Game] ChainJumpAttack` (default 1, read at startup).

## Behaviour

- A jump attack that lands on an enemy starts a chain. Until the currently possessed hero lands on anything else, every regular enemy they bounce on is defeated. Bosses, friends and the ground end the chain.
- The first hit keeps its stock damage, and so does a plain jump onto an enemy. Bounce height, gravity and controls are stock.
- After any bounce out of an air attack, every hero gets the normal landing animations back. This is a fix for a stock bug and does not depend on the option.

## How the game handles a stomp

Landing on ground or on a pawn runs `setPhysics` → `SetBase` → `KWPawn.BaseChange`. On a pawn, `Engine.Pawn.BaseChange` then calls `TakeDamage(..., 'Crushed')` on it and `JumpOffPawn` on the hero.

- `ShEnemy` (knights, bandits, elves, peasants): `ShEnemyController.DamageEnemy` looks at the hero's state, not at health. In `stateStartAirAttack` or `stateContinueAirAttack` the enemy goes to its own `stateAirAttack` and is destroyed, usually with health left. In any other state the damage is **given back**.
- `ShEnemyCreature` (rats and similar): real health, usually one point per stomp.
- Both air attack states leave for `StateIdle` in `JumpOffPawn`. That is why only the first stomp counts, and why `LandAnims` kept the attack animation: only the skipped animation notifies reset it.

So a chained stomp puts the currently possessed hero into `stateContinueAirAttack` just before the stock code runs. That state's `BeginState` only sets `LandAnims`. Creatures are also reduced to one health, but only after successfully entering the stock attack state.

## The hook

`KWPawn.BaseChange` is replaced through `UFunction::Func` (`+0x94`). `UObject::ProcessEvent` calls that pointer, `UObject::CallFunction` does not, so this only works for events raised by the engine. No package or state code changes, so saves are unaffected.

The hook now accepts the viewport's currently possessed pawn if it derives from SHGame.ShHeroPawn (rather than only SHGame.PIB). The player identity check excludes NPC versions of the same hero classes. The chain is cleared on level change or loss of possession, and ground, friendly pawns and bosses retain the old exclusions. The native transition, bounce and landing animation cleanup otherwise remain unchanged. No gravity, animation rate or package bytecode changes.

## Checked

RootBrz's original real-game Puss tests under headless Wine, stock maps, with enemies placed under Puss:

| Map | Option | First hit | Second | Third | Plain jump after landing |
|---|---|---|---|---|---|
| `4_FGM_PIB`, elves with 4 health | 1 | defeated | defeated | defeated | no damage |
| `4_FGM_PIB` | 0 | defeated | no damage | no damage | no damage |
| `8_Prison_PIB`, rats with 3 health | 1 | 3 → 2 | defeated | defeated | 3 → 2 |
| `8_Prison_PIB` | 0 | 3 → 2 | 3 → 2 | 3 → 2 | 3 → 2 |

Not checked: play by hand, bosses in the game, native Windows. `make test-scale` covers when a chain starts and ends, including bosses.


### All-playable-heroes extension

The full native suite passed (menu/HUD/package, layout, scaling, close timing and native Engine regression). Unit checks cover the hero subclasses, NPC identity exclusion, boss exclusion, ordinary jumps, ground reset and possession change.

Additional isolated real-game checks invoked the actual Engine APawn::SetBase (0x103E5950) and its BaseChange event with the currently possessed pawn and distinct existing enemies. These are controlled contact tests, not complete natural jump trajectories or full manual playthroughs.

| Actual pawn / map | Option | First contact | Second and third | Ground / subsequent ordinary contact | Native upward velocity |
|---|---:|---|---|---|---:|
| Donkey0 / 5_FGM_Donkey | 1 | ElfHazMat1 enters stateAirAttack | ElfHazMat3 and ElfProjectile1 enter stateAirAttack | chain reset; fourth stays NoticeHero | 222 |
| Donkey0 / 5_FGM_Donkey | 0 | same first stateAirAttack | stay StateRouting / stateHangAround | same normal behavior | 222 |
| PIB0 / 4_FGM_PIB | 1 | elf enters stateAirAttack | next two elves enter stateAirAttack | reset; fourth stays stateHangAround | 219 |
| ShrekHuman0 / 9_Prison_Shrek | 1 | KnightMelee controller exits stateHangAround | same native controller transition on subsequent two knights | reset; fourth stays stateHangAround | 238 |

After each tested contact the player returned to StateIdle with both class-default landing animations restored. Ogre Shrek0 class was positively identified as an eligible player and successfully entered the stock stateStartAirAttack on 1_Shreks_Swamp and 2_Carriage_Hijack; no existing eligible enemies were available in those starting scenes, so a live ogre chained kill remains unverified. Knight controller transitions were observed, not eventual destruction; no claim of full damage validation for those actors. Native Windows and real manual gameplay are still open. No gameplay physics or animation-rate writes are added.

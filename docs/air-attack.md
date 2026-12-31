# Puss in Boots' air attack (rewritten 2026-12-31)

Code: `src/air_attack.hpp`. Option: `[Game] ChainJumpAttack` (default 1, read at startup).

## Behaviour

- A jump attack that lands on an enemy starts a chain. Until Puss lands on anything else, every enemy he bounces on is defeated. Bosses, friends and the ground end the chain.
- The first hit keeps its stock damage, and so does a plain jump onto an enemy. Bounce height, gravity and controls are stock.
- After any bounce out of an air attack, every hero gets the normal landing animations back. This is a fix for a stock bug and does not depend on the option.

## How the game handles a stomp

Landing on ground or on a pawn runs `setPhysics` → `SetBase` → `KWPawn.BaseChange`. On a pawn, `Engine.Pawn.BaseChange` then calls `TakeDamage(..., 'Crushed')` on it and `JumpOffPawn` on the hero.

- `ShEnemy` (knights, bandits, elves, peasants): `ShEnemyController.DamageEnemy` looks at the hero's state, not at health. In `stateStartAirAttack` or `stateContinueAirAttack` the enemy goes to its own `stateAirAttack` and is destroyed, usually with health left. In any other state the damage is **given back**.
- `ShEnemyCreature` (rats and similar): real health, usually one point per stomp.
- Both air attack states leave for `StateIdle` in `JumpOffPawn`. That is why only the first stomp counts, and why `LandAnims` kept the attack animation: only the skipped animation notifies reset it.

So a chained stomp puts Puss into `stateContinueAirAttack` just before the stock code runs. That state's `BeginState` only sets `LandAnims`. Creatures are also reduced to one health.

## The hook

`KWPawn.BaseChange` is replaced through `UFunction::Func` (`+0x94`). `UObject::ProcessEvent` calls that pointer, `UObject::CallFunction` does not, so this only works for events raised by the engine. No package or state code changes, so saves are unaffected.

## Checked

Real game, headless Wine, stock maps, with enemies placed under Puss:

| Map | Option | First hit | Second | Third | Plain jump after landing |
|---|---|---|---|---|---|
| `4_FGM_PIB`, elves with 4 health | 1 | defeated | defeated | defeated | no damage |
| `4_FGM_PIB` | 0 | defeated | no damage | no damage | no damage |
| `8_Prison_PIB`, rats with 3 health | 1 | 3 → 2 | defeated | defeated | 3 → 2 |
| `8_Prison_PIB` | 0 | 3 → 2 | 3 → 2 | 3 → 2 | 3 → 2 |

Not checked: play by hand, bosses in the game, native Windows. `make test-scale` covers when a chain starts and ends, including bosses.

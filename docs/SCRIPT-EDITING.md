# Editing UnrealScript without breaking saves

Read this before changing any script in a `.u` package, on disk or in memory.

## The rule

**Never move code inside a state.** Insert, remove or resize nothing before or between its pause points.

A save (`Save*.usa`) stores where each actor's state code is paused, as a byte offset into that state's script. State code pauses at latent calls such as `Sleep` and `FinishAnim`. If the code moves, a save resumes in the middle of another instruction and the game can freeze. If the script gets shorter than the offset, the engine stops with an error while loading. This affects every actor in the saved level, including ones the player has not met yet.

## What is safe

| Edit | Safe for saves? |
|---|---|
| An ordinary function, any size | Yes. It finishes at once, so no position inside it is saved. |
| State code, same size, every pause point in place | Yes. For example, a different number. |
| State code, new code appended and reached by a same-size jump | Should be, if the new code has no latent call and no pause point moves. Not tested. |
| State code, anything inserted, removed or moved | **No.** |

## Which to use

1. Edit a function if the behaviour can be changed there.
2. Change values in place if state code only needs a different number.
3. Otherwise leave the state alone and hook the native calls it makes. `src/puss.hpp` is the example: it recognizes the state by name, script size and position. `Sleep` and `FinishAnim` serve every actor, so check for the right one first and pass everything else through.

Hooks must also leave the script paused only at stock positions, so saves work in other builds and without the plugin.

## Before releasing a change to state code or its hooks

1. Make a save on an affected level with the **previous** build and load it with the new one.
2. Make a save with the new build and load it with the previous one.
3. Load each from a fresh start of the game, and play until the changed actor has acted.

`make test` cannot find this problem: it never loads a save.

## What happened

On 2026-12-31 two builds enlarged `BossPib.StateIdle`, and one of them also `StateTaunt`. Saves of `3_The_Hunt_Part4` from the first build froze the game in the second, even before the boss fight. The script is stock again, and `puss::repairPosition` fixes those saves while they load. Keep that repair: players may still have them. Details are in [Puss boss pacing](2026-12-28-gameplay.md#puss-boss-pacing-added-2026-12-31).

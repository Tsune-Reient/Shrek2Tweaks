# Playable heroes' chained air attacks (visual-preserving rewrite)

Code: `src/air_attack.hpp`. Option: `[Game] ChainJumpAttack=1` (default; read at startup).

## Intended behaviour

The initial jump attack is stock. Subsequent contacts with living regular enemies during the same rebound chain cause the original enemy defeat reaction, while the hero continues the **original** repeated impact pose, blue shockwave, sound and bounce. Bosses, friends and the ground end the chain. Corpses retain stock collision behavior. The chain is restricted to the viewport's currently possessed ShHeroPawn (Shrek, human Shrek, Donkey, Puss, etc.); NPC heroes are excluded. Level change and possession loss clear the chain. Normal jumps after landing use the original landing sequences, regardless of the option. No gravity, physics, velocity, animation rate, camera, or emitter changes.

## Why the preceding version changed the look

Landing on a pawn triggers the native SetBase and KWPawn.BaseChange, then Engine.Pawn.BaseChange calls TakeDamage with the original Crushed damage type and JumpOffPawn. The earlier damage-only HP boost worked for creatures but ShEnemyController.DamageEnemy returns the health on ordinary crushed hits unless the hero is in stateStartAirAttack or stateContinueAirAttack. The later rewrite forced the hero into stateContinueAirAttack for every contact, then explicitly returned to StateIdle and immediately restored LandAnims. That corrected the enemy decision but altered the stock hero's repeated impact animation/notify sequence.

ShHeroPawn.stateStartAirAttack.BeginState assigns the attack landing animations; both JumpOffPawn overrides call stock super then go idle (SHGame.u exports 12870 and 12890, disk 0x2712DE and 0x27151B). The native repeated PlayLanded uses those names during a rebound. For Shrek the original jumpattacktoidle renders the arms-out pose and its animation notify PlaySoundBellyFlop2 spawns the stock Body_Slam blue shockwave. Clearing LandAnims early changes later contacts to ordinary JumpLandToStand. The original unrelated fault is leaving attack landing names through a subsequent ordinary jump **after** the whole rebound finishes. Restore class defaults after the actual grounded world tick, not on each airborne enemy contact.

## Implementation

- Keep KWPawn.BaseChange UFunction::Func (+0x94) hook. Scope a follow-up contact to the actual base, living attackable regular enemy, currently possessed hero, and that victim's actual controller. No forced GotoState and no added PlayAnim, PlaySound or emitter call. Clear chain on ground, boss, friend, loss of possession, or level change.
- Regular enemies: Core UObject::execIsInState (0x101327A0, GNatives[0x119]) evaluates the original name and returns a DWORD. In SHGame.ShEnemyController.DamageEnemy (export 3307, disk 0x5E76C, expanded script 1162 bytes), the Crushed branch checks the hero at NameConst operands +828 (stateStartAirAttack) and +848 (stateContinueAirAttack). Native traces confirmed both return false when the hero is genuinely idle after the first bounce. Call the original evaluator once and override only its result at those exact offsets, name and opcode, only while the matching hero and victim controller are in the scoped contact. The enemy performs its own stock stateAirAttack/death handling; the hero never changes state for the damage fix.
- Creatures: the stock HP-based damage call in Engine.Pawn.BaseChange (export 2697, disk 0x374DE) receives a minimum of the current health rounded up. Scope the exact TakeDamage first operand by native virtual call and FloatToInt argument evaluation; preserve the original damage type, physics and original victim event. First hit and unchained contacts are unchanged.
- Defer restoration of both LandAnims to class defaults until after a grounded tick. The entire native impact pose, final landing and their animation notifies run unchanged. Restore pending ownership on loss/level switch without dereferencing an old player. Non-player landing cleanup remains as in the earlier fix.
- Verified retail package and native Core address guards; no SHGame.u or Engine.u edits, no state-code resizing, no forced animations or extra effect spawning, no save changes.

## Native validation

User reference (13.418 s): roughly 4.2–9.5 s, Shrek repeatedly makes the arms-out impact pose and blue shockwaves. Inspected sampled frames. The desired behavior is the stock visual repeated on *every* bounce, with actual enemy death on the follow-up impacts.

Matched real-game isolated Swamp fixture on actual Shrek0, original Jump/double Jump/Fire input and native collision. Tutorial-gated jump attack enabled in diagnostic only; four stock PeasantMelee actors with their actual precombat/combat controllers spawned and repositioned under the hero in the scratch game. Lateral fixture guard only while bouncing; no vertical, animation or FX writes. Both modes use the same production candidate and fixture; 60 FPS:

| Contact | time | animation/rate/tween (on and off) | stock Body_Slam spawn time (both) | off | on |
|---|---:|---|---:|---|---|
| 1 | 1.416667 | jumpattacktoidle / 1.2 / .01 | 1.516667 | enemy stateAirAttack | same |
| 2 | 1.933333 | jumpattacktoidle / 1.2 / .01 | 2.033333 | HP stays 4, survives | HP 4→3, stateAirAttack, removed |
| 3 | 2.433333 | jumpattacktoidle / 1.2 / .01 | 2.533333 | HP stays 4, survives | HP 4→3, stateAirAttack, removed |

All three JumpOffPawn native upward velocities were 244 in both modes. Initial attack state and subsequent StateIdle path identical. Final ground impact likewise plays the original attack pose and Body_Slam; on subsequent normal jump LandAnims were class defaults, and a fourth ordinary enemy collision did not chain. In the enabled run all three distinct contacted peasants were removed from the actor list; the disabled control retained the second and third. Native GNatives[0x116] Actor.Spawn at Engine 0x104D6A90 (registration 0x106417F0) recorded actual PlaySoundBellyFlop2 Body_Slam spawn for every hit. Captured three actual 640x360 native SHOT frames showing the **same arms-out pose with the fresh blue ring**, including both subsequent impacts. These are local-only diagnostic screenshots.

At 720 FPS the three native contacts at 1.405556, 1.929167, 2.416667 s each played jumpattacktoidle rate 1.2, tween .01 and the native rebound was 244. Body_Slam spawns 1.502778, 2.026389, 2.513889 s; three distinct peasants were all removed and the fourth remained alive. Final normal landing default restored. The guarded launcher stopped the scratch compositor after the full completion marker; no incomplete test counted.

The actual Puss prison fixture produced matched 60 FPS stock/candidate first and second impact animations jump_attacktoidle, rate 1.2/tween .01. With the option off, each healthy rat loses one HP per bounce; with it on, Rat0 and Rat14 each go 3→0 on the first subsequent contact. Same first hit, original jump_attacktoidle on every impact and the following ordinary jump uses JumpLandToStand. Repeated at 720 FPS, chain completion and subsequent ordinary 3→2 damage verified. Native Donkey factory contact A/B: first elf stateAirAttack unchanged, next two remain active normally but enter stateAirAttack with chain on; hero was StateIdle after each contact and bounce velocity 222, original attack landing names preserved. The fourth ordinary contact remained unchanged. Earlier all-hero tests confirmed human Shrek and class ownership; this rewrite preserves native state for every hero, with no special Puss restriction.

Full native menu/HUD/package, layout, scaling, close timing and Engine regression passed. Unit checked exact script offsets, original evaluator once, wrong hero/controller/site/name/size and disabled context, boss/NPC/possession exclusions. Native Windows and a full uninstrumented/manual playthrough remain open. No visual parity claim for other enemy-specific effects beyond the tested paths.

# Puss's stale attack landing animation after a lethal jump attack

## Reproduction and confirmed cause

Owner report: after killing an enemy with a jumping attack, Puss repeatedly uses the attack animation when jumping normally onto the ground.

Native isolated Prison PIB test: actual playable PIB0; collision-checked native relocation of Rat1 under the falling hero shortly before impact, set rat health to 1 only in scratch. Same Jump press at 0.5s, Fire at 0.666667s; follow-up jumps at 2.5/4.0s. The stock attack lands on the live rat, rat health 1→0, native BaseChange calls JumpOffPawn, and the actual player enters StateIdle while bouncing vertically. The small test platform can toss the hero off the edge; the improved diagnostic zeros only lateral velocity during the post-kill bounce period to keep the hero on the platform. This fixture-only intervention does not touch animation, LandAnims, state, attack damage or vertical velocity. Original game assets, saves and live ASI were not changed by the investigation.

Stock SHGame.u:
- ShHeroPawn.stateStartAirAttack.BeginState, export 7588, 0xAC61A, sets KWGame.KWPawn.LandAnims[0] and [1] to EndAirAttackAnim. ContinueAirAttack.BeginState, export 12877, 0x271410, sets both to ContinueAirAttackAnim.
- The intended reset is in ShHeroPawn.AnimNotifyBlendOutEndAirAttack (11942, 0x2658A0), assignments at 0x2658C3–0x2658D8, and AnimNotifyBlendOutContinueAirAttack (12027, 0x268D55), assignments at 0x268D78–0x268D8D. Both restore the class-default landing names. Their later state transitions differ and must not be copied.
- Both early JumpOffPawn exits (12870 at 0x2712DE and 12890 at 0x27151B) call Engine.Pawn.JumpOffPawn, then GotoState(StateIdle). Neither restores LandAnims. The actual lethal jump attack takes this early exit, bypassing normal notification cleanup.
- Native mesh playback at 60 and 720 FPS confirmed the stale LandAnims lead to a subsequent normal jump playing jump_attacktoidle on landing, at channel 1 alpha 1. This is a stock script state-cleanup defect, not a frame-rate calculation defect. Do not patch global skeletal animation or skip attack events.

## Narrow candidate

Append the exact two native class-default LandAnims assignments after the existing super JumpOffPawn call and before the original GotoState(StateIdle). Both exported replacements are 22 serialized bytes longer, expanded script length 15→45. Stock function export offsets move into the existing hash-guarded private package image; original package is never overwritten. Preserve all original damage, bounce velocity, state transitions, non-bouncing attack completion and native blending. No change to rootBrz's boss-pacing option or newer console features.

Engine native animation observation: AActor mesh instance +220; skeletal instance animation channels TArray +256/+260, 112 bytes per channel, sequence +8, normalized frame +16, alpha float +76, blend flag +56, target alpha +92, blend duration +88. Engine decompilation at 0x104E8DE0, 0x104E51D0, 0x104E8EC0 and local IDB annotations saved.

## Native results

| Trial | Lethal contact | LandAnims after contact | Later normal landing(s) |
|---|---:|---|---|
| Baseline 60 | 0.983333s, hp 1→0 | attack/attack | jump_attacktoidle at 3.133333s, 4.633333s |
| Candidate 60 | 0.983333s, hp 1→0 | JumpLandToStand / jumplandtorun | JumpLandToStand at 3.466667s after a double jump and 4.633333s after normal jump |
| Baseline 720 | 0.969444s, hp 1→0 | attack/attack | jump_attacktoidle at 3.116667s, 4.616667s |
| Candidate 720 | 0.969444s, hp 1→0 | JumpLandToStand / jumplandtorun | JumpLandToStand at 3.116667s, 4.616667s |

At 720 FPS both A/B trials landed two subsequent ordinary jumps after the target was gone; their landing times match exactly. At 60 the baseline and candidate both reproduced the original kill but differed in incidental repeated contacts/AI and subsequent double-jump state; not a claim of full trajectory parity. Initial attack-to-idle animation still plays on the lethal contact, as intended. No visible stale attack landing remained in tested candidate. The StartAirAttack path is actually reproduced; the ContinueAirAttack early exit has the same verified bytecode pattern and regression assertion, but was not separately exercised in gameplay. Native Windows and owner visual confirmation remain pending.

Package SHA-256 on 83d7441 with both ordinary-function changes: `7eaa23d258f4ce6423283adfefc57d0de1a04e8dabef79250256547b9d0c0ea6`. Structural assertions verify both replacement exports, exact restored fields, unchanged super call and Idle return. Both edits are non-latent ordinary functions; no state-code pause positions move. The native regression suite passed on the release base. Cross-build save/load and live owner testing are pending. See [chain impact tests](PIB-CHAIN-ATTACK-2026-12-31.md) for integration details.

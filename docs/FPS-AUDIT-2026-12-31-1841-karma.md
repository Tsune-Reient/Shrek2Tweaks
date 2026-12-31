# Native Karma solver audit — 2026-12-31

## Evidence and outcome

Prison Donkey contains six genuine PHYS_Karma (13) Chain actors. The native world solver (Engine.dll 0x103D3400, ULevel::Tick; phase call sites 0x103D3618 and 0x103D37C8; wrapper 0x103087BA to 0x103BC290) is enabled by the actual level flags. On this map LevelInfo +1304 = 9, time scale +1224 = 0.9 and Karma scale +1228 = 1.0.

A controlled isolated native trace applied the same 2000,0,2000 impulse at elapsed 1s through the actual execKAddImpulse path to Chain1. It then measured integrated solver phase duration over 3 simulated seconds. Background Entry-level solver calls were excluded by checking the active level; the initial unfiltered measurements are not valid for this comparison.

| Render update schedule | Phase 0 steps / seconds | Phase 1 steps / seconds | Chain1 final Z |
|---|---:|---:|---:|
| 60 FPS | 180 / 2.700000 | 180 / 2.700000 | 4043.20996 |
| 720 FPS | 2160 / 2.700000 | 2160 / 2.700000 | 4055.34937 |
| mixed | 360 / 2.700000 | 360 / 2.700000 | 4044.37915 |

Initial Z was 5483.25000. Horizontal movement differed by less than 0.03 units. The 60 vs 720 fall distance differs by about 0.84%, consistent with different numerical integration steps; no lost solver time or per-render impulse duplication was demonstrated. Neither a fixed global world step nor a Karma patch is justified by this result. The native Engine IDB annotations were saved locally. This is not a full constraint/contact or gameplay parity test.

The audio playback test was aborted because a scratch stream appeared outside the temporary isolated sink; the original default output and sink state were restored. Only the static listener/update review is confirmed; audible timing remains unverified.

## Remaining narrow candidate

HeadLookManager.StoppingLooking.Tick and LockedOnPawn.Tick convert 65536*dt/3 to integer rotator cap. At 720 and 4000 FPS an actual StoppingLooking test converged from ±10000 in 0.463889 and 0.500000 seconds respectively. The 60/1000 trials were invalid (entered NotLooking before the diagnostic set LastHeadRot). Fix the diagnostic to set LastHeadRot before entering the state, repeat at 60/144/720/1000/4000 and mixed dt, check both states; classify as cosmetic before proposing any scoped patch. No production modification has been made for this candidate.

Local evidence: karma-filtered-60.txt, karma-filtered-720.txt, karma-filtered-0.txt and headlook-stock-retry.txt in the existing isolated FPS-audit workspace.

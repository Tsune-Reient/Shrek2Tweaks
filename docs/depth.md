# Reversed depth: how the z-fighting fix works

Code: `src/depth.hpp`, hooked in from `src/scale.hpp`. Test: `checkDepth` in `src/check_scale.cpp`. Status and evidence are in [FINDINGS.md](FINDINGS.md). Addresses are preferred addresses in the stock DLLs; search the IDA databases for `[Shrek2 depth]`.

## The problem

The GPU does not store distance. With near 1 and far 65536 it stores roughly `1 - 1/distance`, so distant surfaces crowd against 1:

| Distance | Stock depth | Reversed depth |
| ---: | ---: | ---: |
| 1 | 0 | 1 |
| 2 | 0.5 | 0.5 |
| 100 | 0.99 | 0.01 |
| 10,000 | 0.9999 | 0.0001 |
| 10,001 | 0.99990001 | 0.00009999 |

A 24-bit integer buffer has even steps of about 6e-8. The smallest gap it can resolve is about `distance² / 2^24`, or 6 units at 10,000. Closer surfaces round to the same value and the winner changes as the camera moves.

## Why reversed float

Floats have fine steps near 0 and coarse steps near 1. Reversing stores roughly `1/distance`, which puts distant surfaces where floats are finest. The gap at 10,000 units drops to about 0.001. Both parts are needed:

- Float without reversing leaves distant depth near 1, where a float is about as coarse as 24-bit integer.
- Reversing an integer buffer gains nothing, because its steps are the same size at both ends.

Raising the near plane was the alternative. It gains precision only in proportion and can clip close objects.

## How the cause was found

1. **Format.** `SetRes` in `D3DDrv.dll` selects `D16` (80), `D24S8` (75) or `D24X8` (77). The default is 77, set at `100168D9`. The game log confirms it: `Using depth-buffer format 77(32-bit)`.
2. **Planes.** `FCameraSceneNode::UpdateMatrices` in `Engine.dll` reads `NEAR_CLIPPING_PLANE` and `FAR_CLIPPING_PLANE`. `Core.dll` holds the values 1.0 (`101CBF78`) and 65536.0 (`101CBF7C`).
3. **Test.** Surfaces 0.25 units apart were drawn with that format and those planes, and many sorted wrongly.

This establishes a precision problem. It does not trace any particular flicker in the game to it.

## Why the hooks are enough

A game can supply its projection through `SetTransform`, or as unlabelled numbers in vertex shader constants. If it mixed both, reversing only the first would draw some objects with normal depth and others reversed.

`D3DDrv.dll` uses only the first. It has no calls to `SetVertexShaderConstant`, and its one `CreateVertexShader` call (`10026353`) passes no shader program, only a vertex layout. The renderer sets the projection at `10020C21`. The plugin can therefore change depth below the D3D8 wrapper:

```
game -> D3DDrv -> d3d8to9 -> plugin hooks -> Direct3D 9 (or DXVK) -> GPU
```

Engine keeps its original matrices and near/far values, which it also uses for culling and Deproject.

## What the hooks change

| Call | Change |
| --- | --- |
| CreateDevice, Reset | Request `D32F_LOCKABLE`, then `D24FS8`, then the game's own format. |
| SetTransform(PROJECTION) | Replace `z` with `w - z`. This must happen before rounding; flipping a stored value recovers nothing. |
| Clear | Clear depth to `1 - z`, so the farthest value is 0. |
| SetRenderState(ZFUNC) | Swap less and greater. |
| SetRenderState(DEPTHBIAS) | Apply as an offset in the projection. Constant bias on a float buffer can shrink with distance. |
| Surface GetDesc | Report the integer equivalent, `D24X8` or `D24S8`. d3d8to9 derives its ZBIAS scale from the format. |

These must change together. The render scale depth surface uses the same float format.

## Limits

- d3d8to9 is required. Direct3D 8 has no float depth format, and the plugin has no Direct3D 9 calls to hook without it.
- `D32F_LOCKABLE` has no stencil or MSAA. With `UseStencil=True` the plugin starts from `D24FS8`.
- Without either float format, the game's own format is reversed. That helps only if the driver stores it as float. DXVK does so on AMD, which has no 24-bit integer depth.
- DXVK offers `D24FS8` only on Intel and stores it as an integer. Expect little or no improvement there.
- Reversing on a true integer buffer has not been tested. It should match the original precision.
- Surfaces on exactly the same plane can still flicker.

`Shrek2Widescreen.log` has a `Depth buffer:` line: `reversed 32-bit float`, `reversed 24-bit float`, `reversed, game's format`, or `original`. Without the wrapper it reports `d3d8to9 is required` instead. To compare with the original, set `ReversedDepth=0` under `[Video]` in `System/Shrek2Widescreen.ini` and restart.

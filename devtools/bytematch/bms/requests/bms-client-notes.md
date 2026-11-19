# bms-client-r2 request notes

## bms-headers-r2: `bms-client-potterywheelpanel-layout.patch` (public/matsys_controls)

Retail `CPotteryWheelPanel` is 20 bytes larger than ours (0x4d8 vs 0x4c4); every `CMDLPanel`
and `CBaseModelPanel` member is +20 in retail (`ctorcmp.py` on the `CMDLPanel` constructor
0x7ce6c0 and setters 0x7cae50..0x7caf10, `LookAtMDL` 0x7cb070). Members up to `m_ClearColor`
(0x494) agree. Retail constructor 0x7d4660 (CS:GO Kisak-Strike 9cec48a
`public/matsys_controls/potterywheelpanel.h` / `vgui2/matsys_controls/potterywheelpanel.cpp`):

| retail | member |
|---|---|
| 0x494 | `m_ClearColor` (76, 88, 68, 255) |
| 0x498 | `m_GridColor` (255, 255, 255, 255), CS:GO |
| 0x49c | `m_vecCameraOffset` (100.0f at +0x49c) |
| 0x4a8..0x4c0 | manipulator pointers, `m_nCaptureMouseCode` (-1), `m_xoffset`, `m_yoffset` |
| 0x4c4 | bitfield byte: bit 0 `m_bHasLightProbe`, bit 1 `m_bParentMouseNotify` (cleared in the init list, `and 0xfd`; tested in the mouse handlers), bits 2-4 `m_bSetupRenderStateDelayed`, `m_bRender3DSupersampled`, `m_bInRender3dForRenderCapture` (cleared in the body, `and 0xe2`) |
| 0x4c8 | `m_pvRenderingWithFlashlightConfiguration` (NULL) |
| 0x4cc, 0x4d0 | two ints, no access in matsys_controls; named after CS:GO's `m_nRenderWidth`/`m_nRenderHeight`, which Black Mesa declares before `m_bUseParentBG` |
| 0x4d4, 0x4d5 | `m_bUseParentBG` registration byte and value (`GetVar_m_bUseParentBG` 0x7d5780 returns `this + 0x4d5`) |

`bms-client-ui-potterywheelpanel-ctor.patch` (bms-ui-r2, vgui2/matsys_controls) adds the CS:GO
constructor lines that retail has (the two colours, the bitfields, the pointer).

## bms-server-r2: `bms-client-shared-particleprop-create-matoffset.patch`

`particle_property.h` already declares CS:GO's five-argument `Create` (ccl-world-a's request), but
`particle_property.cpp` still defines the four-argument one, so client.so does not link. The patch
only adds the parameter; CS:GO 9cec48a passes it on to `AddControlPoint( ..., matOffset )` through
`Create( CParticleSystemDefinition *, ... )` and `CreatePrecached`.

## bms-server-r2: `bms-client-shared-gamemovement-checkstuck-cvar.patch`

The CS:GO `CGameMovement::CheckStuck` text (780bc97a) reads `cl_pred_checkstuck` on the client but
the declaration did not come along, so `gamemovement.cpp` does not compile for client.so. The patch
adds CS:GO's `static ConVar cl_pred_checkstuck( "cl_pred_checkstuck", "0", FCVAR_DEVELOPMENTONLY, ... )`
(Kisak-Strike 9cec48a `game/shared/gamemovement.cpp` line 3758; the string is in retail client.so)
and a `#line` so later line numbers stay put.

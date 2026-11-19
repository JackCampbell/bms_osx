# Requests from bms-ccl-world-b (Black Mesa client TUs, world-b list)

`devtools/bytematch/bms/ccl-world-b/overlay.sh` applies the patches still open (`-R` removes them).
Landed: `-client` (bms-client-r2 e9c152e8), `-headers` and `-ivrenderview` (bms-headers-r2 8c1b3b93,
7431dab3), the CS:GO camera/volume culler (bms-tier-r3 0f7991cd). Open: `-shared`, `-ivdebugoverlay`.

## bms-headers-r2: `ccl-world-b-ivdebugoverlay.patch`

| change | evidence |
|---|---|
| `NDEBUG_PERSIST_TILL_NEXT_SERVER` is `0.01023f` (CS:GO value; SDK and the 2018 leak have `0.0f`) | the float 0.01023 occurs 77 times in retail server_srv.so in 21 named functions, SDK ones included (`NavDrawLine`, `NavDrawTriangle`, `CEnvSoundscape::UpdateForPlayer`, `CFuncNavBlocker::DrawDebugTextOverlays`), and 16 times in client.so; three CSM debug functions in client slot 352 (3.9 KB) become exact with it |

## bms-ccl-world-a: `game/client/csm_parallel_split.h` (slot 331), notes only

This lane added CS:GO's `csm_parallel_split.h` next to `c_env_cascade_light.cpp` (slot 352 needs the
declarations). Black Mesa differences found from slot 352's code, please keep them when slot 331 lands:
`CCSMParallelSplit::Init( uint, uint, bool )` (called as `Init( 2, 4, false )` for the live and view-model
states and `Init( 2, 1, true )` for the new static state), and `SunLightState_t` is 0x30 bytes longer
(after `m_flZLerpEndDist`: five dwords, a bool, six dwords, a bool; `CFullCSMState`'s implicit
`operator=` at retail 0x5086a0 copies them member by member). Names there are placeholders.

## bms-client-r2: `ccl-world-b-client.patch`

| change | evidence |
|---|---|
| `C_BaseEntity`: slot 198 is `IsPlayer()`, slot 199 an unknown `return false` (`UnknownVirtual199`); our header had them swapped | retail `C_BasePlayer` overrides slot 198 with `return true` and keeps the base slot 199; `C_BaseEntity::GetPredictionOwner` and `C_TriggerPlayerMovement::StartTouch` call `IsPlayer` through `[vtable+0x318]` |
| `m_nUnknownFlags67c` is `m_spawnflags`, slot 236 `HasUnknownFlags67c` is `virtual bool HasSpawnFlags( int )` | `DT_BaseTrigger` receives `m_spawnflags` at 0x67c; trigger code calls slot 236 with `SF_TRIGGER_*` values |
| slots 176/180/181/218 are CS:GO's `GetPredictionOwner()`, `PredictionErrorShouldResetLatchedForAllPredictables()`, `PredictionIsPhysicallySimulated()`, `GetGroundVelocityToApply( Vector & )`; `GetPredictionOwner` gets the CS:GO body (retail 0x4c1af0: `IsPlayer`, owner entity, `GetBaseAnimating`/`IsViewModel`/`GetOwner`) | `C_BaseToggle` (CS:GO `c_basetoggle.cpp`, exact) overrides exactly these slots; with new virtuals instead, its vtable was 4 slots too long |
| `C_BasePlayer::PredictedServerTime()` (CS:GO formula on `m_flLastNetworkTimeStamp`/`m_nLastNetworkTickBase`), declarations of `DisableButtons`/`EnableButtons`/`ForceButtons`/`UnforceButtons` | retail 0x4e3620 (called by `C_BaseToggle::PhysicsSimulate`); button helpers at 0x274330..0x274390 (baseplayer_shared TU) |
| `VPhysicsShadowDataChanged()` in `physics.cpp`/`physics.h` (CS:GO text plus Black Mesa's `CollisionRulesChanged()` after `VPhysicsInitStatic()`; needs `FSOLID_NOT_MOVEABLE` from the headers patch) | called by `C_FuncBrush::OnDataChanged` and `C_FuncMoveLinear::OnDataChanged` (retail 0x6b0b90 in physics.o) |
| `UTIL_ClearTrace()` in `cdll_util.cpp`/`.h` (CS:GO text) | retail 0x4680e0 in cdll_util.o, used by `TouchTriggerPlayerMovement` |
| client VPC: add `$SRCDIR\game\shared\func_movelinear_shared.cpp` after `func_ladder.cpp` (link slot 110) | retail 0x2ed9d0 is `CFuncMoveLinear::SetupFluidController`; bms-cb-world's shared file compiles exact for the client with this lane's `c_func_movelinear.h` |

## bms-server-r2: `ccl-world-b-shared.patch`

| change | evidence |
|---|---|
| move `CBasePlayer::DisableButtons/EnableButtons/ForceButtons/UnforceButtons` from `server/player.cpp` to the end of `shared/baseplayer_shared.cpp` | server manifest puts them in `game/shared/baseplayer_shared.cpp` (srv 0x2b4100..); the client has them too (0x274330..) |
| `triggers_shared.h`: CS:GO's `SF_TRIGGER_MOVE_AUTODISABLE/AUTO_DUCK/AUTO_WALK` plus Black Mesa's 0x2000 (disables `IN_JUMP`) and 0x4000 (disables `IN_FORWARD|IN_BACK|IN_LEFT|IN_RIGHT`), named `SF_TRIGGER_DISABLE_JUMP/_MOVEMENT` here | `C_TriggerPlayerMovement::StartTouch/EndTouch` (retail 0x5a2f70/0x5a3080) |
| `baseviewmodel_shared.h`: CS:GO's `ToBaseViewModel()` | used by `C_BaseEntity::GetPredictionOwner` |

## bms-headers-r2: `ccl-world-b-headers.patch`

| change | evidence |
|---|---|
| `Ray_t::Init( start, end, mins, maxs )` sets `m_pWorldAxisTransform` before `m_IsSwept` (CS:GO order) | `TouchTriggerPlayerMovement` (retail 0x5a3a30) becomes exact; probably helps every inlined box-ray init |
| `FSOLID_TRIGGER_TOUCH_PLAYER` 0x400, `FSOLID_NOT_MOVEABLE` 0x800, `FSOLID_MAX_BITS` 12 (CS:GO `const.h`) | server SendTable sends `m_usSolidFlags` with 12 bits (datatables `collisionproperty.cpp`); client `VPhysicsShadowDataChanged` (0x6b0b90) tests 0x800 |
| `ClientClass::m_pMapClassname` (CS:GO), zeroed in the constructor | every client static initializer with a ClientClass stores 0 at +0x18; three of this lane's initializers became exact |

## bms-headers-r2 + bms-engine-r3: `ccl-world-b-ivrenderview.patch`

| change | evidence |
|---|---|
| `IVRenderView` gets CS:GO's `TopViewNoBackfaceCulling( bool )`, `TopViewNoVisCheck( bool )` after `DrawTopView`, and `SetTopViewVolumeCuller( const CVolumeCuller * )` after `TopViewBounds` (CS:GO's PS3/indices-info slots are not there) | retail engine.so `CVRenderView` vtable (layouts lane, engine.lnx.map names): `DrawWorldLists` 13, three unnamed slots 14–16, `TopViewBounds` 17, unnamed 18, `DrawLights` 19 ... `ViewDrawFade` 27 (ours 24); client `CEP1IntroEffect::Render`/`CEP2StunEffect::Render` call `render->ViewDrawFade` at +0x6c and become exact. The engine's `CVRenderView` needs the three implementations (retail 0x54b300, 0x54b330, 0x54b3c0) or it stays abstract. |

## bms-tier-r3 (+ bms-headers-r2): CS:GO mathlib camera / volume culler (no patch yet)

Black Mesa's cascaded shadow maps (client link slot 352, 69 KB, `C_CascadeLight`,
`CCascadeLightManager`) are CS:GO's `c_env_cascade_light.cpp` + `csm_parallel_split.cpp` (slot 331,
bms-ccl-world-a). Retail client.so contains CS:GO's mathlib camera code
(`ComputeViewMatrix( matrix3x4_t *, const Camera_t & )` 0x823c00, `ComputeProjectionMatrix` 0x824160),
so the client project needs CS:GO's `public/mathlib/camera.h`, `volumeculler.h`, `aabb.h`
(+ `mathlib/camera.cpp`, `volumeculler.cpp`) and what they pull in: `fourplanes_t` SSE helpers in
`ssemath.h`, `X_AXIS/Y_AXIS/Z_AXIS`, the `schema` annotation macro, `IsPlatformOSX()`, `VertexColor_t`.
Source: kisak-strike 9cec48a (`git show 9cec48a:public/mathlib/camera.h`). The lane's CS:GO port of the
two client files is parked in /Volumes/Storage/sco/bms-survey/ccl-world-b-scratch/csm-wip/.

## Whole-client effect of the overlays (bms-client-r2, please read)

Full client build of this branch with all patches (variant w1, `fnmatch_client.py`, result
`/Volumes/Expansion/mac-ports/blackmesa-work/ccl-world-b/res/w1.json`) against bms-client-r2's r6:
331 functions gained, 3 lost. Two losses (`CGameMovement::CategorizeGroundSurface`,
`C_BaseEntity::DestroyAllDataObjects`) also differ without the patches (merged branches). The third,
`C_BaseEntity::GetToolRecordingState` (1088 bytes), is exact without the client patch and loses its
inlined VPROF `ExitScope` with it: adding `GetPredictionOwner`'s body (itself exact, 200 bytes, retail
0x4c1af0 between `ShouldInterpolate` and `ResetLatched`) shifts GCC's unit-wide inline budget, so
something else in retail's c_baseentity.cpp still differs from ours. `cdll_client_int.cpp` does not
compile after integration 1 (`IBaseClientDLL::Connect` returns int in public/cdll_int.h), unrelated
to these patches.

## Session 4 requests

- `ccl-world-b-viewsetup.patch` (bms-headers-r2): CS:GO 9cec48a `public/view_shared.h`'s inline
  `CViewSetup::ComputeViewMatrices` (and `#include "mathlib/camera.h"`). Retail client.so inlines it into
  `CCascadeLightManager::CFullCSMState::Update` (0x4ff980: aspect fallback, `ComputeViewMatrix` with or
  without the custom matrix, custom/ortho/off-centre/perspective projection, `MatrixMultiply`); with the
  patch that function is byte-exact.
- `ccl-world-b-cullmode.patch` (bms-headers-r2): CS:GO's `MATERIAL_CULLMODE_NONE` (2). The CSM
  `RenderViews` (0x504c60) calls `CullMode( 2 )` before each cascade.
- `ccl-world-b-viewrender-csm.patch` (bms-client-r2): retail `CViewRender` vtable slot 33 (0x708640) sits
  between `UpdateShadowDepthTexture` (32) and `GetReplayScreenshotSystem` (34; `FreezeFrame` is 35, ours has
  34/35 swapped). The CSM code calls it as `( rt, depth, const CViewSetup &, 5 x bool, bool )`; the body
  stores the six bools on the depth view at +0x9a0..+0x9a5. Declared as `UpdateCSMShadowDepthTexture`; the
  `viewrender.cpp` body in the patch is a placeholder that forwards to `UpdateShadowDepthTexture`.
  Landed in bms-client-r2 (78ffcb35).

## Session 5: bms-ccl-npc-weapons, `ccl-world-b-npc-weapons-codelights.patch`

`newrenderer.h` now types the fields npc-weapons asked for (offsets checked against retail with
compile-time asserts; `newLightPoint_t::Reset` 0x532d50 and `newLightSpot_t::Reset` 0x533000 are byte-exact
with these types):

- `newLightPoint_t` +0x8 `Vector m_vecOrigin` (the old `m_vecOrigin` at +0x18 is now `m_vecUnknown18`);
  `newLightShadowFace_t` +0x20 `QAngle m_angAngles`, +0x2c `Vector m_vecOrigin`, +0x4c `Vector4D
  m_vecUnknown4c` (retail initialises each through its own sub-object pointer, i.e. an inlined `Init()`).
- `newLightSpot_t` is fully typed (origin, range, colour, `m_flMaxDist`, direction, outer/inner angle in
  radians, `m_flUnknown4c`, `m_nUnknown60`, `m_Face`, cookie, quality level, `m_bDrawnThisFrame`).
- `newCodeLight_Point_t` / `newCodeLight_Spot_t` (from retail `Reset` 0x68ea80 / 0x68e670): `float
  m_flDieTime` (-1 after reset), two `newCodeLightFade_t { bool; float; float -FLT_MIN; float FLT_MAX }`,
  seven ints, `int m_nLightStyle` (+0x7bc / +0x4b0), `m_nPoolIndex`.
- Unchanged names: `m_nUnknown34[2]`, `m_flMaxDist`, `m_flRange`, `m_vecColor`, `m_bFaceEnabled`, `m_Faces`.

The placeholder members `m_nUnknown08`, `m_nParams`, `m_Unknown77c` and `m_Unknown470` are gone, so
`game/client/bms/bms_codelights.h` (bms-ccl-npc-weapons) needs the patch: its accessors return the typed
members instead of casting. Checked: applies to bms-ccl-npc-weapons fd8a8cf2 and compiles against this
header; the light TUs' numbers were not re-measured here. `CodeLightSetOrigin` and
`CodeLightEnableShadows` keep their byte-offset face addressing (the induction-variable note), and
`NewRendererUnknownd7f48` is untouched.

## Session 10: bms-headers-r2 (+ render lane for stdshaders): `ccl-world-b-godraystate.patch`

**Session 14:** the header half landed (bms-headers-r2 d05fd332, merged via bms-client-r2 135b02ee). The
patch now holds only the five stdshader hunks for **bms-render-r2** (`grmask`, `grfinal`, `grblur`,
`grdisk`, `fpsindicator`): they still read the old `m_nData*`/`m_flData0`/`m_bData0` names, which the
landed header no longer has, so those TUs don't compile against it without the patch.

`GPU_GodRayState_t` (`public/materialsystem/imaterialsystem.h`) has the right size (0x128) but types the
matrices, colours and most floats as `int` arrays. `CNewPostProcess::Render` (client 0x672c90, slot 545)
stores floats and `VMatrix`es into it at `CNewPostProcess`+0x33c, so with `int` fields GCC would emit
float-to-int conversions. The patch retypes the fields without moving anything (offsets asserted):

| offset | field | evidence (retail `Render`) |
|---:|---|---|
| 0x00 | `float m_flDepth` | 1.0 for directional rays, projected z/w (or FLT_MAX) for point rays; grmask reads it |
| 0x1c | `int m_nSampleCount` | `np_gr_quality_sample_count`; grblur's `NUM_SAMPLES_COUNT_COMBO` |
| 0x20 | `bool m_bWorldSpace` | point rays' `m_bEnableWorldSpace`; grfinal's `WORLDSPACE` combo |
| 0x24, 0x64 | `VMatrix m_matWorldSpace`, `m_matWorldToProjection` | disk placement (`SetupMatrixOrgAngles` * `Scale`) and the view's world-to-projection; grdisk uploads both as 8 VS constants |
| 0xa4 | `float m_flData1` (name kept) | 1.0 before each pass (-1 in the constructor); grblur |
| 0xa8..0xc4 | density, weight, decay, exposure, screen x/y, radius, aspect | `np_gr_*` ConVars or the rays' fields |
| 0xc8..0xf4 | ray colour, dist factor, inner colour, inner radius, outer colour, outer width | the FPS indicator reuses inner colour + radius as RGBA (fpsindicator.cpp) |
| 0xf8..0x124 | `m_flEllipse[8]`, disk alphas, tone-map flags as floats | point rays +0x54..+0x81 |

The five god-ray/FPS stdshaders only rename their field accesses (no code change: same offsets and types
as before).

## Session 10: bms-client-r2, `CViewRender` member at 0x6cc (no patch)

`CNewPostProcess::Render` stores a bool at `view`+0x6cc every frame (crossbow scope post-process drawn:
local player's active Black Mesa weapon `Has3DScope() && InIronsights()`, player+0x17e4 false,
`!g_pGameRules->IsMultiplayer()`, `InIronsightsScopePostprocess()`). Other readers/writers: 0x2afd38,
0x2b0540, 0x2b0b3d.., 0x509d5f, 0x5a74b7... Our `CViewRender` ends before 0x6cc; until it has the member,
`newpostprocess.cpp` writes `*( (bool *)pView + 0x6cc )` (same code).

## Session 14-15: bms-client-r2, `ccl-world-b-input-steaminit.patch` (retail `CInput` layout, Steam Input)

`game/client/bms/init_0533_in_gyro_look_pitch_sensitivity.cpp` (slot 533, Black Mesa's rewrite of TF2's
`in_steamcontroller.cpp`) needs:

- `CInput` declarations: `InitializeSteamControllerGameActionSets()` (retail 0x660b20) and the two look helpers
  `SteamControllerJoystickLook` (0x660110) / `SteamControllerGyroLook` (0x6606d0), both
  `( float frametime, QAngle &viewangles, CUserCmd *cmd )` (cdecl, called from `SteamControllerMove`).
- Retail `CInput` is 0x120 bytes; ours is 0xf4. Retail `CInput::CInput` (0x65b9c0) and `GetUserCmd` (0x657040,
  reads `m_pCommands` at 0xf4) show TF2's order: `int m_nControllerType[MAX_JOYSTICKS+MAX_STEAM_CONTROLLERS]` at
  0xc4, `m_PreferredGameActionSet` 0xe8, `m_GameActionSetFlags` 0xec, `m_bSteamControllerGameActionsInitialized`
  0xf0, then `m_pCommands` 0xf4, `m_pVerifiedCommands` 0xf8, `m_pCameraThirdData` 0xfc, `m_hSelectedWeapon` 0x100
  (ctor stores -1), `m_EntityGroundContact` 0x104, and two Black Mesa members: a bool at 0x118 that `Init_All`
  (0x65d82e) sets from `CommandLine()->FindParm( "-inputdebug" )`, and an int at 0x11c, the `Con_NPrintf` line
  counter (`MouseMove` 0x65f9e9 and the Steam Input functions print debug lines with it). The patch names them
  `m_bInputDebug` / `m_nInputDebugLine`; `in_main.cpp`'s ctor and `Init_All` should set them as retail does.
  With the old order, our 0xe8..0xf0 only matched by accident (the 0x24 bytes of `m_pCommands`..`m_EntityGroundContact`
  have the same size as `m_nControllerType`), so every `in_main.cpp` function that touches `m_pCommands` or
  later members reads the wrong offsets.
- `ILoadingDisc::SetPausedVisible( bool, float flExpireTime = -1.0f )`: retail passes two arguments both in
  `VGui_PreRender` (0x6d8478) and in `SteamControllerMove` (`(true, -1.0f)` after "pause"). The patch only
  changes the signature (`vgui_loadingdiscpanel.cpp` ignores the time); retail's `CLoadingDisc` body wasn't checked.

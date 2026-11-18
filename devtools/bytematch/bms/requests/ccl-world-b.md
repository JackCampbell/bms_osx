# Requests from bms-ccl-world-b (Black Mesa client TUs, world-b list)

Apply all three to reproduce the lane's numbers: `devtools/bytematch/bms/ccl-world-b/overlay.sh`
(`git apply` of the patches below; `overlay.sh -R` removes them).

## bms-client-r2: `ccl-world-b-client.patch`

| change | evidence |
|---|---|
| `C_BaseEntity`: slot 198 is `IsPlayer()`, slot 199 an unknown `return false` (`UnknownVirtual199`); our header had them swapped | retail `C_BasePlayer` overrides slot 198 with `return true` and keeps the base slot 199; `C_BaseEntity::GetPredictionOwner` and `C_TriggerPlayerMovement::StartTouch` call `IsPlayer` through `[vtable+0x318]` |
| `m_nUnknownFlags67c` is `m_spawnflags`, slot 236 `HasUnknownFlags67c` is `virtual bool HasSpawnFlags( int )` | `DT_BaseTrigger` receives `m_spawnflags` at 0x67c; trigger code calls slot 236 with `SF_TRIGGER_*` values |
| slots 176/180/181/218 are CS:GO's `GetPredictionOwner()`, `PredictionErrorShouldResetLatchedForAllPredictables()`, `PredictionIsPhysicallySimulated()`, `GetGroundVelocityToApply( Vector & )`; `GetPredictionOwner` gets the CS:GO body (retail 0x4c1af0: `IsPlayer`, owner entity, `GetBaseAnimating`/`IsViewModel`/`GetOwner`) | `C_BaseToggle` (CS:GO `c_basetoggle.cpp`, exact) overrides exactly these slots; with new virtuals instead, its vtable was 4 slots too long |
| `C_BasePlayer::PredictedServerTime()` (CS:GO formula on `m_flLastNetworkTimeStamp`/`m_nLastNetworkTickBase`), declarations of `DisableButtons`/`EnableButtons`/`ForceButtons`/`UnforceButtons` | retail 0x4e3620 (called by `C_BaseToggle::PhysicsSimulate`); button helpers at 0x274330..0x274390 (baseplayer_shared TU) |
| `VPhysicsShadowDataChanged()` in `physics.cpp`/`physics.h` (CS:GO text) | called by `C_FuncBrush::OnDataChanged` and `C_FuncMoveLinear::OnDataChanged` (retail 0x6b0b90 in physics.o) |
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
| `ClientClass::m_pMapClassname` (CS:GO), zeroed in the constructor | every client static initializer with a ClientClass stores 0 at +0x18; three of this lane's initializers became exact |

## bms-headers-r2 + bms-engine-r3: `ccl-world-b-ivrenderview.patch`

| change | evidence |
|---|---|
| `IVRenderView` gets CS:GO's `TopViewNoBackfaceCulling( bool )`, `TopViewNoVisCheck( bool )` after `DrawTopView`, and `SetTopViewVolumeCuller( const CVolumeCuller * )` after `TopViewBounds` (CS:GO's PS3/indices-info slots are not there) | retail engine.so `CVRenderView` vtable (layouts lane, engine.lnx.map names): `DrawWorldLists` 13, three unnamed slots 14–16, `TopViewBounds` 17, unnamed 18, `DrawLights` 19 ... `ViewDrawFade` 27 (ours 24); client `CEP1IntroEffect::Render`/`CEP2StunEffect::Render` call `render->ViewDrawFade` at +0x6c and become exact. The engine's `CVRenderView` needs the three implementations (retail 0x54b300, 0x54b330, 0x54b3c0) or it stays abstract. |

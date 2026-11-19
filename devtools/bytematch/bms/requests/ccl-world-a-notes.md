# Requests from bms-ccl-world-a

## bms-client-r2: `C_FuncTrackTrain` into `c_func_tracktrain.h`

Retail `C_BMS_FuncTrackTrain` (client link 217, `game/client/bms/c_func_bm_tracktrain.cpp`)
derives from `C_FuncTrackTrain`: its destructor inlines `~C_FuncTrackTrain` (stores the
`C_FuncTrackTrain` vtable at 0xbb1648) and retail's `C_FuncTrackTrain` vtable slot 207
(`IsBaseTrain`) points at the COMDAT copy emitted in TU 217 (0x3be9f0). So Black Mesa declares
the class in a header. Ours declares it inside `c_func_tracktrain.cpp`; until a
`c_func_tracktrain.h` exists, TU 217 carries an identical copy of the declaration. Please move
the declaration into `game/client/c_func_tracktrain.h`; I will then include it.

## bms-client-r2: `C_BaseEntity::HasUnknownFlags67c` is `HasSpawnFlags`

`C_BMS_FuncTrackTrain` overrides slot 236 with `return ( m_spawnflags & nFlags ) != 0;` on its
own networked `m_spawnflags` (DT_BMS_FuncTrackTrain, +0x6a4), so the base virtual is
`HasSpawnFlags( int )` and `m_nUnknownFlags67c` is `m_spawnflags`. TU 217 overrides the
placeholder name for now.

## Patches (`ccl-world-a-*.patch` next to this file)

| patch | owner | content |
|---|---|---|
| `ccl-world-a-clientclass-mapclassname.patch` | bms-headers-r2 | CS:GO `ClientClass::m_pMapClassname`, zeroed in the constructor: every retail client-class initializer stores 0 at `ClientClass + 0x18` |
| `ccl-world-a-link-entity-mapclassname.patch` | bms-server-r2 | client `LINK_ENTITY_TO_CLASS` sets `__g_<class>ClientClass.m_pMapClassname` after `GetClassMap().Add` (retail TU 211 initializer); CS:GO's `LINK_ENTITY_TO_CLASS_CLIENTONLY` for client-only entities without a ClientClass |
| `ccl-world-a-particleprop-create-matoffset.patch` | bms-server-r2 | CS:GO `CParticleProperty::Create( name, attach, point, offset, matrix3x4_t *vecOffsetMatrix = NULL )`: retail call sites push five arguments; `particle_property.cpp` needs the matching definition (CS:GO 9cec48a) |

## bms-client-r2: `C_PhysicsProp::m_bAwake` is at 0xa02 (ours 0xa01)

DT_PhysicsProp receives `m_bAwake` at +0xa02; ours compiles it at +0xa01, and the first members
of the derived `C_PropPhysicsPsychokinesis` and `C_Prop_Flare` are at +0xa04 in retail (ours
+0xa03 through tail padding). One byte is missing before `m_bAwake` (in `C_BreakableProp` or
`C_PhysicsProp`); `ccl-world-a-physicsprop-awake-offset.patch` inserts a placeholder `bool` so the
lane can measure. With it, TU 268 goes from 14 to 18 of 22 functions.

## bms-client-r2: client `FClassnameIs` uses `NamesMatch`

The PsychokinesisCharge proxy (TU 268) inlines CS:GO's `NamesMatch` (pointer-equality shortcut,
ASCII case folding, trailing `*`) where it tests the bound entity's classname, with the NULL
check inside. TU 268 carries a local `FORCEINLINE NamesMatch( const char *, const char * )` for now.

## bms-client-r2: drop `hl2\hl_prediction.cpp` from `client_bms.vpc`

Retail has no `hl_prediction.cpp` TU (manifest-client); link slot 203
(`bms\init_0203_VClientPrediction002.cpp`, exact) defines `CBlackMesaPrediction`, the
`VClientPrediction002` interface, `g_pMoveData` (a `CBlackMesaMoveData`) and `prediction`.
Keeping `hl_prediction.cpp` duplicates those globals at link time.

## bms-client-r2: `CBaseClientRenderTargets` has five texture references

Retail `CBlackMesaRenderTargets` (TU 204) destroys nine `CTextureReference`s (+0x4 to +0x24) and
its own members start at +0x18, so the base has five (ours four).
`ccl-world-a-baseclientrendertargets-fifth.patch` appends a placeholder `m_UnknownTexture14`;
the real member and its position in the base are not identified yet.

## Owner of TU 206 (HUD post-process, `cl_depth_max`): names used by TU 204

TU 204 calls the post-process singleton accessor 0x3abe10 and its methods 0x3abeb0 (takes the
`IMaterialSystem *`) and 0x3abf10. TU 204 declares them as `GetBMSPostProcess()`,
`CBMSPostProcess::InitRenderTargets( IMaterialSystem * )` and
`CBMSPostProcess::ShutdownRenderTargets()`; please tell me the real names when TU 206 is written.

## bms-client-r2: `C_BaseEntity` vtable slots 80, 146/147 and 150

`ccl-world-a-baseentity-vtable-80-146-150.patch`. Evidence from retail `C_BotAI` (TU 207) and
its base `C_NextBotCombatCharacter`:

- Slot 146 is `OnNewModel`: `C_NextBotCombatCharacter`'s slot 146 is 0x4d4f30 (named
  `C_BaseFlex::OnNewModel`), and `C_BotAI`'s slot-146 override calls it non-virtually and returns the
  `CStudioHdr *`. Slot 147 (inherited 0x4c0490) is an empty `void` function. So the current
  `UnknownVirtual146` body (`InvalidatePhysicsRecursive( 0x30 ); return 0;`) is
  `C_BaseEntity::OnNewModel`, and the empty unknown sits at 147.
- Slot 150 is `GetInterpolationAmount( int flags )`, made virtual: the base slot is 0x4c0e40 (named
  `C_BaseEntity::GetInterpolationAmount`) and `C_BotAI` overrides it with
  `return BaseClass::GetInterpolationAmount( flags ) + 0.1f;`.
- Slot 80 takes a `bool`: `C_BotAI`'s override stores `gpGlobals->curtime` when the argument is true.

## bms-client-r2: `C_BaseAnimating::GetGroundSpeed()`

`ccl-world-a-baseanimating-getgroundspeed.patch` adds the server's accessor
(`return m_flGroundSpeed;`); TU 207 reads +0x760 from a derived class, and the member is private.

## bms-cb-ai-r3: client layout of `CBotAIAnimationLayer`

`ccl-world-a-botai-animlayer-client.patch`. On the client the layer is 0x2c bytes (TU 207 indexes
`m_clientAnimatedOverlay` with stride 0x2c): vtable (embedded network vars), `m_pOwner` +4, a float
+8 (set to 0 in `Bind`), `m_iLayer` +0xc, the four networked vars +0x10..+0x1c (DT_BotAIAnimationLayer
offsets), then client-only fields +0x20 (set to -1 in `Bind`), +0x24 (0) and +0x28 (bool, false).
Client methods used by TU 207: constructor 0x29de00 (sets only the vtable), `Bind` 0x29de20,
`Update( C_AnimationLayer * )` 0x29e120 and a debug printer 0x29df90 that takes the layer and a
`Con_NPrintf` line and returns the next line (declared as `DrawDebugInfo`). Those live in client
link slot 42 (`bms\init_0042_DT_BotAIAnimationLayer.cpp`, the client build of
`game/shared/bms/BotAIAnimationLayer.cpp`). Names of the client-only fields are guesses.

## bms-client-r2 / TU 548: `C_NextBot.cpp` stays the SDK file

Link slot 207 (`bms\c_BotAI.cpp`, renamed from `init_0207_CBotAI.cpp`) is Crowbar's `C_BotAI`
(derives from `C_NextBotCombatCharacter`, defines `nb_stop` and `nb_debug_anim`). TU 207 calls
`TheClientNextBots()`, `C_NextBotManager::SetupInFrustumData()` and
`C_NextBotCombatCharacter::UpdateClientSideAnimation()` in link slot 548, so the SDK
`NextBot\C_NextBot.cpp` belongs at 548. `GetActivityFlags( Activity )` (0x29da70) is declared
locally in TU 207 until a shared header has it.

## bms-ccl-world-b (link slot 546, `gb_flashlight_*`): deferred light manager used by TU 267

TU 267 (`bms\c_prop_hev_charger.cpp`) uses a global light manager object (GOT import, 0xce4fe0)
with methods 0x67ff70 (update a light, called after setting its fields), 0x680360 then 0x67ff30
(remove, then free). Light fields used: +4 bool, +8 origin, +0x14 radius, +0x24 linear color,
+0x30 intensity, +0x34 float (1.0), +0x38 int (1), six 0xac-byte faces from +0x70 whose first
member is an origin copy, +0x7bc int (5). TU 267 declares placeholders `CDeferredLight` /
`CDeferredLightManager g_DeferredLightManager` (`UpdateLight`, `RemoveLight`, `FreeLight`); please
publish the real header and I will switch to it.

## bms-headers-r2: Black Mesa's `IVEfx` has no `CL_AllocDlight` / `CL_AllocElight`

`ccl-world-a-iefx-bms-order.patch`. Retail engine.so `CVEfx` vtable (0xaae9f8, names from the
engine map): `Draw_DecalIndexFromName`, `DecalShoot`, `DecalColorShoot`, `PlayerDecalShoot`,
`CL_GetActiveDLights`, `Draw_DecalNameFromIndex`, `GetElightByKey`, then `CVEfx`'s destructors.
Client TU 238 (`CDlightManager::PreRender`) calls `effects` slot 4 with a `dlight_t *[MAX_DLIGHTS]`
and is exact with this order. The patch keeps `CL_AllocDlight`/`CL_AllocElight` at the end so SDK
callers still compile; Black Mesa's own client code does not call them (it uses deferred lights).
The engine owner should drop them from `CVEfx` as well.

## bms-ccl-npc-weapons (link 210): typed local-player accessor 0x3ae8e0

0x3ae8e0 (29 bytes) returns `C_BasePlayer::GetLocalPlayer()`; TU 238 calls it before touching
lights. TU 238 declares it as `C_BasePlayer *GetLocalBlackMesaPlayer()`; please tell me its real
name. `CDlightManager::LevelInitPreEntity` (0x3d8100) is TU 238's although the manifest gives it to
link 237.

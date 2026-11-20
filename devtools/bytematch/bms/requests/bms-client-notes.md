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

## bms-ccl-world-a-r2: `enginemixer` (done in bms-client-r2)

`cdll_client_int.cpp` defines `IEngineMixerClient *enginemixer = NULL;` right after `enginesound`
(retail .bss: `enginesound` 0xc745b8, `enginemixer` 0xc745b4, then `random`, `sharedgamerules`,
`enginetrace`, `gameuifuncs`, `gameeventmanager` 0xc745a0, one slot per definition in reverse
order) and connects `"IEngineMixerClient001"` between the `enginesound` and `filesystem` connects
with the same `return false` on failure (retail 0x4615f0; the string is 0x45e4 after
`IEngineSoundClient003`, matching the two `leal` offsets). The class is only forward-declared
there (`class IEngineMixerClient`), so TU 240 keeps its local declaration and its own `extern`.
`cdll_client_int.h` is in the client PCH, so I did not add the extern there.

## bms-ccl-world-b: retail `IInput` / `CInput` vtable (done in bms-client-r2)

`iinput.h` / `input.h` now follow retail's 51-slot `CInput` vtable (0xbda340), aligned against our
objects with `client/vtalign.py CInput`. Retail is the TF2 SDK (`source-sdk-2013` 0759e2e8)
Steam Controller interface without the joystick API:

- removed: `ControllerCommands`, `Joystick_Advanced`, `Joystick_SetSampleTime`, the four
  `Joystick_Get*`, `EnableJoystickMode`;
- `CAM_SetCameraThirdData` / `CAM_CameraThirdThink` are slots 32/33 (right after `CAM_InterceptingMouse`);
- 37 `SetPreferredGameActionSet( GameActionSet_t )` 0x6613c0, 38 `GetPreferredGameActionSet()`
  0x661410, 39 `SetGameActionSetFlags( GameActionSetFlags_t )` 0x661420 (TF2 names; bodies are
  TF2's `in_steamcontroller.cpp`), 40-42 `AddIKGroundContactInfo`, `LevelInit`, `ClearInputButton`,
  43 `IsSteamControllerActive()` 0x661440;
- `CInput`'s own virtuals: 44 `CAM_CapYaw`, 45 `CAM_CapPitch`, 46 `AdjustYaw`, 47 `ApplyMouse`,
  48 `MouseMove`, 49 `JoyStickAdjustYaw`, 50 `SteamControllerMove( float, CUserCmd * )` 0x660c70;
- members after `m_EntityGroundContact` (our `CInput` ends at 0xe8): `m_PreferredGameActionSet`
  +0xe8, `m_GameActionSetFlags` +0xec, `m_bSteamControllerGameActionsInitialized` +0xf0 (tested by
  `IsSteamControllerActive`). The rest up to your +0x118 debug flag / +0x11c debug line is yours
  to declare (add them after `m_bSteamControllerGameActionsInitialized` in `input.h` in your
  overlay, or send me a patch).
- Retail callers: `CInput::ControllerMove` calls slot 50 where SDK calls `JoyStickMove`;
  `CHLClient::IN_SetSampleTime` only calls slot 13; `IN_Joystick_Advanced_f` is empty.

The five Steam Input methods have weak stand-ins in `client_link_standins.cpp` until your TU 533
defines them.

## bms-ccl-shared: shared TUs at their client link slots (`bms-client-ccl-shared-vpc-slots.patch`)

Measured in bms-client-r2 before the lane split; the lines are yours, so I keep this as a local
overlay and don't commit it. All 65 Crowbar `game/shared/bms` slots (24-97) were empty stubs.
Slot evidence: `manifest-client` suggested paths, plus `server_bms.vpc`'s alphabetical order, which
matches the client link order and places the init-only slots (1 function, 123 B):
28 `bms_gib_manager_shared` (its functions were folded into 27 by the segmentation),
41 `BotAIActivityFlags` (`GetActivityFlags` 0x29da70), 59 `bms_grstatebase`, 62 `bms_warmupstate`
(stub `init_0062_DT_BM_GameRulesStateWarmup`), 66-68 `bm_params_manager/player/weapons`,
81 `bms_weapon_parser`; slot 24 `bm_playeranimstate` had no stub. Not placed: 32-35 (probably
`bms_shared_utils`, `bms_usermessages`, `bm_damage`; four slots for three files) and 71.

The patch swaps the 45 files that compile with `CLIENT_DLL` (bms-client-r2 at r16 plus the ccl
overlays). The other 24 stay stubs; first errors:

| file | error |
|---|---|
| bm_mp_coop_gamerules, bm_mp_gamerules, bms_roundstate, te_bullet | server-only includes (`coop/director.h`, `bms_player.h`, `bms_mp_statistics.h`, `basetempentity.h`) |
| bms_intermissionstate, bms_warmupstate | `DT_*` SendTable macros, `C_BM_MP_GameRules` lacks `ChangeLevel`/`FreezeAllPlayers`/`EndMultiplayerGame` |
| bm_params_manager | `IVEngineClient::GetWorkshop` missing |
| bms_weapon_base, _ironsights, _melee, weapon_crossbow and the other 13 weapon_*.cpp | `C_BlackMesaPlayer` members (`IsZooming`, `IsWeaponLowered`, `m_bIronSightsClassicZoom`, `ShowCrosshair`, `DoAnimationEvent`, `IsSprinting`, `GetBlackMesaViewModel`, ...), `C_BlackMesaViewModel` incomplete, `bits_CAP_WEAPON_RANGE_ATTACK1` |
| env_xbow_bolt_trail | server class / `SetTransmitState` / `UTIL_Remove` without `CLIENT_DLL` branches |

Undefined symbols these TUs would supply at the client link (integration 2's list): the
`CBlackMesaSharedGibManager` methods and typeinfo, `CBotAIAnimationLayer` + `DT_BotAIAnimationLayer`,
`CBlackMesaMoveData`, `GetActivityFlags`, `C_BM_MP_GameRules::GetCurrentState` + typeinfo,
`C_BlackMesaPlayer::GetArmorValue/GetTeamColor/GetLocalBlackMesaPlayer`, `UTIL_IsGroundLevel`.

## bms-server-r2: `bms-client-shared-mapclassname-create5.patch` (map classnames + 5-argument `Create`)

Integration 2 dropped the header halves of ccl-world-a's two requests (f8e4165c, dc464276), and
bms-server-r2 b67e8b94 merged that: `particle_property.cpp` defines the five-argument
`CParticleProperty::Create( ..., matrix3x4_t *matOffset )` while `particle_property.h` still declares
four arguments (client.so's particle_property.o cannot compile), and the client
`LINK_ENTITY_TO_CLASS` no longer stores `m_pMapClassname`. The patch is made against b67e8b94 and
restores both headers to the version bms-client-r2 builds with: CS:GO's
`matrix3x4_t *vecOffsetMatrix = NULL` last parameter, the client `LINK_ENTITY_TO_CLASS` storing
`#localName` into `__g_<class>ClientClass.m_pMapClassname` (through `LINK_ENTITY_CLIENTCLASS`, so
alias macros like `CBeam` expand), and a real `LINK_ENTITY_TO_CLASS_CLIENTONLY` without the store.
With it, every client.so TU of bms-client-r2 plus the four ccl branches compiles (r16 build);
client-only entities in game/client already use `LINK_ENTITY_TO_CLASS_CLIENTONLY`.
`ClientClass::m_pMapClassname` itself is in bms-headers-r2 and bms-xengine. bms-ccl-world-a-r2 and
bms-ccl-npc-weapons can drop their overlays once this lands.

## Session 5: `CViewRender` vtable (for bms-ccl-hud, bms-ccl-world-b, the symbols rerun)

bms-client-r2 now declares retail's 49-slot `CViewRender` vtable and size 0x748 (probe: `m_Frustum`
0x6d4, `m_pActiveRenderer` 0x734). Differences from `ccl-hud-viewrender-crowbar-virtuals.md`:

- Slot 32 is CS:GO's `UpdateShadowDepthTexture( rt, depth, view, bool bRenderWorldAndObjects = true,
  bool bRenderViewModels = false )`: retail 0x7083b0 reads both bools and stores them on the
  `CShadowDepthView` (+0x9a0/+0x9a1, view size 0x9a4). There is no separate 3-argument slot.
- Slot 44 (0x708c40) is a different function: it builds a `CDepthViewNew` (Windows RTTI name; size
  0x9a8, a `CShadowDepthView` subclass with 4000.0f at +0x9a4) and uses the strings
  "UpdateDepthTexture (%s)" / "depth textures rendered". Declared as
  `bool UpdateDepthTexture( rt, depth, view, bool bRenderWorldAndObjects, bool bRenderViewModels )`.
  **bms-ccl-hud:** a call written as the 5-argument `UpdateShadowDepthTexture( ..., true, false )` now
  binds to slot 32; call `UpdateDepthTexture` for slot 44.
- Slot 42 takes the view: retail `CViewRender::RenderView` calls it as `this->slot42( view )` right
  after `SafeRelease( pSkyView )`. Declared `virtual void ResetCrossbowScope( const CViewSetup &view )`
  (empty, view.cpp after `Render`); **bms-ccl-hud:** add the parameter to the override. The global it
  clears (0xdc985c) is `s_bCanAccessCurrentView` (retail `AllowCurrentViewAccess` 0x701af0 writes it).
- Slot 43 `RenderHudPostProcessing( const CViewSetup & )` is called right after
  `render->VGui_Paint( PAINT_INGAMEPANELS )`; slot 48 `UpdateCascadedShadows( const CViewSetup & )` is
  only called from Crowbar code (0x3a75e4, 0x3af7ad). Both protected/public as ccl-hud's override needs.
- Slot 34 keeps bms-ccl-world-b's name `UpdateDeferredShadowDepthTexture` (8 bools); retail builds a
  `CShadowDepthNextGenView` there, and slot 33 a `CShadowCSMDepthView` (RTTI names). Bodies are still
  placeholders forwarding to slot 32.
- The bool at 0x6cc is `m_bScopePostProcessActive` (cleared in the constructor; `ShouldDrawViewModel`
  returns `!m_bScopePostProcessActive`); **bms-ccl-world-b:** `CNewPostProcess::Render` can call
  `CViewRender::GetMainView()->SetScopePostProcessActive( b )` instead of the byte store.
- Symbols rerun: the client map's names for `CClientEntityList` slots 4-6 are shifted by one
  (0x46a980 is `GetClientNetworkable`, 0x46a9b0 `GetClientNetworkableArray`, 0x46a9d0
  `GetClientEntity`), and 0x7083b0 is the 5-argument `UpdateShadowDepthTexture`.

## Session 5: `CNewParticleEffect::CreatePrecached` (owner of `particles/` and `public/particles/`)

Retail's `CNewParticleEffect( CBaseEntity *pOwner, int nPrecacheIndex )` (0x6a1490) calls CS:GO's
`CParticleSystemMgr::FindPrecachedParticleSystem( int )` (0x8143f0, 98 bytes): two
`CUtlVector< ParticleSystemHandle_t >` lookups at +0x150 (server precache indices) and +0x164 (client
ones, index `~n` for negative `n`), then `m_pParticleSystemDictionary` (+0x8c) by handle; also
`PrecacheParticleSystem( int, const char * )` (0x817d00). Our particles library and header don't have
the lookup. The client half (`particles_new.h` `CreatePrecached`, the `int` constructor,
`Create` storing `pDebugName` as given; `ccl-world-a-particlesnew-createprecached.patch`) waits on it;
nobody owns `particles/` in COMMON's list, so this needs an owner.

**Landed in bms-client-r2 921d64b9** (the coordinator gave this lane the precache lookup): the manager
part (lookup vectors at +0x150/+0x164, `PrecacheParticleSystem( int, const char * )` replacing the
name-only overload, `FindParticleSystem( handle )`, `FindPrecachedParticleSystem`), the client
`PrecacheParticleSystem` returning the index, and world-a's `CreatePrecached` patch. All three
`CNewParticleEffect` constructors are byte-exact. **bms-ccl-world-a-r2:** merge 921d64b9 and drop the
overlay; `init_0243_Impact.cpp` compiles against it. **bms-tier-r3:** these four functions and the two
members are this lane's; the rest of `particles/` stays yours (921d64b9 also merges your fe2a355b).
Any other code calling `g_pParticleSystemMgr->PrecacheParticleSystem( name )` must now pass an index
(CS:GO: the string-table index, or `-1 - n` for client-only precaches).

## Session 6: headers-r2 4106fd07 client halves (landed ffb64786)

- **bms-headers-r2:** both client patches are applied. On the six touched TUs: +6 -1 named exact. The one
  loss is `SetClearColorToFogColor` (viewrender.o, retail 0x6ff170): it matched before the merge, and
  afterwards GCC calls the `CMatRenderContextPtr( materials )` constructor out of line instead of
  inlining `GetRenderContext` (vtable +0x19c) as retail does. viewrender.o is a large unit, so this is
  probably the inline budget reacting to header growth; worth a look if `CMatRenderContextPtr` changed.
- `CPrediction` (your README note): retail slot 17 reads +0x2c, which in CS:GO's layout is
  `m_nLastCommandAcknowledged`, so slot 17 is `GetLastAcknowledgedCommandNumber` and slot 18 (+0x10)
  is `GetIncomingPacketNumber`. The whole class is CS:GO's (lane-client.md "CPrediction is CS:GO's").

## Session 8: render groups, view ids, CClientEntityList layout

- **bms-server-r2:** `bms-client-shared-physicstouchtriggers.patch` landed in 74858c6e (merged here, bcb6c40d).
  Client baseentity_shared.o: `C_BaseEntity::PhysicsTouchTriggers` byte-exact at 0x26bd90 (unnamed in the r3
  map), 186 of 205 named exact unchanged, found 198 -> 199, no losses.
- **bms-ccl-world-a-r2 (TU 210):** the three functions your patch declared are now defined here.
  `BecomeRagdollOnClient( const SClientRagdollParams & )` is now *the* virtual (retail slot 265, 0x4b3c10); the
  no-argument version is gone, as in retail. `CreateRagdollCopy` is `( const SClientRagdollParams &, bool )`
  (retail 0x4b37f0; ours is a stand-in for now). `CopyRagdollAnimationLayers( pSource )` copies
  `m_SequenceTransitioner.m_animationQueue` (the vector at +0x6b8). `C_BasePlayer::TurnOffFlashlight()` clears
  `m_bFlashlightOn` and `g_NewRenderer.m_SpotLight1068.m_bActive` (retail 0x4e26b0).
- **bms-ccl-hud:** `ccl-hud-baseplayer-armorvalue.md` (e437e1c9) landed: `C_BasePlayer` has a public in-class
  `int GetArmorValue() const { return m_ArmorValue; }` (c_baseplayer.h, flashlight block; header line numbers
  unchanged). Replace `GetPlayerArmorValue()` in init_0290.cpp with `pPlayer->GetArmorValue()` on a
  `C_BasePlayer *`. `C_BlackMesaPlayer::GetArmorValue()` (non-virtual, out of line) still hides it on
  `C_BlackMesaPlayer *`, as you expected. c_baseplayer.cpp and bms/init_0290.cpp compile with it.
- **bms-headers-r2:** `bms-client-rendergroup-deferred-lights.patch` adds `RENDER_GROUP_DEFERRED_LIGHTS`
  after `RENDER_GROUP_OTHER` in `public/engine/IClientLeafSystem.h` (`RENDER_GROUP_COUNT` 14 -> 15).
  Evidence: retail `CClientRenderablesList::m_RenderGroupCounts` starts at +0xb4008 (ours +0xa8008; one
  more 4096 x 12-byte group), groups 0-12 sit at the same offsets in both, `CollateRenderablesInLeaf`
  (0x46ee1e) skips group 14 unless a ConVar is set, and Crowbar's `CRendering3dView::DrawDeferredLights`
  (0x7049b0, VPROF "CViewRender::DrawDeferredLights" / "DEFERRED_LIGHTS") draws group 14. Client-only
  enum (nothing outside game/client uses it). Retail name of the group is unknown. Measured on this
  lane's 1526dee8 sources (single TUs, PCH rebuilt, r3 map): viewrender.o 231 -> 232 named exact
  (`CRendering3dView::Setup`), clientleafsystem.o 192 -> 193 (`_GLOBAL__sub_I_clientleafsystem.cpp`, exact
  bytes 17,404 -> 17,969), studio_stats.o 102 unchanged; no losses. This lane's
  `CRendering3dView::DrawDeferredLights` (byte-exact at 0x7049b0) uses the new value and goes in after you
  merge it.
- **bms-headers-r2:** `headers-viewrender-context-params-client.patch` (ba48fc4a) landed in this lane
  (see the commit); drop the overlay after merging.
- Name map (client r3): 0x704650 is `CRendering3dView::DrawWorld( IMatRenderContext *, float )`, 0x704b10
  `DrawTranslucentWorldInLeaves( IMatRenderContext *, bool )`, 0x704cc0
  `DrawTranslucentWorldAndDetailPropsInLeaves( IMatRenderContext *, int, int, int, int &, LeafIndex_t *, bool )`
  (the map has the SDK signatures); 0x46b4b0 `CClientEntityList::SetDeferDeletion( bool )`, 0x46b550 its
  out-of-line flush helper (no callers), 0x46bc70 `AddToDeleteList`, 0x706960 `DrawingShadowDepthView()`,
  0x7049b0 `CRendering3dView::DrawDeferredLights()`.

## Session 7: CS:GO CPrediction bodies (client C_BaseEntity::PhysicsTouchTriggers request)

- **bms-server-r2:** `bms-client-shared-physicstouchtriggers.patch` adds CS:GO's client
  `C_BaseEntity::PhysicsTouchTriggers( const Vector * )` to `game/shared/baseentity_shared.cpp`
  (inside the existing `#ifdef CLIENT_DLL` block after `IsToolRecording`), without CS:GO's
  `FAST_TRIGGER_TOUCH` shortcut and with a literal `true` for the accurate-bbox argument. Retail
  0x26bd90 (301 bytes, between `IsToolRecording` and `FireBullets`) is byte-identical with it; the
  rest of baseentity_shared.o is unchanged (170/181 named exact before and after). The declaration
  is in this lane's `c_baseentity.h`; `CPrediction::PerformPrediction` calls it, so client.so needs
  the definition to link.
- **bms-ccl-shared:** `ccl-shared-te-bullet-client.patch` landed in 80564a54 unchanged; drop the overlay
  after merging. cliententitylist.o 126 -> 128 named exact. `AddToDeleteList` is instruction-identical to
  retail 0x46bc70 apart from member offsets (`CClientEntityList`'s tail layout differs from retail; this
  lane's follow-up). The client `FireWeaponBullets` body comes from your te_bullet.cpp.
- **bms-ccl-world-a-r2:** `ccl-world-a-player-client-r2.patch` (tree f7893d8c) landed unchanged in the
  commit after 4b378369; drop the overlay after merging. c_world.o 127 -> 128 named exact
  (`ClientWorldFactoryInit` now exact: sizeof C_World matches); c_baseanimating.o 429 and c_baseplayer.o 275
  unchanged. The patch only declares three functions; nothing defines them yet, so client.so won't link
  them until someone writes them (weak stand-ins in the meantime). Evidence for whoever does:
  - `C_BasePlayer::TurnOffFlashlight` (0x4e26b0) clears `m_bFlashlightOn` (+0x13b9) and a bool at +0x106c of a
    *global object* (GOT -0x434, 0xc28ff4), not our `s_pFlashlight` pointer. Retail `UpdateFlashlight`
    (0x4e21b0, 1207 B) sets/clears the same byte and calls 0x685960 on that object, so retail's flashlight is
    a global effect object; this lane would have to rework `UpdateFlashlight` with it.
  - `BecomeRagdollOnClient( const SClientRagdollParams & )` (0x4b3c10) is the SDK body calling
    `CreateRagdollCopy( params, true )`; retail `CreateRagdollCopy` (0x4b37f0, 1053 B) takes the params and a
    bool, copies `params.unknown10` into the ragdoll's `m_ModulationColors`, and is a Crowbar rework of ours.
  - 0x4b3640 is `m_AnimOverlay.CopyArray( pSource->... )`-shaped code on a `CUtlVector< C_AnimationLayer >` at
    +0x6b8 of `this`, which is inside retail's `C_BaseAnimating` (sizeof 0xa04); our `C_BaseAnimating` has no
    such vector there, so the member has to be found first.

## 2026-11-19 session 9

- **bms-ccl-shared (client half of `game/shared/bms/bms_ragdoll_manager.cpp`):** client code now calls
  `s_pBlackMesaRagdollManager` (`C_BaseAnimating::CreateRagdollCopy`, `C_ClientRagdoll::OnRestore`,
  `C_RagdollManager::OnDataChanged`, `FX_AffectRagdolls`), as retail does through the GOT slot at -0xcc
  (pointer at 0xc2b458; slots 3 `GetSimulatedRagdollCount`, 4 `ShouldSuppressRagdollCreation`, 5 `AddRagdoll`,
  7 `SetMaxRagdollCount`, all matching `IBlackMesaRagdollManager`). The file's client build is still empty
  (everything under `#ifndef CLIENT_DLL`), so client.so has `s_pBlackMesaRagdollManager` undefined until the
  client half is written. Retail client has it (`CBlackMesaRagdollManager::AddRagdoll` at client.so 0x296790 is
  the same code as server_srv's). Until then a weak stand-in in `client_link_standins.cpp` will do.
- **anyone constructing `C_ClientRagdoll` directly:** retail registers it as `client_ragdoll_legacy`
  (static initializer 0x210ed0) and its constructor sets that classname; `client_ragdoll` is
  `C_BlackMesaClientRagdoll`. `C_BaseAnimating::CreateClientRagdoll( bool bRestoring )` (vtable slot 264) is the
  factory retail's `CreateRagdollCopy` calls; subclasses that want a different ragdoll class override it.
- **`InitAsClientRagdoll`** now takes `Vector vecForce, int nForceBone` before `bFixedConstraints` (retail
  0x4a7fd0 passes them to `CreateRagdoll`). Only non-BMS game code (tf/cstrike/dod/hl2mp/...) called the old
  signature; no BMS TU does.
- **bms-ccl-world-a-r2:** `ccl-world-a-interpolatedvar-csgo.patch` (0efde0ef) landed unchanged in 0fce1be8;
  drop the overlay after merging. c_baseentity.o 563 -> 567, interpolatedvar.o 157 -> 160, c_baseanimating.o
  520 -> 528, c_baseplayer.o 391 -> 392.

## 2026-11-19 session 10

- **bms-server-r2 (`game/shared/collisionproperty.cpp`):** `bms-client-collisionproperty-client-extractbbox.patch`.
  `C_BaseAnimating::ExtractBbox( int, Vector &, Vector & )` now exists on the client (c_baseanimating.cpp, retail
  0x4a84f0, byte-exact), so the `#ifdef CLIENT_DLL` OBB fallback in `ComputeRotationExpandedSequenceBounds` can go.
  Retail (client 0x2de190 and server_srv 0x351f00 alike) also falls back when `!pAnim->GetModelPtr()` and takes
  the radius with CS:GO's `FloatMakePositive` (SSE `andps`/`maxss`; `fabs` goes through x87). With the patch the
  client function is byte-exact against 0x2de190 (unnamed in the map); the server body is the same text, so
  please measure collisionproperty.o on your side. Inside the function the server's lines move up by 3
  (only `ASSERT_COORD`s there, compiled out); the `#line 1103` after it keeps the rest.
- **bms-ccl-npc-weapons:** `ccl-npc-weapons-client-weapon-params-callers.patch` (9cd04729) landed except the
  `hl2/hud_weaponselection.cpp` hunk, which is your file now; this lane keeps it as a local overlay
  (`client/overlay-s10.patch`) until you commit it. Measured with server-r2 a076d377 merged: c_basecombatweapon.o
  119 -> 120 (DrawCrosshair), history_resource.o 149 -> 150 (AddToHistory), weapons_resource.o's four bodies
  found (unnamed in the map); the SDK helpers that only the old bodies used are gone from that object.
- **bms-server-r2:** the client half of `DT_Breakable` is in c_physbox.cpp, as in retail: `C_Breakable :
  C_BaseEntity` with an in-class `OnDataChanged` calling `VPhysicsShadowDataChanged( type == DATA_UPDATE_CREATED,
  this )` (0x53c2d0), table right after `DT_PhysBox`; c_physbox.o's static initializer is now exact (393 B).
- **symbols (wrong r3b labels):** client 0x4a84f0 is `C_BaseAnimating::ExtractBbox(int, Vector&, Vector&)` (map:
  `CMultiPlayerAnimState::RunGestureSlotAnimEventsToCompletion`); 0x2de110 `CCollisionProperty::ComputeOBBBounds`,
  0x2de190 `ComputeRotationExpandedSequenceBounds` (unnamed); 0x53be80 `_C_Breakable_CreateObject`, 0x53c0d0
  `ClientClassInit<DT_Breakable::ignored>`, 0x53c230/0x53c280 `C_Breakable` D2/D0 (unnamed); 0x679730/0x6797e0
  `CNewRenderer::EnableGBuffer`/`DisableGBuffer` (unnamed).
- **bms-ccl-world-b (`newrenderer.{h,cpp}`):** `bms-client-newrenderer-updatepercamera-viewid.patch`. Retail
  `CBaseWorldView::DrawSetup` (0x710d40, now written in viewrender.cpp) calls `UpdatePerCamera( this, view,
  bMainView, nViewID )` with the saved view id as a fourth argument (call at 0x711333), and calls
  `EnableGBuffer()`/`DisableGBuffer()` (0x679730/0x6797e0) from the G-buffer passes, so those two must be
  reachable from `CBaseWorldView` (the patch adds a friend on the existing `public:` line; making them public is
  equally fine). Your `UpdatePerCamera` body doesn't need to read the new argument for the call site to match.
  This lane carries the patch as a local overlay (`client/overlay-s10.patch`) until you take it.
- **symbols (r3b labels):** 0x710d40 `CBaseWorldView::DrawSetup(IMatRenderContext*, float, int, float, int)`;
  0x70afe0/0x70bcb0/0x70c950 are its G-buffer passes ("GBuffer_Slow", "GBuffer_DepthPepass",
  "GBuffer_FastPass"; this lane names them `CBaseWorldView::DrawGBufferSlowPass`, `DrawGBufferDepthPrepass`,
  `DrawGBufferFastPass`); 0x7057d0 `CRendering3dView::DrawTranslucentRenderablesGBuffer` (name ours); 0x7197b0
  `CViewSetup::ComputeViewMatrices` (byte-exact); 0x701780 takes six arguments
  `(IClientRenderable*, bool, bool, bool, bool*, bool*)` (map: three); 0x71af00 is
  `CUtlRBTree<CWorldListCache::Entry_t*,...>::RemoveAll` (map: `NextInorder`); `DrawOpaqueRenderables` (0x70a940)
  and `CViewRender::DrawViewModels` (0x707b20) each take two more bools than the map's names, and
  `DrawDeferredLights` (0x7049b0) three.
- **bms-ccl-npc-weapons (`ccl-npc-weapons-baseviewport-getpanels.patch`, 95e527ef):** landed in a different form.
  Retail `CBaseViewport` has CS:GO's containers: `CUtlDict<IViewPortPanel*,int> m_Panels` (+0x1a8, the 0x24 missing
  bytes; case-insensitive, `FindPanelByName` looks it up) and `CUtlVector<IViewPortPanel*> m_UnorderedPanels`
  (+0x1cc, count +0x1d8). `GetPanels()` is public and returns `m_UnorderedPanels`, so your call sites are
  unchanged; drop your header overlay (it returns `m_Panels`, now the dictionary). With your 95e527ef
  hl2_clientmode.cpp compiled on this tree, `ClientModeBlackMesaNormal::Update` reads +0x1cc/+0x1d8 like retail;
  189 of 235 instructions align, the rest is the first loop's structure and registers.
- **bms-engine-r3 (`engine-client-markentitiesastouching.patch`, 9f17422a):** landed after merging bms-headers-r2
  85df14dc; `CHLClient::MarkEntitiesAsTouching` is byte-exact at client 0x462500.
- **symbols (r3b label):** client 0x462500 is `CHLClient::MarkEntitiesAsTouching(IClientEntity*, IClientEntity*)`
  (map: `CHLClient::Unknown079`, our old stub's name).
- **bms-server-r2 (b6021dff note, `GetAimAngles`):** `C_BasePlayer` now declares `virtual void GetAimAngles(
  QAngle &angles )` (c_baseplayer.h). Take `bms-client-baseplayer-getaimangles-shared.patch` to drop the
  `#ifndef CLIENT_DLL` around `CBasePlayer::GetAimAngles` in baseplayer_shared.cpp (blank lines keep both builds'
  numbering). With it, client baseplayer_shared.o 161 -> 162 (`C_BasePlayer::GetAimAngles`, 98 B, byte-exact at
  0x2743b0), c_baseplayer.o 391 unchanged. Until you take it, client.so has the symbol undefined; this lane
  carries the patch as a local overlay. bms-server-r2 06079f93 took the collisionproperty request, so that overlay
  is gone here.
- **bms-ccl-world-b (paused; COMMON permits):** this lane committed its own `bms-client-newrenderer-updatepercamera-viewid.patch`
  in newrenderer.{h,cpp}: `UpdatePerCamera( ..., int nViewID )` (unused in the body) and `friend class CBaseWorldView;`
  on the `public:` line (no line moves). Your TUs before -> after (strict metric, .r3b): newrenderer.o 135/147,
  newpostprocess.o 124/140, c_env_cascade_light.o 281/298, c_newlights.o 267/289, init_0547 99/110, all unchanged
  (UpdatePerCamera keeps its 5,010 B; unnamed in the map both times).
- **symbols (r3b labels):** client 0x705b60 is `CRendering3dView::EnableWorldFog()` (VPROF "CViewRender::EnableWorldFog";
  both glass views call it); the map's `EnableWorldFog` at 0x6feab0 (1,342 B) is another fog helper it calls.
- **bms-ccl-npc-weapons (`ccl-npc-weapons-weapon-selection-getprevactivepos.patch`, a0a4182a):** landed unchanged
  (#line keeps the header's numbering). weapon_selection.o 128 -> 150 named exact, found 141 -> 165 (the slot
  shift fixed every later virtual call); hud_weaponselection.o 121 unchanged, found 144 -> 145. GetPrevActivePos
  itself (ours 370 B; retail's copy follows GetNextActivePos, 0x726ca0) differs the same way GetNextActivePos
  (650 B in retail) does: retail calls the weapon's slot/position through virtuals +0x650/+0x654, has extra
  `== 2` tests, and bounds iSlotPos against 4 (ours MAX_WEAPON_POSITIONS 5 compiles to `cmp 5`).

## 2026-11-19 session 11: string-constant diff over the client (by owner)

Tool: `client/strdiff_client.py --elsewhere --extra <int3 client objs> <obj dirs>` (retail strings a TU's
functions read that its object lacks; `--elsewhere` drops strings any other object carries, which removes most
manifest-boundary noise). Outputs: `/Volumes/Storage/sco/bms-survey/client-scratch/s11/strdiff-*.txt|json`.
Objects for other owners' TUs are integration 3's (merged 22:30 yesterday), so re-run it on your own objects
before acting; links >= 625 are static-library members and not listed.

- **bms-ccl-world-b (`newpostprocess.cpp`):** retail `CBaseWorldView::DrawExecute` (0x70d660, written here at
  42458fdc) calls the unwritten lens-flare loop 0x671630 (84 B: walks `m_Lensflares`, calls `C_Lensflare` method
  0x2bfbb0 with 0) right before each of its two `g_NewPostProcess.Render( *this, m_bUnknownFlags )` calls,
  guarded by `m_bUnknownFlags[9]`. It needs `C_Lensflare` (bms-ccl-shared's unwritten lensflare TU). When a public
  method exists (e.g. `void CNewPostProcess::RenderLensflares( const CViewSetup & )`), tell this lane and it adds
  the two calls; DrawExecute is 2,292 vs 2,356 B without them.
- **bms-ccl-shared:** `C_Lensflare` (above).
- **bms-ccl-npc-weapons (`hl2/hud_weaponselection.cpp`):** 68 strings: `CHudWeaponSelection`'s constructor
  `CPanelAnimationVar`s (BootingUp, BootUpSlot, Box*/Ammo* colours, Primary/SecondaryAmmo offsets and sizes,
  ImageWidth/Height/Gap, slotfont), and 0x4558d0 with `CHudWeaponPrimaryAmmo`/`CHudSecondaryPrimaryAmmo`,
  clipammo/reserveammo/bootingup and Clip/Reserve FG/BG colours.
- **bms-server-r2 (`game/shared`, client builds):** achievementmgr (achievement_reset/_reset_all commands),
  animation (`SelectWeightedSequence` weight warning, "Client SelectWeightedSequence" VPROF), baseentity_shared
  (VPhysicsUpdate out-of-bounds message, "Inserted %s with no model"), baseviewmodel_shared (cl_viewmodel_lag,
  `m_ModulationColors` recv props), collisionproperty (cl_show_bounds_errors + ComputeSurroundingBox bounds
  report), env_wind_shared (cl_tree_sway_dir), eventlist (22 AE_CL_*/AE_ZOMBIE_* registrations),
  func_ladder (sv_showladders), gamemovement (sv_slide_momentum_factor in Friction), GameStats (RAM fields,
  SteamControllerActive), movevars_shared (sv_falldamagescale, sv_accelerate_cap), multiplay_gamerules
  (mp_timelimit help text), physics_main_shared (BaseEntity.EnterWater_2/ExitWater_2), SoundEmitterSystem
  (killstreak announcer packs, ".ogg"), soundenvelope (".ogg"), teamplayroundbased_gamerules
  (mp_tournament_post_match_period, m_nRoundsPlayed/m_flCountdownTime), util_shared (DT_CountdownTimerCSGO,
  CTimeline/DT_Timeline). Some of these are in neighbouring TUs the manifest folded in (precache_register,
  ragdoll_shared helpers): check against your objects.
- **bms-build:** retail client.so has `common/imageutils.cpp` (`ImgUtl_*`, 0x23a980-0x23e1a0, ~14 KB after
  compiledcaptionswap) linked against libpng 1.5.2 and libjpeg. This lane can add the `$File` (no PCH) to
  client_bms.vpc once there's a libjpeg link stand-in next to libpng's in standins.sh; tell this lane.
- **symbols (r3b labels):** 0x7055b0 `CRendering3dView::DrawDelayedRefractRenderables()` (name ours, 541 B),
  0x71b090 `CUtlVector<CRendering3dView::DelayedRefract_t, CUtlMemoryFixedGrowable<...,256>>::InsertBefore(int,
  const T&)`; `CViewRender::DrawViewModels` (0x707b20) is `(const CViewSetup&, bool, bool)` and byte-exact.
- **bms-server-r2 (`game/shared/shareddefs.h`):** `bms-client-shareddefs-max-weapon-slots-5.patch`:
  `MAX_WEAPON_SLOTS` 5. Retail `CBaseHudWeaponSelection::GetNextActivePos`/`GetPrevActivePos` (0x726a10/0x726ca0)
  return NULL for `iSlot > 4`, and retail hl2/hud_weaponselection's slot loops compare with 5 (no 6 anywhere in
  it). With it both functions are byte-exact (bms-client-r2 4cb10b37); hud_weaponselection.o is unchanged.
  Please check server users (the BMS client excludes weapon_parse.cpp, whose `g_bUsedWeaponSlots` is sized by it).
- **bms-ccl-npc-weapons (paused):** the weapon-selection position helpers your a0a4182a note described are done
  in weapon_selection.cpp; the accessors (`GetSlot_controller`/`GetPosition_controller`) were already in
  basecombatweapon_shared.h, so no header overlay was needed.

## Session 12 (bms-client-r2)

- **bms-headers-r2 (`common/imageutils.cpp`):** `bms-client-imageutils-readpngdata-size.patch`: `ReadPNGData` bounds the
  read by `pBuf->Size()` (retail client.so and GameUI.so both compare with `CUtlMemory::m_nAllocationCount`,
  `[eax+4]`). With it all 36 imageutils functions in client.so are byte-exact (client_bms.vpc compiles the file from
  e5aedd05). GameUI should gain `ReadPNGData` too.
- **integration (int3):** `game_client__client_linux32_bms.log` stopped at `bm_playeranimstate.cpp`:
  `C_AnimationLayer` has no `SetCycle`/`SetSequence`/`SetWeight`. They are in `game/client/animationlayer.h` on
  bms-client-r2 (lines 34-36); take this lane's header when merging.
- **bms-cb-world-r2 (`public/CharacterFile.cpp`):** the string diff credits `CCharacter` strings ("Invalid Player",
  "mp_scientist_hev", "Default Player", "_combobox_id") at 0x371970-0x371d80 to bone_setup; they're CharacterFile's,
  which the client builds without the PCH. Check the client object of CharacterFile against them.
- **bms-ccl-hud / init_0197 owner:** `OnCaptionLanguageChanged( IConVar *, bool )` is now defined in
  hud_closecaption.cpp (ab5b579c), as the declaration in init_0197_WorkshopImporter001.cpp expects.
- **libjpeg:** no standins.sh entry was needed: plan.py maps `libjpeg.a` to the tree's `utils/jpeglib` project (IJG
  8b, 16-May-2010, retail's version), already built for engine.so and GameUI.so; client_bms.vpc links it from e5aedd05.

## 2026-11-19 session 13

- **bms-ccl-shared (`game/shared/bms/lensflare.cpp`):** `bms-client-lensflare-header.patch` moves `LensflareData_t`
  and `C_Lensflare` unchanged into a new `game/client/bms/c_lensflare.h` (included in the file's `CLIENT_DLL` include
  block, absorbed by the existing `#line 15`; `#line 1006` where the class was). lensflare.o's code, relocations and
  data are identical before and after (only debug info changes); strict 194/206, found 238 either way.
  `CNewPostProcess::DrawLensflares( const CViewSetup & )` (retail 0x671630, 84 B, newpostprocess.cpp) calls
  `C_Lensflare::DrawLensflare( 0 )` directly, so it can't be written until the class is in a header. This lane's half
  waits in `client/lensflare-loop.patch` (byte-exact with the request applied); tell this lane when the header lands.
- **bms-server-r2 (`game/shared/gamerules.cpp`):** `bms-client-gamerules-sk-autoaim-mode-server-only.patch` moves
  `sk_autoaim_mode` into the file's `#ifndef CLIENT_DLL` block (server order and line count unchanged). Retail's client
  constructs `sk_autoaim_mode` only in hud_autoaim's initializer (0x223afb); its gamerules initializer (0x1fdf50) builds
  `g_Language` alone. hud_autoaim.cpp defines it from 8c731fc5, so **client.so needs this request to link** (duplicate
  symbol otherwise). With it the client gamerules.o initializer is byte-exact (224 -> 225).
- **bms-headers-r2 + bms-engine-r3 (`IVRenderView::BuildWorldLists`):** in BMS its `bShadowDepth` parameter is an int
  mode: retail `CDepthViewNew::Draw` (0x7105d0) passes 2 through `CRendering3dView::BuildWorldRenderLists`, which
  forwards the whole dword (0x70dfa0 +0x119). With `int` in both declarations (and this lane's BuildWorldRenderLists),
  CDepthViewNew::Draw is byte-exact (1,894 B, one immediate off today). Check the engine's implementation for the
  other values.
- **symbols:** 0x6da530 is `CNetGraphPanel::OnFontChanged()` (30 B wrapper; map: `CNPC_Furniture::UpdateBoneFollowerState`)
  and 0x6da410 its `.part` body; 0x710000 is `CShadowDepthNextGenView::Draw_Fast()` (map: `CBaseWorldView::SSAO_DepthPass`;
  no caller or vtable slot in retail); 0x6db030 `CNetGraphPanel::DrawServerType(int, int)`, 0x6e0d30
  `CNetGraphPanel::DrawSvFrameRate(vrect_t, svframerate_t*, int, int, int)`, 0x671630 `CNewPostProcess::DrawLensflares(CViewSetup const&)`,
  0x708930 `CViewRender::UpdateDeferredShadowDepthTexture(ITexture*, ITexture*, CViewSetup const&, bool x8)`,
  0x708c40 `CViewRender::UpdateDepthTexture`; 0x7083b0/0x708c40 take two trailing bools.
- **symbols:** 0x4c1fb0 is `C_BaseEntity::Teleport(Vector const*, QAngle const*, Vector const*)` (map: `UnknownVirtual215`, taken from our old stub); byte-exact from this lane's dae9c836.

## Session 14 (6f9e7482)

- Symbols lane: C_BaseEntity's vtable slots 206-208 are IsCombatItem, IsBaseTrain, IsDetonator (bms-ccl-shared's slot 208
  request, landed in 6f9e7482); the client map still labels one of them `C_BaseEntity::UnknownVirtual206`.
  Also: 0x4a3800 is `C_BaseAnimating::GetBaseMap`, 0x4a3820 `DataMapInit<C_BaseAnimating>`, 0x4a3900/0x4a3a50/0x4a3a90/0x4a3b30
  `C_BaseAnimating::Start/SetMdlDetailFxTransform/Copy/ClearMdlDetailFx`, 0x6fdf70 `BuildEngineDrawWorldListFlags` (viewrender,
  static, regparm), 0x6b0110 `CCollisionEvent::FindOrAddPenetrateEvent` (physics) (all unnamed in .r3b).
- bms-server-r2 (game/shared/shareddefs.h): retail's client tests dissolve types 5 and 6 where the SDK tests
  ENTITY_DISSOLVE_CORE (3), and type 6 is the gluon dissolve. If the server's retail values agree, the shared enum could gain them;
  c_entitydissolve.cpp uses local constants until then.

## Session 15

- **symbols (client map, .r3c):** 0x544f00 `C_PlayerResource::GetAccountID(int)`, 0x544f50 `C_PlayerResource::IsValid(int)`;
  0x707f50 `CViewRender::DrawViewModels(CViewSetup const&, bool)` (the VPROF'd outer pass that RenderView calls) and 0x707b20
  `CViewRender::DrawViewModels(CViewSetup const&, bool, bool)` (map gives 0x707b20 the 2-argument name);
  0x6feab0 is the static regparm `GetFogColor(fogparams_t*, float*)` (map: `CRendering3dView::EnableWorldFog`), 0x6fe3d0
  `GetFogEnable`, 0x6fd970 `GetFogStart`, 0x6fdaa0 `GetFogEnd`, 0x6fe4a0 `GetFogMaxDensity` (all static in viewrender.cpp);
  CCascadeLightManager 0x505790/0x505830 `Begin/EndReflectionView`, 0x5058d0/0x505970 `Begin/EndRefractionView`,
  0x500d40/0x500de0 `Begin/EndViewModelRendering`; C_PointCamera's eight new virtuals (slots 241-248) 0x545df0
  `ShouldRenderSkybox`, 0x545280 `GetRenderTarget`, 0x5454c0 `PreRender`, 0x5451c0 `PostRender`, 0x5451d0 `ShouldRenderScene`,
  0x545e00 `GetViewProjectionMatrix`, 0x5452d0 `ShouldRenderThisFrame`, 0x5452a0 `MarkRendered`, and 0x545ab0
  `PointCameraScreenToWorldDir(vrect_t const&, C_PointCamera*)` (names are this lane's; retail has no callers of the last).
- **bms-ccl-hud (`init_0309_cl_debug_mortar_screen.cpp`):** `C_PointCamera` now declares the eight virtuals itself
  (`c_point_camera.h`), so the file's `C_BMS_PointCamera` stand-in can go; `GetViewProjectionMatrix()` keeps its name and
  slot. Measured with the new header: the object's code and section sizes are identical (136 / 146 found, strict .r3c).
- **bms-ccl-world-b (`newrenderer.h`):** retail viewrender keeps `NRPerfStats_t`'s constructor out of line (COMDAT at
  0x719ec0, called from DrawSetup's static `s_Stats( "MainSetup" )` guard), so the "MainSetup" literal is referenced there;
  the `FORCEINLINE` from 8c05bcba inlines it in viewrender too. Not changed here.
- **bms-tier-r3 (`public/tier1/UtlSortVector.h`):** retail's c_baseentity.o has three `CUtlSortVector` functions
  (0x4d1580, 0x4d21f0, 0x4d23c0) that read "Assertion Failed: !m_bNeedsSort" and the header's path, so retail's
  `CUtlSortVector` keeps a live check where ours doesn't.
- **symbols:** 0x70dfa0 is now `CRendering3dView::BuildWorldRenderLists(bool, int, bool, int, float*)` (`_ZN16CRendering3dView21BuildWorldRenderListsEbibiPf`;
  the map has the old bool mangling `...EbibbPf`); byte-exact from 2026-11-19 11:30 (bms-client-r2, after bms-headers-r2's int `BuildWorldLists`).

## Session 16

- **symbols (client.so map labels, all byte-exact in this lane's objects from 2026-11-19 12:00):**
  - flashlighteffect (0x5bd440-0x5c1a30, ed5de624): 0x5be450 is `CFlashlightEffect::UpdateLightTopDown(Vector const&, Vector const&, Vector const&, Vector const&)`
    (map: `UpdateLightNew`); 0x5bf0f0 is `CFlashlightEffect::ComputeLightPosAndOrientation(Vector const&, Vector const&, Vector const&, Vector const&, Vector&, Quaternion&, bool)`
    (map: `C_BaseCombatCharacter::FireWeaponBullets`); 0x5c0cb0 is `CFlashlightEffect::LightOff()` (map: `LightOffNew`); 0x5bdfc0 is
    `CFlashlightEffect::CFlashlightEffect(int, char const*, float, float, float)` (C1/C2; map has the `(int)` mangling). Unnamed today:
    0x5bd970 `~CFlashlightEffect` (D2/D1), 0x5bdab0 `~CHeadlightEffect` (D2/D1), 0x5bdbf0 / 0x5bdd30 their D0s, 0x5bde70
    `FlashlightEffectManager(int)`, 0x5be170 `SetMuzzleFlashEnabled(bool, float)`, 0x5bf030 `UpdateFlashlightTexture(char const*)`,
    0x5c06e0 `UpdateDefaultFlashlightState(FlashlightState_t&, Vector const&, Vector const&, Vector const&, Vector const&, bool, bool)`,
    0x5c0de0 `UpdateLight(int, Vector const&, Vector const&, Vector const&, Vector const&, float, float, float, bool, char const*)`,
    0x5c1390 `UpdateLight(int, Vector const&, Vector const&, Vector const&, Vector const&, float, bool, ITexture*, Vector const&, bool)`.
  - 0x48a610 is `CClientShadowMgr::SetShadowsForceBlobs(bool)` (name ours; vtable slot after SetShadowsDisabled), not
    `r_newflashlightCallback_f` (retail has no r_newflashlight).
  - 0x6c7cc0 is `GetCameraPointCamTexture()` (rendertexture.cpp, creates `_rt_CameraPointCam`; name ours), not
    `CViewRender::PerformScreenSpaceEffects`.
  - 0x7067e0 is `CSkyboxView::Setup(CViewSetup const&, int*, SkyboxVisibility_t*, ITexture*)` (Black Mesa's 4-argument form;
    `_ZN11CSkyboxView5SetupERK10CViewSetupPiP18SkyboxVisibility_tP8ITexture`).
  - 0x705de0 is `CRendering3dView::EnableGBuffer()` (name ours; sets the view's Black Mesa G-buffer flags).
- **bms-ccl-world-b (newrenderer.cpp):** `CTraceFilterSkipPlayerAndViewModelNew::ShouldHitEntity` (0x68e5e0, 136 B) misses the same
  way as this lane's CS:GO copy in flashlighteffect (137 B, retail returns false straight after the view-model test); separate
  early returns didn't fix it here.
- **bms-ccl-world-b (newrenderer.h, 79a88ac9, under the paused-owner exception):** `NRPerfStats_t`'s constructor is plain in-class
  inline again; numbers for slots 352/379/545/546/547 are in the commit message (net +4 named, +4 found in world-b's TUs).

## Session 19 (int4 client link blockers)

- **bms-ccl-shared (`game/shared/bms/BotAIAnimationLayer.cpp`):** `bms-client-ccl-shared-botai-ctor.patch`.
  Int4 undefined symbol `CBotAIAnimationLayer::CBotAIAnimationLayer()` (called by `C_BotAI::ResizeClientAnimatedOverlay`,
  retail `0x3accb0`, call at `0x3acd76` -> `0x29de00`). Retail `0x29de00` (27 B, unnamed in `.r3c` map, between
  `ClientClassInit<DT_BotAIAnimationLayer::ignored>` and `CBotAIAnimationLayer::Bind` in TU 42) is the client
  constructor setting `vptr` for `DECLARE_EMBEDDED_NETWORKVAR()`. `BotAIAnimationLayer.cpp` only defined it under
  `#ifndef CLIENT_DLL`. Measured on the client build (strict `.r3c`, i386 FAST=1): `nm -C` defines
  `T CBotAIAnimationLayer::CBotAIAnimationLayer()` (C1/C2, 27 B), BotAIAnimationLayer.o 102/112 named exact unchanged,
  found 113 -> 117 (+C1, +C2, +both `NetworkStateChanged` virtuals, all byte-exact in retail).
- **bms-ccl-shared (`game/client/client_bms.vpc`, shared weapon lines):** `bms-client-ccl-shared-vpc-headcrab.patch`.
  Int4 undefined symbol `DrawHeadcrabBlur(int, int, int, int)` (called by `CViewRender::RenderView`, retail `0x714870`,
  call at `0x715016` -> `0x2d1e10` right between `DoPostScreenSpaceEffects` and `DrawViewModels`). Retail `0x2d1e10`
  (851 B, unnamed in `.r3c` map) lives in `game/shared/bms/weapon_headcrab.cpp` (TU 89) and is already written there
  by `bms-ccl-npc-weapons` (`nm -C`: `T DrawHeadcrabBlur(int, int, int, int)`, byte-exact in retail; weapon_headcrab.o
  247/257 named exact, 276 found). `client_bms.vpc` lines 147-148 still build the empty stubs `init_0089_CWeapon_Headcrab.cpp`
  and `init_0090_CWeapon_HiveHand.cpp` instead of `$SRCDIR\game\shared\bms\weapon_headcrab.cpp` and `weapon_hivehand.cpp`
  (both compile cleanly on the client; weapon_hivehand.o 239/250 named exact, 263 found).
- **symbols (client `.r3c` map):** 0x2d1e10 is `DrawHeadcrabBlur(int, int, int, int)` (851 B, TU 89 `weapon_headcrab.cpp`);
  0x29de00 is `CBotAIAnimationLayer::CBotAIAnimationLayer()` (27 B, C1/C2, TU 42 `BotAIAnimationLayer.cpp`);
  0x709f70 is `CRendering3dView::DrawTranslucentRenderables(bool)` (`_ZN16CRendering3dView26DrawTranslucentRenderablesEb`,
  single `bInSkybox` parameter; map currently has the two-bool `...Ebb` SDK signature).

## Session 20 (client `.r3d` map labels & discoveries)

- **symbols (client `.r3d` map, all verified byte-exact in this lane's objects from 2026-11-20):**
  - `0x4677a0` (930 B): `_Z23UTIL_ReplaceKeyBindingsPKwiPwi15GameActionSet_t` (5-arg Steam Controller overload; `.r3d` has 4-arg `_Z23UTIL_ReplaceKeyBindingsPKwiPwi`; `s20w4/cdll_util.o` passes strict here as `unnamed+F`).
  - `0x45fea0` (376 B): `_ZL19reset_network_cvarsRK8CCommand` (unnamed in `.r3d`; `s20w5/cdll_bounded_cvars.o` passes strict here as `unnamed+F`).
  - `0x5c7870` (238 B): `_Z25ArmorEnergyImpactCallbackRK11CEffectData` (`.r3d` mislabels `FX_AirboatGunImpact`; `s20w8/fx_blood.o` passes strict here as `unnamed+F` and unblocks `_GLOBAL__sub_I_fx_blood.cpp` 314 B).
  - `0x50ef20` (195 B): `_ZN13C_EntityFlameC1Ev` / `_ZN13C_EntityFlameC2Ev` (`.r3d` mislabels `0x4eca50`, which is actually `C_DynamicLight::C_DynamicLight()` 101 B; `s20w7b/c_fire_smoke.o` passes strict at `0x50ef20` as `+F`). Also `_C_EntityFlame_CreateObject` (246 B, `c_fire_smoke.o`, `+F`) sits in `c_fire_smoke.o`'s range, while `0x4ec700` (157 B, currently labelled `_C_EntityFlame_CreateObject`) is `_C_DynamicLight_CreateObject`.
  - `0x5d9390` (862 B): `ShellEject50CallFunTimeCallback` in `fx_shelleject.cpp` (`.r3d` mislabels `CMultiPlayerAnimState::DebugShowAnimState`; reads `"models/props_marines/50cal_shell.mdl"`).
  - `0x496300` (169 B, session 19): `CColorCorrectionMgr::SetColorCorrectionExclusive(ClientCCHandle_t__, bool)`; `0x39b290` (110 B, session 19): `CBaseClientRenderTargets::CreateCameraPointCamTexture(IMaterialSystem*, int)`.

## Session 21 (client `.r3d` map labels & cross-lane notes)

- **symbols (client `.r3d` map, all verified byte-exact in this lane's objects from 2026-11-20):**
  - `0x6a0ea0` (84 B): `_ZN18CNewParticleEffect20RemoveParticleEffectEi` (unnamed in `.r3d`; `particles_new.o` passes strict as `unnamed+F`).
  - `0x53b950` (252 B) vs `0x53adc0` (1,400 B): `0x53b950` is `_ZN16C_ParticleSystem11ClientThinkEv`, and `0x53adc0` (labelled `ClientThink` in `.r3d`) is `_ZN16C_ParticleSystem11StartEffectEv` (`c_particle_system.o` passes strict on both).
  - `0x631820` (1,767 B): `_ZN16CHudCloseCaption24ReverseRightAlignedLinesEP17CCloseCaptionItem` (unnamed in `.r3d`; `hud_closecaption.o` passes strict as `unnamed+F`).
  - `0x64b6c0` (363 B): 6-bool `_ZN11CPDumpPanel19PredictionDumpColorEbbbbbbRiS0_S0_S0_`; `0x64b9d0` (729 B): `_ZN11CPDumpPanel15DumpComparisionEPKcS1_S1_bbbbS1_` (`.r3d` labels `UTIL_PlayerByCommandArg`); `0x64cbe0` (172 B): `CUtlSortVector<CPDumpPanel::DumpInfo,...>::InsertNoSort` (`.r3d` labels `DumpComparision`); `0x64cc90` (157 B): `CompareHelper` (`hud_pdump.o` passes strict on all four).
  - `0x56f630` (1,189 B): `C_SoundscapeSystem::AddLoopingSound(..., float)`; `0x570020` (479 B): `C_SoundscapeSystem::AddLoopingAmbient(..., float)`; plus `GetSoundscapeFadeRate` (133 B) and `ProcessSoundscapeFadetime` (87 B) (`c_soundscape.o` passes strict on all four as `unnamed+F`).
  - `0x651970..0x651c00`: `CHudVoiceStatus::GetVar_*` addresses shifted by Crowbar's `CPanelAnimationVar` order (`voice_icon_*` before `avatar_*`, no `avatar_xpos`/`avatar_ypos`; `hud_voicestatus.o` passes strict on all as `named_diff+F`).
  - `0x63ecb0` vs `0x63f160`: `CHudHintKeyDisplay` C2 (`0x63ecb0`, 1,192 B) and `CHudHintDisplay` C2 (`0x63f160`, 1,208 B) are swapped in `.r3d` (`hud_hintdisplay.o` passes strict on both as `named_diff+F`).
  - `0x5e3d50` (311 B): `CModelPanel::OnCommand(const char*)`; plus `CModelPanel::SetBodyGroup` (313 B) and `CModelPanel::SetSkin` (31 B) (`basemodelpanel.o` passes strict as `unnamed+F`).
  - `c_prop_scalable.o`: `RecvProxy_ScaleX`/`Y`/`Z` (49 B x 3) pass strict as `unnamed+F`.
  - `0x55d4c0` (821 B): `_ZN13C_SceneEntity9LoadSceneEPKc` (`.r3d` has shorter size; `c_sceneentity.o` passes strict as `named_diff+F`), plus `OnResetClientTime` (5 B) and `GetHWMorphSceneFileName.part.18` (331 B) as `unnamed+F`.
  - `0x6b44a0` (133 B): `_Z13FindBoneIndexP10CStudioHdrPKc` (unnamed in `.r3d`; `physpropclientside.o` passes strict as `unnamed+F`); `0x6b29b0` (2,125 B): static `BreakModelCreateRagdoll` (`.isra` helper, 434/438 insns identical).
  - `baseviewport.o`: `CBaseViewport::IsAnyPanelVisibleExceptScores()` (172 B) and `CBaseViewport::IsPanelVisible(const char*)` (45 B) pass strict as `unnamed+F`.
  - `0x587830` (717 B): `_Z24DispatchEffectToCallbackPKcRK11CEffectData` (unnamed in `.r3d`; `c_te_effect_dispatch.o` passes strict as `unnamed+F`).
  - `0x4662f0` (107 B): `_Z28UpdateLocalPlayerVisionFlagsv` (`.r3d` labels `GetLocalPlayerVisionFilterFlags`; `cdll_util.o` passes strict on both `UpdateLocalPlayerVisionFlags` 107 B `unnamed+F` and `GetLocalPlayerVisionFilterFlags` 40 B `named_diff+F`).
- **bms-ccl-npc-weapons (`game/client/hl2/hl2_clientmode.cpp`):** `devtools/bytematch/bms/requests/bms-client-ccl-npc-weapons-viewmodel-fov.patch` — retail drops `v_viewmodel_fov` from `view.cpp` (weak standin kept in `client_link_standins.cpp` until `hl2_clientmode.cpp` switches to `viewmodel_fov`).
- **bms-server-r2 (`game/shared/particle_property.{h,cpp}`):** `c_particle_system.cpp` `ParticleEffectCallback` entity branch needs CS:GO `CParticleProperty::CreatePrecached(int, ParticleAttachment_t, ...)` / `Create(CParticleSystemDefinition*, ...)` to finish its last function.
- **bms-headers-r2 (`public/materialsystem/imaterialsystem.h`):** `IMatRenderContext::BindLocalCubemap` has a second parameter defaulting to `Vector(-32768.0f, -32768.0f, -32768.0f)` (verified by `basemodelpanel.cpp::Paint`).
- **Coordinator notes triaged (2026-11-20):**
  - `bms-win-r2 c112e8037` (`win-r2-client-msvc.patch`): 0 hunks belong to `bms-client-r2` (12 client files belong to `bms-ccl-hud`, `game/shared/bms/lensflare.cpp` to `bms-ccl-shared` / `bms-cb-world-r2`).
  - `bms-ccl-world-a-r2 b7b356c1f` (`ccl-world-a-fx-impact-magnitude.patch`): already identically applied on `bms-client-r2` in `fda2732636` (`git apply --check -R` clean).

## Session 22 (client `.r3e` map labels & cross-lane notes)

- **symbols (client `.r3e` map, all verified byte-exact in this lane's objects from 2026-11-20):**
  - `0x6b0680` (1,293 B): `VPhysicsShadowUpdateHierarchical(C_BaseEntity*, IPhysicsObject*, const Vector&, const QAngle&, float)` (unnamed in `.r3e`, between `FluidStartTouch` and `VPhysicsShadowDataChanged`; `physics.o` passes strict as `unnamed+F`).
  - `0x4621f0` (66 B): `_ZN9CHLClient21DeleteNetworkedEntityEP18IClientNetworkable` (`.r3e` mislabels `_ZN9CHLClient17SetCrosshairAngleERK6QAngle`; `cdll_client_int.o` passes strict on both `DeleteNetworkedEntity` 66 B `unnamed+F` and `SetCrosshairAngle` 67 B `named_diff+F`).
  - `0x460de0` (98 B): `_Z26OnEffectStringTableChangedPvP19INetworkStringTableiPKcPKv` (unnamed in `.r3e`; `cdll_client_int.o` passes strict as `unnamed+F`).
  - `0x6b3900` (5 B): `_ZN20C_PhysPropClientside10DestroyAllEv` (unnamed in `.r3e`, right after `C_PhysPropClientside::C_PhysPropClientside`; called by `CHLClient::LevelShutdown`).
  - `0x5ad8e0` (1,733 B) vs `0x5b0250` (1,443 B): swapped in `.r3e` — `0x5ad8e0` is `CDetailObjectSystem::SortSpritesBackToFront` and `0x5b0250` is `CDetailObjectSystem::BuildOutSortedSprites`.
  - `0x4782d0` (218 B) vs `0x4783b0` (168 B): swapped in `.r3e` — `0x4782d0` is `CClientShadowMgr::RemoveAllShadowsFromReceiver(IClientRenderable*, ShadowReceiver_t)` and `0x4783b0` is `CClientShadowMgr::AddToDirtyShadowList(IClientRenderable*, bool)` (`clientshadowmgr.o` passes strict on `AddToDirtyShadowList` 168 B as `named_diff+F`).
  - `0x308e80`: `_ZN17CParticleProperty6CreateEPKc20ParticleAttachment_ti6VectorP11matrix3x4_t` (`.r3e` mislabels `_ZN12C_BaseEntity13OnDataChangedE16DataUpdateType_t`; called by `C_BaseAnimating::DelayedInitModelEffects` and `FireEvent` and `C_NPC_Barnacle::UpdateSlimeEffect`).
  - `0x3c3660` (789 B): `C_NPC_Barnacle::UpdateSlimeEffect()` (`.r3e` mislabels `_ZN20C_TEHL2MPFireBullets13CreateEffectsEv`; `c_barnacle.o` passes strict as `unnamed+F`). Also `0x3c2720` (119 B) is `_ZL16RecvProxy_VecTipPK14CRecvProxyDataPvS2_` (`.r3e` labels `RecvProxy_VectorDirtySurround`; `c_barnacle.o` passes strict as `unnamed+F`).
- **bms-ccl-hud note (`ccl-hud-note-client-characterfile.md`):** checked — `game/client/client_bms.vpc` line 36 already compiles `$File "$SRCDIR\public\CharacterFile.cpp"` right after `bone_setup.cpp` (landed back in Session 6).
- **bms-headers-r2 (`public/ispatialpartition.h`, `public/const.h`, `public/engine/ivmodelrender.h`):** `PARTITION_CLIENT_IK_ATTACHMENT = (1 << 9)` (`0x200`), `EF_NOSHADOWDEPTH = 0x4000`, `STUDIO_GBUFFER = 0x4000000`, `STUDIO_GBUFFER_FAST = 0x2000000` (all verified exact in `c_baseentity.cpp` using literals for now to avoid PCH churn).
- **bms-server-r2 (`game/shared/shareddefs.h`):** `COMMENTARY_BUTTONS` in retail client `c_point_commentary_node.cpp` is `(IN_ATTACK | IN_ATTACK2 | IN_USE)` (`0x821`, currently overridden locally in `c_point_commentary_node.cpp` for 100% exact match).

## Session 23 (client `.r3e` map labels & cross-lane notes)

- **symbols (client `.r3e` map, all verified byte-exact in this lane's objects from 2026-11-20):**
  - `0x46b120` (23 B): `_ZN17CClientEntityList10SetDormantEib` (unnamed in `.r3e`; `cliententitylist.o` passes strict as `unnamed+F`).
  - `0x4c22b0` (194 B): `_ZN12C_BaseEntity13OnDataChangedE16DataUpdateType_t` (`.r3e` labels `0x4c22b0` as `ReceiveMessage` and `0x308e80` as `OnDataChanged`; `c_baseentity.o` passes strict on `OnDataChanged` 194 B as `named_diff+F`).
  - `0x4ce300` (284 B): `_ZN12C_BaseEntity15InitPredictableEP12C_BasePlayer` (1-arg CS:GO signature; `.r3e` has 0-arg `...Ev`; `c_baseentity.o` passes strict as `unnamed+F`).
  - `0x4ce6d0` (532 B): `_ZN12C_BaseEntity24OnSimulationTimeChangingEff` (unnamed in `.r3e`, right before `RecvProxy_SimulationTime` `0x4ce8f0`).
  - `0x4d3280` (1,051 B) & `0x4d2520` (1,051 B): `CInterpolatedVarArrayBase<Vector, false>::NoteChanged(float, float, bool)` and `CInterpolatedVarArrayBase<QAngle, false>::NoteChanged(float, float, bool)` (unnamed in `.r3e`; `c_baseentity.o` passes strict as `unnamed+F`).
  - `0x4e3090` (72 B): `_ZN12C_BasePlayer13IsLocalPlayerEPK12C_BaseEntity` (`.r3e` mislabels `C_BaseEntity::UpdatePartitionListEntry`; verified by `C_BaseEntity::PostDataUpdate` 1,375 B exact).
  - `0x726510` (154 B) vs `0x7265b0` (154 B): `_Z20__CmdFunc_PrevWeaponv` and `_Z20__CmdFunc_NextWeaponv` are swapped in `.r3e` (`weapon_selection.o` passes strict on both as `named_diff+F`).
  - `0x4782d0` (218 B) vs `0x4783b0` (168 B): `CClientShadowMgr::RemoveAllShadowsFromReceiver` (218 B, `named_diff+F`) vs `AddToDirtyShadowList` (168 B, `named_diff+F`) swapped in `.r3e`.
- **Coordinator steer items triaged (2026-11-20):**
  - `bms-win-r2 2830927a1` (`win-r2-client-msvc.patch`): checked the 2 new additions (`init_0278_ui_leaveserver.cpp`, `init_0308.cpp`) plus `hl2mp/hud_deathnotice.cpp`; 0 hunks belong to `bms-client-r2` (all belong to `bms-ccl-hud` / `bms-ccl-shared`).
  - `bms-ccl-npc-weapons 5bc3487a2` (`ForEachPanel` / `ForEachHudElement`): landed in `8f067d6b5` (`game/client/game_controls/baseviewport.h` + `game/client/hud.h`), verified 0 regressions on `baseviewport.o` (183/192) and `hud.o` (213/222).
  - `bms-headers-r2 8d34838cf` (CHANGES 126-128: header constants + `IClientLeafSystemEngine::DisableShadowDepthRendering` + `Key_LookupBindingList`): deferred merge because ancestor `54171afcd` (`GPU_GBufferLight_t`, CHANGES 124) requires landing simultaneously with `bms-ccl-world-b`'s `newrenderer`/`newpostprocess` patch; our local literal/redeclaration equivalents remain byte-identical until integration.

## Session 24 (client `.r3f` map labels & cross-lane notes)

- **symbols (client `.r3f` map, all verified strict byte-exact in this lane's objects from 2026-11-20):**
  - `0x4a3330` (217 B): `_Z11DataMapInitI20SClientRagdollParamsEP9datamap_tPT_` (`.r3f` mislabels `_Z11DataMapInitI18CBlackMesaJumpDataEP9datamap_tPT_`; `c_baseanimating.o` passes strict at `0x4a3330` as `unnamed+F`, plus `SClientRagdollParams::GetBaseMap` 7 B `unnamed+F`).
  - `0x4b3640` (432 B): `_ZN15C_BaseAnimating26CopyRagdollAnimationLayersEPS_` (unnamed in `.r3f`, right before `CreateRagdollCopy` `0x4b37f0`; called by `CreateRagdollCopy`).
  - `0x709640` (2,347 B): `_ZN11CViewRender19ViewDrawScene_IntroERK10CViewSetupiRK11IntroData_tb` (4-arg retail signature with trailing `bool bDrewMonitors = false`, passed `bSkyCamFix` from `RenderView`; `.r3f` has 3-arg `...IntroData_t`; `viewrender.o` passes strict at `0x709640` as `unnamed+F`).
- **Coordinator steer items landed (2026-11-20):**
  - Merged `bms-symbols-r3 0a56a4ec2` (`.r3f` maps), `bms-ccl-world-b 858c86ca6` (incl. `GPU_GBufferLight_t`), `bms-headers-r2 8d34838cf` (CHANGES 121-128 + `headers-iclientleafsystem-client.patch`), and `bms-server-r2 3f81535bf`; switched all client lane scripts to `.r3f` (`21a90c5a5`).
  - Landed `bms-win-r2 f79ea5856` `win-r2-client-iclientmode-slot48.patch` (`game/client/iclientmode.h` `#ifdef _MSC_VER LayoutForce(bool)`) and `bms-ccl-shared 9e18ec646` `ccl-shared-client-baseplayer-laddernormal-netvar.patch` (`game/client/c_baseplayer.h` `CNetworkVector(m_vecLadderNormal)`) in `080e05687` (0 Linux regressions on `c_baseplayer.o` and `clientmode_shared.o`).
  - Landed `bms-ccl-npc-weapons 02eb03323` `ccl-npc-weapons-baseanimating-iv-poseparam-protected.patch` (`game/client/c_baseanimating.h` `protected: m_iv_flPoseParameter`) in `302bc1821` (0 regressions on `c_baseanimating.o`).

## Session 25 (client `.r3f` map labels & cross-lane notes)

- **symbols (client `.r3f` map, verified against retail `CViewRender::RenderView` `0x714870` 7,669 B exact in `s9m`):**
  - `0x507280` (4,907 B): `_ZN20CCascadeLightManager26ComputeShadowDepthTexturesERK10CViewSetup` (1-arg signature without `bool bSetup`; `.r3f` has 2-arg `...ERK10CViewSetupb`; retail `RenderView` `0x714cf4..0x714d01` pushes only `(this, &view)`, and `0x507280` never reads `[ebp+0x10]`).
  - `0x68ca80` (2,497 B): `_ZN12CNewRenderer13RenderShadowsERK10CViewSetup` (1-arg signature taking unused `const CViewSetup &`; `.r3f` has 0-arg `...Ev`; retail `RenderView` `0x714d44..0x714d4b` pushes `(this, &view)`).
  - `0x689e80` (1,415 B): `_ZN12CNewRenderer14UpdatePerFrameERK10CViewSetup` (`.r3f` mislabels `_ZN11CViewRender25PerformScreenSpaceEffectsEiiii`; called at `0x714d37` with `(&g_NewRenderer, &m_CurrentView)`).
- **bms-ccl-world-b (`game/client/newrenderer.{h,cpp}`, `game/client/c_env_cascade_light.{h,cpp}`):** filed verified request patch `devtools/bytematch/bms/requests/bms-client-ccl-world-b-renderview-shadows.patch` (`friend class CViewRender;` for `SortShadowUpdateQueue()`, 1-arg `CNewRenderer::RenderShadows(const CViewSetup &view)`, 1-arg `CCascadeLightManager::ComputeShadowDepthTextures(const CViewSetup &viewSetup)` — unlocks **+7,669 B** 100.0% byte-exact `CViewRender::RenderView`!).
- **Coordinator steer items landed (2026-11-20):**
  - Merged `bms-server-r2 890a246e8` and `bms-server-r2 6d79347e2` (all `ccl.sh`-verified; client `beam_shared.o` 238/248 97.9% B, `props_shared.o` 150/161).
  - Merged `bms-headers-r2 a406f0d2a` (`saverestoretypes.h` `_rotr`, CHANGES 129-133; verified `saverestore.o` **296/307**, 38,698/39,787 = **97.3% B**, +3,077 B).
  - Landed `bms-win-r2 45fd50bf8` `win-r2-client-in-main-steaminput.patch` unguarded in `f27dd42ef` (`in_main.cpp` `IsSteamInputActive()` -> **+2,253 B** on Linux too, restoring `in_main.o` to 100% own-fn exact `218/227`, `39,287 B = 99.8% B`).

## Session 26 (client `.r3f` map labels & cross-lane notes)

- **symbols (client `.r3f` map, verified in this lane's objects from 2026-11-20):**
  - `0x2d2870` (267 B): `_Z15ClientClassInitIN18DT_Weapon_HiveHand7ignoredEEiPT_` (`.r3f` mislabels `_Z15ClientClassInitIN21DT_TEHL2MPFireBullets7ignoredEEiPT_`; retail `0x2d28ab` references `"DT_Weapon_HiveHand"`, and retail `client.so` has `DT_BlackMesaFireBullets`, not `DT_TEHL2MPFireBullets`).
  - `0x308f10` (114 B): `_ZN17CParticleProperty15CreatePrecachedEi20ParticleAttachment_ti6VectorP11matrix3x4_t` (unnamed in `.r3f`, right after `0x308e80` `Create(const char*, ...)`; verified 100% strict byte-exact as `unnamed+F` in `s26ps1/particle_property.o`; called at `0x53b458` inside `ParticleEffectCallback`).
  - `0x308bf0` (656 B): `_ZN17CParticleProperty6CreateEP25CParticleSystemDefinition20ParticleAttachment_ti6VectorP11matrix3x4_t` (unnamed in `.r3f`, tail-called by both `0x308e80` and `0x308f10`).
  - `0x6b4530` (1,081 B): `_Z22BreakModelCreateSingleP12C_BaseEntityP12breakmodel_tRK6VectorRK6QAngleS5_S5_iRK21breakablepropparams_tb` (9-arg signature with unused trailing `bool bNoGibManager = false`; retail `props_shared.o` pushes `movl $0x0, 0x20(%esp)` at `0x32743a`/`0x329c17`, while both Linux `0x6b4530` and Windows `0x101ad6f0` call `ShouldSuppressGib` unconditionally without reading `[ebp+0x28]`).
- **bms-server-r2 (`game/shared/particle_property.{h,cpp}`):** filed verified request patch `devtools/bytematch/bms/requests/bms-client-server-r2-particleproperty-createprecached.patch` (CS:GO `CParticleProperty::Create(CParticleSystemDefinition*, ...)` + `CreatePrecached(int, ...)` -> `particle_property.o` 125 -> 127/142 named, 136 -> 139 found, +564 B strict exact: `Create(const char*,...,const char*)` 318 B, `Create(const char*,...,int,...)` 132 B, `CreatePrecached(int,...)` 114 B `unnamed+F`; also unblocks `c_particle_system.cpp` `ParticleEffectCallback` 1,266 B -> FULL TU).
- **Coordinator steer items landed / triaged (2026-11-20):**
  - Merged `bms-ccl-world-b 374c4f45d` (incl. `cc3ce03bf` `renderview-shadows` patch, 0 conflicts) and landed `SortShadowUpdateQueue()` + `RenderShadows(view)` in `09a74d7c7` -> **`CViewRender::RenderView` (7,669 B) 100.0% strict exact!**
  - Landed `bms-win-r2 a2967efc9` `win-r2-client-cbase-vprof.patch` (`#ifdef _WIN32 #include <tier0/vprof.h> #endif` in `game/client/cbase.h`, `a5ca14630`; verified 0 diff on Linux after PCH rebuild).
  - Triaged `bms-win-r2 a2967efc9` `win-r2-client-props-weaponselection.patch`:
    - Hunk 1 (`game/client/hl2/hud_weaponselection.cpp`) is owned by `bms-ccl-npc-weapons` (per `COMMON.md`), not `bms-client-r2` — please route to `bms-ccl-npc-weapons`.
    - Hunk 2 (`game/client/physpropclientside.cpp`): verified against BOTH retail binaries (`client.so` `0x6b4530` & `client.dll` `0x101ad6f0`) that `BreakModelCreateSingle` takes 9 args (`bool bNoGibManager = false`) **UNUSED in the client body** (unconditional `ShouldSuppressGib` — adding `!bNoGibManager &&` breaks both Linux 1,081 B and Windows 788 B!). Holding the 9th-arg signature update in `physpropclientside.cpp` until `bms-server-r2` lands the matching 9-arg `extern` in `game/shared/props_shared.cpp` so the Linux `client.so` link stays unbroken.






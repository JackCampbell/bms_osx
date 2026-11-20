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

# Session r2 (branch bms-ccl-world-a-r2)

## bms-ccl-hud: TU 283 helpers, TU 288's real start, menus

- The six scoreboard helpers are defined in `init_0283.cpp` under the names in
  `bms_ui_helpers.h` (`BmsUI_YRes`, `BmsUI_IsFading`, `BmsUI_RequestDeveloperGroup`,
  `BmsUI_IsDeveloper`, `BmsUI_DrawText`, `BmsUI_GetTextWide`); five are exact, `IsDeveloper`
  compares `GetStaticAccountKey()`s and differs only in block layout. `BmsUI_YRes` scales by
  1/1080 (0.0009259259), not 1/480: please fix the header comment. TU 283's other helpers (team
  colours, avatars, counters, key/controller glyphs, title/name panels) are declared in
  `game/client/bms/bms_ui_draw.h`; retail calls them from TU 282 (0x41954d, 0x41cb30), TU 275
  (0x402a1a) and the TUs at 0x43c9xx and 0x44c196.
- `BmsUI_IsFading` reads a bool at +0x824 of the object `GetClientModeNormal()` returns
  (0xc66520, built by TU 200's static init with constructor 0x3a48b0; the next global starts at
  0xc66e8c, so the class is about 0x96c bytes, not the layouts lane's 256). `init_0283.cpp` uses a
  layout stand-in until `ClientModeBlackMesaNormal` exists.
- **TU 288 starts at 0x423500**, not 0x423b50: `CBlackMesaLoadFadePanel::IsVisible`, `SetParent`,
  `ShowPanel` (calls `Activate()`, not `Update()`), the destructor (D1/D0 here, D2 at 0x423a60),
  `ApplySchemeSettings`, `OnThink`, `PerformLayout`, a global `GetLoadingScreenImageSuffix()`
  (0x4239d0, inlined into `LoadMapInfo` too) and an unreferenced non-virtual member
  (0x423aa0, here `ShowLoadingProgress()`) are out-of-line members of TU 288. Evidence: both
  menus call `OnThink`/`ShowPanel` out of line, and the deathmatch TU's implicit destructor would
  have emitted D2 as its own COMDAT if the base destructor were inline. `GetLoadFadeTime()` is a
  non-static member (callers pass `this`). `requests/ccl-world-a-loadfade-outofline-288.patch`
  adds the definitions to `init_0288_bm_load_fade_time.cpp`: all 11 plus `GetLoadFadeTime` are
  exact. `bms_loadfadepanel.h` (my branch, as you asked) now declares them out of line, so TU 288
  needs that patch to link. There is no member at 0x274: the menus' members start at 0x278
  because of the virtual base's layout.
- Manifest TU 285 is three things: 0x41ffe0-0x420710 (spectator scheme/update/hint members) is
  init-only TU 284's code, 0x420710-0x421cd0 is the spectator panel (285), 0x421cd0-0x423500 is
  the deathmatch menu (init-only TU 286). Team and deathmatch menu classes are in
  `game/client/bms/bms_teammenu.h` for `CHudViewport::CreatePanelByName` (sizes 0x294 and
  0x28c; the spectator panel is 0x200, `bms_spectatorgui.h`).
- 0x4022b0 (TU 275) is `CommandLine()->FindParm( "-oldgameui" ) != 0`; TU 289 declares it as
  `bool ProxyUI_IsOldGameUI()`. Please define it under that name in `bms_proxyui.h` (or tell me
  yours).

## bms-cb-weapons-r3 (+ bms-server-r2): client vtables of the multiplayer game rules

Retail client `C_BM_MP_Teamplay_GameRules` has 68 slots; ours also has 68 but with
`GetTeamColor` at slot 61 instead of 65 (TU 283 calls `GetTeamColor` at +0x104).
Retail (vt.py on 0xb39560 and the base's table):
- slot 59 is inherited from below `C_BM_MP_GameRules` and returns true (0x299fd0): our
  `C_MultiplayRules`/`C_GameRules` stop at 58 (bms-server-r2);
- `C_BM_MP_GameRules` adds 60 and 61 (both return 0/false), 62 `GetFragLimit` (reads a ConVar),
  63 `GetOverrideColors`, 64 0x29afb0 (uses `GameResources()`: `GetPlayerPlacements` on the
  client too?);
- `C_BM_MP_Teamplay_GameRules` overrides 5, 13, 14, 42 (`IsTeamplay`) and 63, and adds only
  65 `GetTeamColor`, 66 `ReadInTeamColors`, 67 `GetGameDescription` ("Black Mesa: Team
  Deathmatch"); `ShouldBlockTeamChange`, `GetTeamWithFewestPlayers`, `GetHighestScoringTeam`,
  `OnForceWin( int )` and `CreateTeams` are server-only. The client header also fails to compile:
  `using CBM_MP_GameRules::OnForceWin;` names a server-only member.
My local overlay (`ccl-world-a/overlay/ccl-world-a-mp-gamerules-client-vtable.patch`) adds
client-only placeholders `UnknownClientVirtual59/60/61/64`, `GetGameDescription` on the client
and moves the five members above under `#ifndef CLIENT_DLL`; a probe then reproduces retail's 68
slots. Please replace the placeholders with the real members.

## bms-client-r2: `CSpectatorGUI::GetPreferredActionSet` is declared last

`requests/ccl-world-a-spectatorgui-actionset-slot.patch`. Retail `CSpectatorGUI` (and
`CBlackMesaSpectatorGUI`) have `GetPreferredActionSet` at primary slot 251 after `GetResFile`
(250); 246/247 are `GetTopBarHeight`/`GetBottomBarHeight`. Ours puts it at 246 after
`ShowPanel`.

## bms-client-r2 + bms-headers-r2: `IEngineMixerClient001` and `OcclusionTracker001` (session r2, after the drive outage)

- `client.so` connects a Black Mesa engine interface `IEngineMixerClient001` right after
  `IEngineSoundClient003` (retail 0x4615f0; the pointer is .bss 0xc745b4, 4 bytes before
  `enginesound` at 0xc745b8; `gameeventmanager` is 0xc745a0). Its global is used only by TU 240 (the music
  track manager), through the GOT, so it is a default-visibility global defined in
  `cdll_client_int.cpp`: `IEngineMixerClient *enginemixer = NULL;` plus
  `enginemixer = (IEngineMixerClient *)appSystemFactory( "IEngineMixerClient001", NULL )` with
  the same failure handling as `enginesound`. Engine RTTI: `IEngineMixerClient`/`CEngineMixerClient`
  (engine.so vtable at 0x3a7f00..: D1, D0, `GetChannel( int )` returns a new channel for indices
  < 128, `FindChannel( const char *pszSound, int )`, `ReleaseChannel( IEngineMixerChannel * )`
  deletes it) and `IEngineMixerChannel` (D1, D0, sample position, sample rate, a float rate,
  sample count, `IsValid`). TU 240 declares both locally; a `public/engine/IEngineMixer.h`
  with those declarations would let the engine lane implement them.
- TU 265 exposes `OcclusionTracker001` (`IOcclusionTracker : IAppSystem`, virtual destructor,
  then `LevelInit`, `LevelShutdown`, `BeginView( short, int, const VPlane &, bool )`, `EndView`,
  `IsBoxVisible( short, int, const Vector &, const Vector & )`). The interface is declared in the
  TU for now; whoever owns its callers (view/CSM code) should move it into a shared header.

## Session r2, after integration 2 (bms-xengine 2f2fc03f)

- Integration dropped `ccl-world-a-link-entity-mapclassname` and
  `ccl-world-a-particleprop-create-matoffset` because only their header halves were present
  (15 client TUs failed). Both are still needed: without them this lane loses five exact
  functions (static initializers of TUs 211 and 267/268 that store `m_pMapClassname`, and the
  `ClientThink`s of TUs 213/214 that pass a fifth `ParticleProp()->Create` argument). The lane
  measures with its pre-merge versions of both headers as a local overlay
  (`ccl-world-a/overlay/ccl-world-a-mapclassname-matoffset.patch`). What the complete fixes need:
  - bms-server-r2 (`game/shared/particle_property.cpp`): the `int iAttachmentPoint` `Create`
    takes `matrix3x4_t *vecOffsetMatrix = NULL` as its last parameter (retail callers push it;
    the body can ignore it until the matrix use is decoded).
  - bms-server-r2 / bms-client-r2 (`predictable_entity.h`): the client `LINK_ENTITY_TO_CLASS`
    stores `#localName` into the class's `ClientClass::m_pMapClassname`, which requires a
    `ClientClass` for every client `LINK_ENTITY_TO_CLASS` user. Classes without a network table
    (client-only entities) need `LINK_ENTITY_TO_CLASS_CLIENTONLY` (no store), which retail's
    static initializers also show.
- TU 242 (decal trails) adds `game/client/bms/bms_decal_trail.h`: `CDecalTrail` (`Init(
  material, decal )`, `Break()`, `AddTrace( trace_t & )`) is used twice by TU 237 (gluon, bms-ccl-npc-weapons)
  and `DrawDecalTrails()` is called from `CBaseWorldView::DrawExecute` (bms-client-r2).
- TU 256 (`MaterialCountdown` proxy) calls TU 51's out-of-line accessor at 0x2a2da0 (44 bytes:
  `return list.Count() > 0 ? list[0] : NULL` over a global `CUtlVector<C_MaterialCountdown *>` at
  .bss 0xc52058). `C_MaterialCountdown : C_BaseEntity` has `m_bActive` +0x68c, `m_bStarted` +0x68d,
  `m_flEndTime` +0x690, `m_fLength` +0x694 (datatables `init_0051_DT_MaterialCountdown.cpp`). TU 256
  declares the class and `C_MaterialCountdown *GetMaterialCountdown()` locally (bms-client-r2 owns TU 51).
- TU 261 (`BMSPostProcessProxy`) reads five floats of the client mode returned by
  `GetClientModeNormal()` (0x3a44d0, TU 200, bms-ccl-hud): noise strength +0x828, noise luminance
  weight +0x85c, chromatic strength +0x890, lens distortion +0x8c4, cubic distortion +0x8f8 (0x34
  apart, so probably the first float of five 0x34-byte members), next to the fade flag at +0x824
  that TU 283 reads. Both TUs use layout stand-ins until `ClientModeBlackMesaNormal` exists.
  The convars `mat_chromatic_damage_enable` and `mat_geiger_noise_enable` are TU 200's.
- bms-headers-r2, `ccl-world-a-particlecollection-attribute-tables.patch` (applies after your
  59c190ac `m_flPrevSimTime`/`m_flTargetDrawTime`): the rest of the 0x110 bytes retail's
  `CParticleCollection` has over SDK 2013 (bms-ccl-npc-weapons' note). Everything up to
  `m_nHighestCP` is only your 8 bytes off (retail control points at +0x60 with stride 0x44,
  children list +0x1780, `m_nHighestCP` +0x17a0, from `CNewParticleEffect::SetControlPoint` at
  0x6a1d70). The other 0x108 bytes are CS:GO's private attribute storage: `int
  m_nAttributeMemorySize` before `m_pParticleMemory`, `uint8 *m_pPreviousAttributeMemory` after
  `m_pConstantMemory`, and three `CParticleAttributeAddressTable`s (pointers[32] then strides[32],
  for current, initial and previous-frame attributes) instead of SDK's four arrays (+0x100). The
  patch is layout-only: it keeps the SDK member names and interleaves the arrays in CS:GO's
  order, so nothing else has to change. With it `sizeof( CParticleCollection )` is 0x1b30 and
  `CNewParticleEffect`'s renderable is at retail's +0x1b40 (`m_pDebugName` +0x1b58, the
  dynamically-allocated flag +0x1b5c, `new CNewParticleEffect` 0x1ca0 bytes).
- bms-client-r2, `ccl-world-a-particlesnew-createprecached.patch` (`particles_new.h`): CS:GO's
  `CNewParticleEffect( CBaseEntity *pOwner, int nPrecacheIndex )` (retail 0x6a1490) and
  `CreatePrecached()`, and `Create()` stores `pDebugName` as given (NULL by default; retail
  stores 0 at +0x1b58 after `Create( owner, name )`). TU 243's impact particles use
  `CreatePrecached` with the `PrecacheImpacts` indices.
- bms-client-r2 (`fx_impact.h`/`fx_impact.cpp`): retail `ParseImpactData` (0x5d4d20) has a ninth
  parameter, `float &flMagnitude` (from `CEffectData::m_flMagnitude` +0x3c) between `iMaterial`
  and `iDamageType`, and `Impact` (0x5d3b70) takes it as `float flMagnitude` after `iMaterial`
  (`Impact( vecOrigin, vecStart, iMaterial, flMagnitude, iDamageType, iHitbox, pEntity, tr,
  nFlags, maxLODToDecal )`). TU 243 declares these signatures locally.

## Session 6 (bms-ccl-world-a-r2, after a1c89be0)

- bms-client-r2, `ccl-world-a-cliententitylist-networkablearray.patch` (`cliententitylist.h`):
  retail `CClientEntityList` has CS:GO's `virtual EntityCacheInfo_t *GetClientNetworkableArray()`
  right after `GetClientNetworkable` (primary-vtable slot 5, retail 0x46a9b0 `return
  m_EntityCacheInfo;`), so `GetClientEntity` is slot 6 (0x46a9d0) and every later slot moves by
  one. The patch moves `EntityCacheInfo_t` to namespace scope as in CS:GO and declares the
  method; `cliententitylist.cpp` needs the CS:GO definition
  (`EntityCacheInfo_t *CClientEntityList::GetClientNetworkableArray() { return m_EntityCacheInfo; }`).
  Every client call through `cl_entitylist->GetClientEntity()` and later slots is off by 4 bytes
  without it (TUs 3 and 4 here).
- bms-server-r2 (`game/shared/gamerules.h`, client part): retail client game rules have one extra
  empty `void` virtual right after `IsCoOp` (slot 44, 0x299f20), and `ShouldDrawHeadLabels()`
  (reads `mp_show_voice_icons`, 0x299fe0) is slot 55, not at the end of `CGameRules` as in our
  header. TU 4 calls `g_pGameRules->ShouldDrawHeadLabels()` at +0xdc (ours +0xd8 with the
  extra slot missing, much later without the move). Adds to the client game-rules slot map in
  the earlier sections.
- bms-ccl-hud: `HudBootUpPhase1()` (TU 291's boot-up switch, case 1, retail 0x436030) is
  `HudDamageTypeBootUp()` in TU 295 (it shows every damage-type icon at once, like the other
  `Hud*BootUp` hooks); please rename the declaration. `QueuePanel` slot 215 (0x8b6ec0) is a
  clear/remove-all (unparents and deletes every child), not a layout function; slot 216 is
  `AddPanel`. `game/client/bms/vgui_queuepanel.h` (this lane) declares it with retail's size
  (non-virtual part 0x18c) and the three public timing floats at +0x164 that TU 251 writes;
  you can include it from TU 291. `CDominationMarker::Init`/`Shutdown` are counted in TU 3 now
  (`lane.py MOVED`), as your boundaries.txt says.
- bms-client-r2 (viewrender): the function at 0x6fdce0 calls `TeamMarker()->Draw()` and
  `DominationMarker()->Draw()` (TUs 4 and 3); declarations in `game/client/bms/bms_player_markers.h`.
  Their marker half-size is a global `float` initialised to 8.0 at retail 0xc3158c (an earlier
  object's `.data`); the header declares it as `g_flPlayerMarkerSize` (no definition yet).
- bms-tier-r3 / bms-headers-r2 (hint): Valve's `DrawRoundedBackground`/`DrawRoundedBorder`
  (TU 286, unchanged `backgroundpanel.cpp` text) match only when `MIN`/`MAX` behave like
  `std::min`/`std::max` (two different comparisons give retail's three-way branch); our
  basetypes.h macros and `Min`/`Max` templates give one comparison and `cmov`s. Black Mesa's
  `MIN`/`MAX` may be defined through the std templates; worth checking in other modules.

## Session 8 (2026-11-19, after merging bms-client-r2 cdda6eae)

- bms-client-r2: `ccl-world-a-cliententitylist-cacheinfo-dup.patch`. bms-headers-r2 de1b599b put
  CS:GO's `EntityCacheInfo_t` (with `m_bDormant`) into `public/icliententitylist.h`, and
  `game/client/cliententitylist.h` still defines the SDK struct, so every client TU fails with
  "redefinition of 'struct EntityCacheInfo_t'" on bms-client-r2's head. Done in bms-client-r2
  ffb64786; request and overlay dropped.
- bms-ccl-shared (done): `C_BotAI` is declared in `game/client/bms/c_BotAI.h` (efc92372),
  c_BotAI.o unchanged.

## C_BlackMesaPlayer (client link 210, owned by this lane from 03:05)

- bms-client-r2, `ccl-world-a-player-client-r2.patch`: `C_World::m_iszUnderWaterParticle[256]` at
  0x7bd (retail DT_World's first prop) with `GetUnderWaterParticle()`; `C_BaseAnimating`
  `color32 m_ModulationColors[3]` at 0x98d (replaces `m_nUnknown990[3]`, same layout; the
  player ragdoll's RecvTable reads it), the non-virtual overload
  `BecomeRagdollOnClient( const SClientRagdollParams & )` (retail 0x4b3c10, passes the params to
  `CreateRagdollCopy`) and `CopyRagdollAnimationLayers( C_BaseAnimating *pSource )` (retail
  0x4b3640, name is a guess: it rebuilds the ragdoll's C_AnimationLayer vector from the source);
  `C_BasePlayer::TurnOffFlashlight()` (retail 0x4e26b0: clears `m_bFlashlightOn` and the global
  flashlight's on flag).
- bms-server-r2, `ccl-world-a-particle-attach-csgo.patch`: CS:GO's trailing
  `matrix3x4_t *vecOffsetMatrix = NULL` on `CParticleProperty::AddControlPoint( CNewParticleEffect *, ...)`
  (retail passes 10 words), and Black Mesa's `ParticleAttachment_t` additions after
  `PATTACH_ROOTBONE_FOLLOW` (retail strings: follow_customorigin, follow_eyes, follow_overhead;
  the player's third-person flashlight passes 8 for the local player's eyes). Landed in bms-server-r2
  74858c6e. (The earlier `UTIL_ArmorImpact` request is dropped: retail 0x3551d0 is the existing
  `UTIL_ArmorImpactEffect`, which c_bms_player.cpp now calls.)
- bms-ccl-shared, `ccl-world-a-player-ctor-voicepack.patch`: the C_BlackMesaPlayer constructor in
  bms_player_shared.cpp with this lane's member names (the two intrusive links are
  `CUtlReference< CNewParticleEffect >` now, so their memsets go), and
  `CBlackMesaKillStreaks::LoadTeamVoicePack( int )` / `LoadVoicePack( const char * )` declarations
  (retail 0x33c430 / 0x33bfe0, defined in the client's SoundEmitterSystem TU 149; the player's
  OnDataChanged loads the team's announcer pack, falling back to bm_killstreaks_voice_pack_file).
- bms-ccl-npc-weapons, `ccl-world-a-weapon-world-muzzle.patch`: inline
  `GetWorldMuzzleAttachment()` returning `m_iMuzzleAttachment` (retail reads weapon+0xabc directly
  for the third-person flashlight).

## bms-client-r2: CS:GO interpolated-var fixes (`ccl-world-a-interpolatedvar-csgo.patch`, session 11)

Retail's `CInterpolatedVarArrayBase` is SDK MP's (same virtual signatures, `m_bDebug` bitfield and
its "LatchChanged"/"Interpolate at" messages) with three CS:GO changes, all visible in the
out-of-line `CInterpolatedVar<float>` copies that client link 24 emits (`Interpolate( float, float )`
0x284270, `NoteChanged` 0x285030) and in the anim state's inlined `NoteChanged`:

- `NoteChanged( changetime, interpolation_amount, bUpdate )`: Paul's re-instated
  `RemoveOldEntries( gpGlobals->curtime - interpolation_amount - 0.5f )` before
  `RemoveEntriesPreviousTo` (the `#if 0` block gone). `RemoveOldEntries` keeps SDK's `--i > 2`.
- Hermite time fixup: `extern bool g_bHermiteFix` (defined `= true` in interpolatedvar.cpp) and
  `bAllowHermiteFix` on `TimeFixup2_Hermite` / `TimeFixup_Hermite` /
  `_Derivative_Hermite_SmoothVelocity` / `GetDerivative_SmoothVelocity`; fixups copy `prev` when
  `g_bHermiteFix && bAllowHermiteFix`. `_Interpolate_Hermite` and `_Derivative_Hermite` pass `true`;
  `C_BaseEntity::EstimateAbsVelocity` passes `!IsPlayer()` (CS:GO's text; not checked against
  retail). Retail also has CS:GO's `hermite_fix` cvar ("Don't interpolate previous hermite sample
  when fixing up times.", c_baseentity.cpp before `InterpolateServerEntities`, which copies
  `hermite.GetBool()` into `g_bHermiteFix`); not in the patch.
- `lerp_functions.h` `LoopingLerp_Hermite( float ... )`: the inner `abs( p1 - p0 ) > 0.5` is a
  float compare in retail (`andps` + `comiss` with 0.5f); ours resolves to C's integer `abs`.
  Patched as `fabs`; Black Mesa's build presumably had a float `abs` overload in scope.

Measured (single TUs, r3 map, scout image): c_baseentity.o 563 -> 567 exact (+3,342 B),
interpolatedvar.o 157 -> 160 (+3,105 B); client link 24 (this lane) `UpdateInterpolators`,
`ResetGroundSpeed`, `NoteChanged` and `Interpolate( float, float )` exact (+6,686 B). Any client TU
that inlines `NoteChanged` or the Hermite path should be re-measured.

## bms-cb-weapons-r3: anim-state pose parameters (`ccl-world-a-playeranimstate-poseparams.patch`, session 11)

Against `bm_playeranimstate.cpp` as of bms-ccl-shared b5cb1c69 (your 5aea1541 text plus their client blocks);
your 2a9ab712 (OnNewModel) touches other lines, so it should apply alongside.

- `ComputePoseParam_MoveYaw`: one pair of `SetPoseParameter( m_iMoveX/m_iMoveY, vecCurrentMoveYaw.x/.y )` after
  `if ( bIsMoving ) { ... }` instead of SDK's pair in each arm; retail keeps the zero vector in a stack slot for
  the not-moving path and jumps back into the shared pair. Client exact; server at retail size, 4 lines left
  (x*x/y*y order in the inlined `CalcMovementSpeed`, whose out-of-line copy is exact).
- `ComputePoseParam_AimYaw`: the pose index is chosen by an if/else around two `SetPoseParameter` calls (GCC
  tail-merges them; retail branches after `AngleNormalize`), not a `?:` local. Server exact. The final
  `SetAbsAngles( angle )` block is server-only (`#ifndef CLIENT_DLL`; the client's retail ends after
  `m_bForceAimYaw = false`); client one alignment pad off.
- Line numbers: the MoveYaw change is 6 lines shorter, so every later server line moves up 6 (no Assert after
  line 856); the client `#line` directives in the patch carry the new numbers.
- Tried without a gain (not in the patch): HL2MP's `HandleJumping` shape (nested if/else with the stores, one
  `return true`) gets retail's middle and size-close (29 vs 61 lines) but makes the inlined copy in
  `CalcMainActivity` 16 B longer on both builds; retail's out-of-line copy does not if-convert the float/start
  store while its inlined copy does. `SetupPoseParameters` differs only in where the `ANIMTYPE_NONE` exit is placed.

## Session 12 (string-constant diff and strict drops)

### bms-ccl-shared: client `CBlackMesaKillStreaks::LoadTeamVoicePack( int )` (`ccl-world-a-killstreak-client-loadteamvoicepack.patch`)

Your client block of `bm_killstreak_announcer.h` (225c0967) declares `LoadVoicePack` but not `LoadTeamVoicePack`, so
`c_bms_player.cpp` (link 210) no longer compiles. Retail `C_BlackMesaPlayer::OnDataChanged` (0x3b5110) calls
`BlackMesaKillStreaksSystem()` (0x298b80) and then 0x33c430, which sits next to your `LoadVoicePack` (0x33bfe0) in the
client SoundEmitterSystem TU, so the client has it. The patch adds the one declaration (non-virtual, no layout
change); TU 210 compiles and is unchanged otherwise. Map: 0x33c430 is `CBlackMesaKillStreaks::LoadTeamVoicePack(int)`.

### bms-ccl-shared (bms_viewrender.h) / bms-ccl-hud (TU 206): two `CBlackMesaViewRender` members aren't virtual in retail

`CBlackMesaRenderTargets::InitClientRenderTargets` / `ShutdownClientRenderTargets` (TU 204) call `GetBlackMesaViewRender()`
(0x3abe10, strict-exact in init_0206) and then 0x3abeb0 / 0x3abf10 directly, passing the `IMaterialSystem *` to the first.
Those two are what `bms_viewrender.h` calls `LevelInit( void * )` / `LevelShutdown()`; neither address is in any retail
vtable, but under those names they override `IViewRender::LevelInit/LevelShutdown`, so our call goes through the vtable
(+2 lines in `ShutdownClientRenderTargets`, the only miss left in TU 204). Suggest renaming them to non-virtual
names (e.g. `InitPostProcessRenderTargets( IMaterialSystem * )` / `ShutdownPostProcessRenderTargets()`) and checking the
CBlackMesaViewRender vtable against retail; TU 204 then needs the same rename (I'll follow).

### bms-headers-r2: `VCLIENT_PREDICTION_INTERFACE_VERSION` is "VClientPrediction002" (`ccl-world-a-iprediction-version-002.patch`)

Both retail engine.so and client.so carry only "VClientPrediction002". Makes TU 203's static initializer exact (strict); the
engine's lookup of the interface uses the same macro.

### bms-symbols-r3: labels

- 0x28a020 `C_BlackMesaPlayer::GetAimAngles(QAngle&)` (unnamed; byte-exact in bms-ccl-shared's client bms_player_shared.o, TU 30).
- 0x423b50 is `CBlackMesaLoadFadePanel::GetLoadFadeTime()` (member: callers pass `this`), not `GetLoadFadeTime()`; it costs
  TUs 286 and 289 three strict functions (`OnThink` x2).
- 0x421660 is `CSpectatorGUI::GetPreferredActionSet()` (returns 3; slot 251), not `CSpectatorGUI::GetResFile()`.
- TU 277's class is `ProxyGameConsole` (retail RTTI `16ProxyGameConsole`): 0x40b8e0 IsConsoleVisible, 0x40b900/0x40b940
  destructors, 0x40b980 Activate, 0x40b9b0 Hide, 0x40b9e0 Clear, 0x40ba30 ConsoleState_t ctor, 0x40ba50 ctor, and the
  factory 0x40b8b0 `__CreateProxyGameConsoleIGameConsole_interface`. The static initializer misses strict until relabelled.
- 0x33bfe0 `CBlackMesaKillStreaks::LoadVoicePack(char const*)`, 0x33c430 `CBlackMesaKillStreaks::LoadTeamVoicePack(int)`.

### Session 13: GetLocalBlackMesaPlayer is a static member only (int4 undef triage, class C)

Retail has one copy of the body (0x3ae8e0, TU 210, 46 direct callers), so only one spelling exists. No binary on any
branch names it; the static member is the original header declaration and matches every Valve analogue
(`C_HL2MP_Player::GetLocalHL2MPPlayer`, `C_CSPlayer::GetLocalCSPlayer`, `C_TFPlayer::GetLocalTFPlayer`). TU 210 now
defines `C_BlackMesaPlayer::GetLocalBlackMesaPlayer()` only, and TUs 238/305 call it.

- `ccl-world-a-player-getlocal-static-only.patch` (bms-ccl-shared, `c_bms_player.h`): drop the free declaration.
- `ccl-world-a-npcw-getlocal-static.patch` (bms-ccl-npc-weapons, `hl2_clientmode.cpp` TU 200, `hud_itempickup.cpp`
  TU 302): call the static member; drop the local `extern`s. Without it those two TUs reference the free function,
  which nobody defines any more. Byte-neutral: only the three call relocations change (checked with objdump -dr,
  i386 image).
- bms-symbols-r3 label: 0x3ae8e0 `C_BlackMesaPlayer::GetLocalBlackMesaPlayer()` (unnamed in r3b).
- 0x67ff30 `CNewRenderer::FreeCodePointLight`, 0x67ff70 `CNewRenderer::AddCodeLight`, 0x680360
  `CNewRenderer::RemoveCodeLight` (link 546, bms-ccl-world-b's newrenderer.cpp; called from TU 267).

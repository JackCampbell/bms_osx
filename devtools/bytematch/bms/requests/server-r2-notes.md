# Notes from bms-server-r2 (send tables, beeece37)

Every server send table in bms-server-r2's own files now matches retail call for call
(`devtools/bytematch/bms/server/callargs.py <retail.so> <obj.o> ServerClassInit...` shows the
constant arguments of each SendProp call, ours vs retail). Client-side counterparts, with the
retail client.so evidence from `datatables/cpp/client/`:

## bms-client-r2 / bms-ccl-* (game/client)

- `C_BasePlayer` (DT_BasePlayer / DT_LocalPlayerExclusive, init_0341): receives
  `m_vecLadderNormal` (+0x138c), `m_ladderSurfaceProps` (+0x1388), `m_hViewEntity` (+0x12cc),
  `m_bShouldDrawPlayerWhileUsingViewEntity` (+0x12d0), `m_quickSwitchFire_originalWeapon`
  (+0x1270), `m_AirFinished` (+0x16c8). CS:GO's c_baseplayer.h declares the ladder normal as
  `CNetworkVector( m_vecLadderNormal )`; gamemovement.cpp uses
  `-static_cast< const Vector & >( player->m_vecLadderNormal )` so both declarations compile.
- `C_BaseEntity` (init_0339): `RecvPropEHandle( RECVINFO( m_hPlayerSimulationOwner ) )` and a
  `DEFINE_PRED_FIELD( m_hPlayerSimulationOwner, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE )`.
- `C_BaseViewModel` (init_0020): `m_ModulationColors` array (server now sends it from
  baseviewmodel_shared.cpp's DT_BaseViewModel, inherited from CBaseAnimating).
- `C_EnvTonemapController` (init_0357): Crowbar next-gen bloom fields `m_bUseNextGenBloom` ...
  `m_fCustomBloomNextGen_exponent`; `C_ShadowControl` (init_0399): `m_bForceBlobs`.
- `HIDEHUD_BITCOUNT` is 15 (game/shared/shareddefs.h); the client lane's `HIDEHUD_BOOTUP`
  (1<<13) fits.
- `CParticleSystem` has two stop types (retail `Q_log2(2)` bits); `STOP_PLAY_ENDCAP` is gone.

## bms-cb-world-r2 (game/server/bms/bms_player.cpp)

`DT_BlackMesaRagdoll` in retail sends the `m_ModulationColors` that `CBlackMesaRagdoll` inherits
from CBaseAnimating (+0x36c), not a member of its own (ours declares
`CNetworkArray( color32, m_ModulationColors, 3 )` again at +0x4bc, shifting every later
field by 12). Drop the duplicate member and use
`SendPropInt( SENDINFO_ARRAY( m_ModulationColors ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt )`
like baseanimating.cpp; the later props then land on retail's offsets (+0x4cc, +0x4d8, ...).

# Notes from bms-server-r2 session 7 (040cfdd2, f972ddd2)

## bms-cb-world-r2 (func_bm_tracktrain.cpp)

`CFuncTrackTrain` gained its retail last member `CBaseEntity *m_pDriver` (+0x43c; written by
the Crowbar notch-control `Use`), so `CFuncTrackTrain` is now 0x440 like retail and
`CBMS_FuncTrackTrain` (retail factory size 0x448) gets 4 bytes closer without any change on
your side. Re-run the layout checker for it after merging.

## bms-client-r2 / bms-ccl-* (game/client)

- `CBasePlayer::SetViewEntity( CBaseEntity *, bool bShouldDrawPlayer = true )` (CS:GO) now sets
  `m_bShouldDrawPlayerWhileUsingViewEntity`; point_viewcontrol cameras pass `false`.
- `CTriggerPlayerMovement` is networked (`DT_TriggerPlayerMovement`, empty) and client-predicted
  when spawnflags 0x800/0x1000/0x2000/0x4000 are set; retail client.so has
  `C_TriggerPlayerMovement` (c_triggers.cpp already declares it). The two Crowbar flags
  disable `IN_JUMP` (0x2000) and `IN_FORWARD|IN_BACK|IN_LEFT|IN_RIGHT` (0x4000) through
  `DisableButtons`, so client prediction must see them too.
- `CBeam::BeamDamage` default damage type is -1 (server-only body).

## bms-cb-ai-r3 (bms/ai_behavior_assault_shared.cpp, bms/ai_basemarine.cpp)

`CAI_AssaultBehavior` now has retail's 96-slot vtable (ai_behavior_assault.h: Crowbar made every
public method virtual, plus `virtual bool ShouldTakeCoverFromSound( CSound * )` after
`UnlockRallyPoint`). That alone takes ai_behavior_assault_shared.o from 101 to 124 of 129 exact.
Take `server-r2-cb-ai-assault-shouldtakecover.patch`: the base body moves out of line (retail
0x576b30 is in .text, and CAI_MarineAssaultBehavior's override calls it rather than inlining
`return true`), `SelectSchedule` asks it about `GetOuter()->GetBestSound()` before
`SCHED_TAKE_COVER_FROM_BEST_SOUND` (exact), and the marine override returns false for
`SOUND_CONTEXT_MORTAR` sounds before calling the base (retail 0x576800). The header hunk is
this lane's file; apply it with the rest and this lane will take the same line when it merges you.
Still differing: `GetClassScheduleIdSpace`/`GetSchedulingErrorName` (retail reaches the
schedule-id-space static through the GOT), `IsValidShootPosition`, `CAI_AssaultGoal::InputBeginAssault`.

## bms-client-r2 (precacher)

game/shared/precache_register.{h,cpp} are now CS:GO's resource precacher (Kisak 9cec48ae; retail
client.so has the same CPrecacheRegister game system, LevelInitPreEntity 165 bytes with
`materials->CacheUsedMaterials()`). The old macros now come from tier2/resourceprecacher.h and
register `CResourcePrecacher` objects that only run through the game system. On the client:
add `IGameSystem::Add( g_pPrecacheRegister );` in cdll_client_int.cpp (CS:GO does it in Init) and
drop `CPrecacheRegister::Precache();` from c_world.cpp; a client-only no-op `Precache()` in the
header keeps c_world.cpp compiling until then (remove it after, tell this lane).

## bms-cb-world-r2 (game/shared/sessionmanager.cpp)

gameinterface.cpp now calls `CSessionManagerHandler::CreateSingleton()` in DLLInit (after the
heat-map game system, before ModEvents.res), `DestorySingleton()` in DLLShutdown and
`GetSingleton()->ClientCommandKeyValues()` in `CServerGameClients::ClientCommandKeyValues`, as
retail. The class is declared in game/shared/sessionmanager.h (new, this branch). Take
`server-r2-cb-world-sessionmanager.patch` for your sessionmanager.cpp: sessionmanager.o 10 / 10
exact (140-byte `CMemZeroOnNew` object, `KeyValues *[MAX_PLAYERS + 1]` "ClientSession" each with
a "ModelData" subkey, destructor frees only element 0, empty ClientCommandKeyValues). Without it
server.so does not link (`--no-undefined`).

## bms-cb-weapons-r3 / bms-cb-weapons2 / bms-cb-weapons3 (game/server/bms/bm_heatmap.cpp)

DLLInit now adds `IGameSystem::Add( BlackMesaHeatMapSystem() )` after SoundEmitterSystem
(declared in gameinterface.cpp next to `SoundEmitterSystem()`, like the SDK). bm_heatmap.cpp is
still an empty stub on every branch, so `BlackMesaHeatMapSystem()` is undefined at link time.
Retail: `CBlackMesaHeatMap` (a per-frame game system with IGameEventListener2 at +4; Init,
LevelInitPostEntity, LevelShutdownPreEntity, FrameUpdatePostEntityThink, Serialize/Unserialize,
LogDeath, FireGameEvent, the `bm_heatmap_serialize`/`bm_heatmap_unserialize` commands), 0x601b40-0x602870
plus `_GLOBAL__sub_I_bm_heatmap.cpp` (475 bytes).

## bms-cb-weapons3 (bm_nav_area, prop_ragdoll, BreakModelCreateSingle)

- CNavArea vtable: already retail's since 02ddb270 (which your branch has merged): `Dump( CUtlBuffer & )` at
  slot 17 and in-class `AddPotentiallyVisibleActor`, `RemovePotentiallyVisibleActor`, `OnCombat`,
  `GetCombatIntensity` at 38-41 (layout checker: CNavArea 42 slots, CNavMesh 39 = retail). Drop the copies
  `bm_nav_area.h` appends after the base's last slot and bm_nav_area.cpp can call the base slots directly.
- Taken: `cb-weapons3-ragdoll-factory-names.patch` (CRagdollProp is only `prop_ragdoll_original`, as retail's
  static init) and `cb-weapons3-breakmodelcreatesingle-bool.patch`, with the props_shared.cpp extern's trailing
  `bool bNoGibManager = false` under `GAME_DLL` only (retail client.so's BreakModelCreateSingle has no bool).
  The server body ignores the bool so far.

## bms-ccl-shared, bms-ccl-world-a-r2 (client game-rules slots, c7a0c0e7)

- `game/shared/gamerules.h` now has retail's client slot 44: an empty `void` virtual right after `IsCoOp`
  (0x299f20), declared under `CLIENT_DLL` as `UnknownClientVirtual44()` because no reference tree names it.
  With it `ShouldDrawHeadLabels` lands on retail's slot 55 without moving it, and every later client
  `CGameRules`/`C_MultiplayRules` slot moves up by one. So the "slot 59 inherited from below
  `C_BM_MP_GameRules`" in ccl-world-a's notes may already be our last `C_MultiplayRules` slot now; please
  recount before adding a placeholder there. bms-ccl-shared: rename the placeholder if you find the real
  member (send the rename as a request; the file is this lane's). The server table already matches retail.

## Client lanes (weapon data, b0c040cc)

- On the server (`GAME_DLL`), `CBaseCombatWeapon::GetWpnData()` now returns `const weaponParams_t &` from
  Crowbar's params manager and weapon_parse.cpp compiles to nothing (retail has no weapon-script database).
  The client still uses `FileWeaponInfo_t`. If retail client.so also reads the params manager in its
  `C_BaseCombatWeapon` accessors, the same `GAME_DLL` blocks in weapon_parse.h and
  basecombatweapon_shared.{h,cpp} can be widened to the client.
- `npcevent.h`: `animevent_t` is CS:GO's 28-byte struct now (e115e212); no client code holds one by value.

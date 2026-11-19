# Requests from bms-cb-weapons

Measured effect on bms-server's own files: eight l5 objects (subs, baseanimating,
baseentity, player, basecombatcharacter, props, triggers, beam_shared) rebuilt with all
overlays below plus `-std=gnu++11` go from 1,941 to 2,060 exact functions of 2,631-2,637
named (73.8% to 78.1%) and from 29.1% to 38.1% of bytes.

Each patch is applied in the cb-weapons working tree (never committed there) and measured.
`devtools/bytematch/bms/cb-weapons/overlay.sh status` lists the overlays.

## bms-headers: `cb-weapons-networkvar.patch` (public/networkvar.h)

Retail `CNetworkVarBase` does not construct its value and `Set()` compares with `!=`:

- `CBaseToggle::CBaseToggle()` is 63 bytes in retail (only the vptr and the `-1` handle);
  ours zero-fills `m_vecMoveTarget`, `m_flMoveTargetTime` and friends (108 bytes). Every
  entity constructor with network vars misses in the bms-server l5 build for this reason
  (`CBaseEntity`, `CBaseAnimating`, `CBaseCombatCharacter`, `CBasePlayer`, `CBeam`,
  `CSprite`, `CBaseViewModel`, `CPlayerLocalData`, ...).
- `CBlackMesaJumpData::CBlackMesaJumpData()` (bms_movedata.cpp) compares float network vars
  with `comiss` before calling `NetworkStateChanged`; `memcmp` compiles to an integer compare.

The patch changes only `CNetworkVarBase`; `CNetworkArray` still constructs and uses `memcmp`
(no retail evidence for arrays yet).

## bms-server: `cb-weapons-igamemovement.patch` (game/shared/igamemovement.h)

Retail `CMoveData` is 176 bytes (ours 164); `CHLMoveData` (`m_bIsSprinting` at 0xb0, read by
`CGameMovement::CheckJumpButton`) is 180, which is `sizeof(g_MoveData)` in bms_playermove.

- `m_flOldForwardMove` after `m_flForwardMove`, as in the 2018 leak: `CPlayerMove::SetupMove`
  stores the player's `m_flOldForwardMove` (local data +0x940) to `mv+0x30`, forward/side/up
  move are zeroed at 0x2c/0x34/0x38, `m_vecVelocity` moves to 0x44.
- Two floats before `m_vecAbsOrigin` (0xa4 in retail): 0x9c is never touched by server code;
  0xa0 is a time `CBlackMesaGameMovement::CheckJumpButton` compares with
  `sv_long_jump_hold` and clears, and `CBlackMesaMoveData`'s constructor zeroes.
  Names are guesses.

## bms-tier: `cb-weapons-convar.patch`, `cb-weapons-iconvar.patch` (public/tier1/convar.h, iconvar.h)

Header side of the retail `ConVar` (layout from lane-tier.md): `CVValue_t m_Value` with the
values XOR'd with the parent pointer and a vector value, `CUtlVector<FnChangeCallback_t>`
callbacks, virtual `GetFloat`/`GetInt`/`GetVector` after `Init` and the four `SetValue`s,
`InternalSetVectorValue`, `ChangeStringValue( const char *, const CVValue_t & )`, and
`IConVar::SetValue( const Vector & )`. The inline readers are what every module inlines:

    if ( m_pParent != this ) return m_pParent->GetFloat();   // virtual
    return value ^ this;

With it, every inlined convar read in this lane matches (`CBasePickup::CBasePickup`,
`CItem_Syringe::OnTryPickUp`, `CItem_Battery::OnTryPickUp`). `convar.cpp` and the
`ConVarRef` readers (now forwarding to the getters) are untouched beyond compiling; the tier
lane owns the implementation.

## bms-headers: `cb-weapons-IAppSystem.patch` (public/appframework/IAppSystem.h)

Measuring aid only: bms-headers already has the CS:GO `IAppSystem` (with
`interfaces/interfaces.h`); this overlay adds the same three slots with inline bodies so the
cb-weapons tree compiles without that header set. It moves `ICvar::FindVar` to slot 0x3c
(`BlackMesa_EDS_Display_Changed` in entityinfosystem.cpp).

## build: `-std=gnu++11`

`cb-weapons/cc.sh` passes `BASE_CXXFLAGS=-std=gnu++11` (COMMON.md build-flow finding). With
`-std=c++11` GCC does not treat `stpcpy` as a builtin, so every `DataMapInit<>` with a
`DEFINE_FUNCTION` (the generated name `strcpy`+`strcat`) misses; bms-server's l5 build has 107
`DataMapInit` near-misses, most likely this.

## Server-wide: SendProp offset flags (bits 20+)

Retail `SENDINFO` offsets of vector network vars carry flags: plain `CNetworkVector` 1,
`m_angRotation`/`m_vecVelocity`/player recoil vectors 3, `m_vecOrigin` 5 (datatables lane:
129 vector props with 1, 30 float elements with 3, 12 vectors with 5, ...). Every
`ServerClassInit<>` sending such a prop misses by those immediates (e.g. `DT_BasePickup`:
`0x50031c`, `0x300328`). The encoding mechanism is not reconstructed yet.

## Also overlaid (already committed on bms-headers, not yet merged into bms-server)

- `public/SoundEmitterSystem/isoundemittersystembase.h` (6f912a2f): `CSoundParameters` music
  fields; brings `CBasePlayer` to its retail 4492 bytes, which `CBlackMesaPlayer` needs.
- `public/dt_send.h`, `public/dt_send.cpp`: SendProp priority argument; needed for every
  `ServerClassInit<>` and the `__tcf_N` that destroys its props.

## Headers this lane creates for shared Black Mesa classes

Other crowbar lanes include these instead of declaring their own copies:

| header | classes |
|---|---|
| `game/shared/bms/bms_movedata.h` | `CBlackMesaMoveData`, `CBlackMesaJumpData` |
| `game/shared/bms/bms_shareddefs.h` | `GetBoneMergePosition()` |
| `game/server/bms/item_basepickup.h` | `CBasePickup`, `SF_PICKUP_*` |
| `game/server/bms/bms_player.h` | `CBlackMesaPlayer` (vtable 524/528 words equal to retail, sizeof and 36 member offsets checked by `cb-weapons/probe/`), `PlayerPersistentData_t`, `SpeechPriorityType`, `ToBlackMesaPlayer()` |

`CBlackMesaPlayer`'s constructor, destructor, datadesc and send tables are in
`bms_player_shared.cpp` (this lane), so the class declaration lives here; bms-cb-world's
`bms_player.cpp` should include it. Unknown member names are guesses from constructor use.

## bms-server: base-class vtable entries seen through `CBlackMesaPlayer`

`cb-weapons/vtcheck.py` on the player probe leaves four words different, all inherited:
slot 121 `MakeTracer` is `CBaseCombatCharacter::MakeTracer` in retail (ours resolves to
`CBasePlayer::MakeTracer`), slots 130/131 `NetworkStateChanged_m_iMaxHealth` are implemented by
`CBaseCombatCharacter` (ours inherit `CBaseEntity`'s), and `WantsLagCompensationOnEntity`
takes `CBitVec<4096>` (`MAX_EDICT_BITS` 12, already requested from bms-headers).

## Nav headers (for bms-cb-ai-r3) and the nav base classes (for bms-server-r2)

- `game/server/bms/bm_nav_area.h` and `bm_nav_mesh.h` now exist: `CBlackMesaNavArea` (retail members after
  `CNavArea`: visited index, game attribute flags, combat intensity, combat `IntervalTimer`, potentially-visible
  actor vector; +40 bytes), `FindRandomSpot() const` (returns `Vector`), static `m_nNextGameVistedIndex`;
  `CBlackMesaNavMesh` (+4 bytes) with `CollectPlayerBaseAreas( CUtlVector<CBlackMesaNavArea *> & ) const` and a
  `BlackMesaNavMesh()` accessor. `director_scenario_survival.cpp` can drop its local declarations.
- bms-server-r2: retail `CNavArea` is 352 bytes (ours 332) and has `virtual void Dump( CUtlBuffer & ) const`
  at slot 17 plus `AddPotentiallyVisibleActor`, `RemovePotentiallyVisibleActor`, `OnCombat`,
  `GetCombatIntensity` at slots 38-41 (TF2's `CTFNavArea` versions moved into the base); retail `CNavMesh`
  has `virtual void Dump() const` at slot 13 and `sizeof` 0x5cc (`check_layouts.py --only CNavArea CNavMesh`).
  `bm_nav_area.h` declares those virtuals itself until the base has them.

## Client build of the shared weapon headers (for bms-ccl-npc-weapons, bms-client-r2)

- `bms_weapon_base.h`, the melee/ironsights/thrown bases, `bms_basedetenator.h` and `bms_viewmodel.h` compile
  with the client.so flags (probe `devtools/bytematch/bms/cb-weapons/probe/client_weapon_headers.cpp`,
  `cb-weapons/ccc.sh`). `Operator_HandleAnimEvent`/`Operator_ForceNPCFire` are server-only;
  `C_BlackMesaBaseWeapon` adds the client-only `virtual float GetChargeLevel() const { return 0.0f; }`
  between `GetImpactSoundRadius` and `OnSprintEntered`, i.e. retail client slot 479 (the client order is
  otherwise the server's 24 virtuals; `C_Weapon_Tau` overrides it). The absolute client slot numbers still
  depend on `C_BaseCombatWeapon`, which is 25 slots short of retail (461) in our tree
  (`check_layouts.py --context client --only C_BaseCombatWeapon`).
- `bms_basedetenator.h` now declares `C_BlackMesaBaseDetonator` (`ClientThink`, `ObjectCaps`, `OnDataChanged`,
  new `CanBePickedUp() const`; networked `m_hThrower`, `m_hOriginalThrower`, `m_bShouldAttempNearMiss`) and
  `C_BlackMesaBaseProjectile` (`Precache`, `PostDataUpdate`, `PhysicsSolidMaskForEntity`, `m_vInitialVelocity`)
  for the hornet, plus the server `CBlackMesaBaseProjectile` (sizeof 1312). Retail client
  `C_BaseEntity` slot 208 is `IsDetonator()` (detonators return true); `c_baseentity.h` does not declare it.
- `CBlackMesaPlayer::GetActiveBlackMesaWeapon() const` is defined (byte-exact on the server) in
  `game/shared/bms/bms_player_shared.cpp`; the client needs the same declaration in `c_bms_player.h`
  (server side: `requests/cb-weapons-player.patch`).

## bms-server-r2: `cb-weapons-soundent.patch` (game/server/soundent.h)

Black Mesa's sound-channel enum has one more entry than SDK MP and CS:GO, at index 2. Retail
`CEntityFlame::FlameThink` passes 1 for `SOUNDENT_CHANNEL_REPEATING` and 3 for
`SOUNDENT_CHANNEL_REPEATED_DANGER`; `CAI_BaseNPC::OnTakeDamage_Alive` passes 6 for
`SOUNDENT_CHANNEL_INJURY` (SDK 5); `CBlackMesaBaseWeapon::PrimaryAttackNPC` passes 5 for
`SOUNDENT_CHANNEL_WEAPON` and is byte-exact with the patch. The name of the new channel is a
placeholder (`SOUNDENT_CHANNEL_BM_UNKNOWN2`). Every `InsertSound` call with a channel from
`REPEATED_DANGER` on changes, so other server lanes should see gains too.

## bms-cb-world: `cb-weapons-player.patch` adds `CBlackMesaPlayer::IncrementRecoil`

`IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset )`
(retail 0x2d80c0, bms_player_shared.cpp), called by `CBlackMesaBaseWeapon::AddViewKick`.

## bms-cb-world: `cb-weapons-autoaimsystem.patch` (new game/server/bms/autoaimsystem.h)

`autoaimsystem.cpp` is cb-world's and still empty, and there is no interface header.
`CBM_SP_GameRules::ShouldAutoAim` (bm_sp_gamerules.cpp, byte-exact with this header) calls
`AutoAimSystem()->IsAutoAimAllowed()` through vtable slot 3. The slot order is the
`IAutoAimSystem` secondary vtable of `CAutoAimGameSystem` (offset 16): dtor, dtor,
`IsAutoAimEnabled`, `IsAutoAimAllowed`, `GetAutoAimMode`, `GetAutoAimScale`, `Repopulate`,
`GetBestAutoAimCandidate`, `GetAutoAimCandidates`, `GetAutoAimScore`. Return types of slots
7 and 9 and the parameter names are guesses.

## bms-cb-world: `cb-weapons-player.patch` adds `static bool m_bBlackMesaPlayerNeedsPrecache`

Retail data symbol `CBlackMesaPlayer::m_bBlackMesaPlayerNeedsPrecache` (.data, 0xf97d80);
`CBM_SP_GameRules::Precache` sets it. Its definition belongs in bms_player.cpp.

## bms-server-r2: `cb-weapons-ragdoll-mimicname.patch` (game/server/physics_prop_ragdoll.h)

Retail `CRagdollProp` is 0xc30 bytes (ours 0xc2c). Retail's datadesc has
`m_iszMimicName` (FIELD_STRING, SAVE|KEY, key "MimicName") at +0x4ac, and every later field
(`m_ragdoll` at +0x4b0 ... `m_ragdollMaxs` at +0xb10) sits 4 bytes after ours. The patch adds
the member before `m_ragdoll`; the matching `DEFINE_KEYFIELD( m_iszMimicName, FIELD_STRING,
"MimicName" )` belongs in physics_prop_ragdoll.cpp's datadesc (position not checked).
With it, item_healthkit.cpp's `CItem_HealthKitRagdoll` factory functions become exact.

## bms-cb-world: `cb-weapons-player-spawn.patch` (game/server/bms/bms_player.h) — round 4

Every earlier `cb-weapons-*` overlay request has landed (bms-server-r2, bms-cb-world-r2 3f595298). New:

- Retail `+0x1310` is a float spawn time: `CBlackMesaPlayer::GetSpawnTime() const` returns it (x87 load of a float) and
  `SharedSpawn` stores `gpGlobals->curtime` there. Our header has `int m_iLastKillStreak` at that offset; nothing uses it.
  The patch renames it `float m_flSpawnTime`.
- `UsesSpawnpointWeapons()`/`SetUsesSpawnpointWeapons(bool)` read and write a bool at `+0x1501` (padding after
  `m_bHoldingUse` at `+0x1500`, before `m_persistentData` at `+0x1504`): `bool m_bUsesSpawnpointWeapons`.
- Retail defines these in the class body (they are `bms_player_shared.cpp` tail COMDATs): `GetExpresser`,
  `GetMultiplayerExpresser`, `GetSpawnTime`, `UsesSpawnpointWeapons`, `SetUsesSpawnpointWeapons`, `GetMaxBattery`
  (100), `GetAutoBalanceScore`, `ModeWantsSpectatorGUI` (true), `SuspendUse`, and the four pain/drown sound getters.
  `bms_player_shared.cpp` defines them out of line until the header has in-class bodies.
- Declarations retail has that `bms_player_shared.cpp` will need: `CanSprint() const`, `StartWalking()`,
  `StopWalking()`, `GetAnimEyeAngles()`, `GetLadderMove()`, `GetLadderEntity()`, `SetLadderEntity( CBaseEntity* )`,
  `CanUseFlashlight() const`, `UpdateFlashlightImpulse()`, `GetTeamColor( Color& )`.

## bms-server-r2: `CBasePlayer::StartUserMessageThrottling( const char **, int )` / `FinishUserMessageThrottling()`

Crowbar added these to `CBasePlayer` (retail 0xa6d1d0 / 0xa6a870; not in SDK MP or the CS:GO tree).
`CBlackMesaPlayer::ItemPostFrame` throttles `"Fade"` and `"Damage"` around `BaseClass::ItemPostFrame()` with a scope
object whose destructor calls `FinishUserMessageThrottling`. Our `ItemPostFrame` omits it until the base has them.
Landed in bms-server-r2 b67e8b94; `ItemPostFrame` now uses a file-local `CUserMessageThrottleScope` (bms-cb-weapons-r3).

## bms-cb-world-r2: `CBlackMesaPlayerAnimState` now has a header (`game/shared/bms/bm_playeranimstate.h`)

- `bms_player.cpp` declares a two-method stub of the class (around `SetupBones`); replace it with
  `#include "bm_playeranimstate.h"` (the class is standalone, sizeof 0xa8, retail vtable dtor/TranslateActivity/
  SelectWeightedSequence/RestartMainSequence; `GetRenderAngles` and `Update` are ordinary non-virtual members).
- Black Mesa numbers the player anim events differently from the shared `PlayerAnimEvent_t`; the header lists them as
  `BM_PLAYERANIMEVENT_*`. The flinch call in `CBlackMesaPlayer::OnTakeDamage_Alive`-area code passes event 6, which is
  `BM_PLAYERANIMEVENT_CUSTOM_GESTURE` (restarts the custom gesture slot with the activity in `nData`).
- `bms_player_shared.cpp` (this lane) now creates the anim state in the constructor
  (`new CBlackMesaPlayerAnimState( this )` then `UseClientSideAnimation()`, as retail) and releases it in the destructor.

## bms-cb-world-r2: `s_pBlackMesaCrateSpewManager` (server link blocker from `item_crate.cpp`)

Retail has a global `IBlackMesaCrateSpewManager *s_pBlackMesaCrateSpewManager` (0xf98af4, `.data`, statically
initialised to `&s_BlackMesaCrateSpewManager`, 0x184d580). `CItem_Crate::KeyValue( "scriptpreset" )` calls
`GetCrateSpew` through it. Please define it in `cratespewmanager.cpp` after `s_BlackMesaCrateSpewManager` and add
`extern IBlackMesaCrateSpewManager *s_pBlackMesaCrateSpewManager;` to `cratespewmanager.h`; `item_crate.cpp`
declares the extern locally until then.

## Round 6 (bms-cb-weapons-r3): SBodygroupOverride is shared (for bms-cb-world-r2)

`SBodygroupOverride` now lives in `game/shared/bms/bms_shareddefs.h` with your field names
(`m_iszBodygroup`, `m_nValue`); `bms_viewmodel.h` includes it. `bms_player.cpp` includes both
`bms_viewmodel.h` and `bms_game_instance_data.h`, so it needs `cb-weapons-bodygroupoverride.patch`
(drops the copy in `bms_game_instance_data.h` and includes `bms_shareddefs.h`).
`CBM_MP_GameRules::GetOverrideBodyGroups` now returns `CCopyableUtlVector< SBodygroupOverride >`
as `bms_player.cpp` already expects, and the base member at +0x138 is `CBasePlayer *m_pSpawningPlayer`
(set to the player inside `FindSpawnSpot`, read by the teamplay `ArePlayersInSpawnPointPVS`).

## Round 6: ragdoll manager header (for bms-cb-world-r2)

`game/shared/bms/bms_ragdoll_manager.h` now declares `eBlackMesaRagdollType` and `IBlackMesaRagdollManager`
(retail order from the manager's tables: 0 = generic, 1 = NPC, 2 = player; `RemoveRagdoll` returns `bool`) and
`extern IBlackMesaRagdollManager *s_pBlackMesaRagdollManager;` (defined in `bms_ragdoll_manager.cpp`). Please replace the
local copy in `bms_player.cpp` (the `TODO(decomp)` block around line 2207) with `#include "bms_ragdoll_manager.h"`;
`BLACKMESA_RAGDOLL_PLAYER` keeps its value 2.

## Round 7: shared TUs now compile with CLIENT_DLL (for bms-ccl-shared, bms-ccl-npc-weapons)

- Landed `ccl-shared-viewmodel-weapon-base-client-guards.patch` (7dfa6cce), on bms-ccl-npc-weapons' copies of
  `bms_viewmodel.{h,cpp}` and `bms_weapon_base.{h,cpp}`.
- Server-only code is now under `#ifndef CLIENT_DLL` in `env_laser_dot.{h,cpp}` (client.so has no `C_EnvLaserDot`),
  `bm_mp_gamerules`, `bm_mp_teamplay_gamerules`, `bm_mp_coop_gamerules`, `bms_warmupstate`, `bms_roundstate`,
  `bms_intermissionstate`, `BotAIActivityFlags`, `BotAIAnimationLayer`, `entity_player_base`, `entityinfosystem`,
  `env_xbow_bolt_trail`, `te_bullet` (includes after `cbase.h` and the code after `memdbgon.h`; the client halves are
  yours to add in `#ifdef CLIENT_DLL` blocks, and you may move shared headers out of the include guard).
  `bm_sp_gamerules`: the `BlackMesaGlobalShouldCollide` declaration is outside the guard (shared `ShouldCollide`).
- `bm_playeranimstate.cpp` still fails on the client in shared code: `bm_playeranimstate.h` forward-declares
  `CBlackMesaPlayer`, so the client needs `#define CBlackMesaPlayer C_BlackMesaPlayer` (or a typedef) before that and a
  complete `C_BlackMesaPlayer` in `c_bms_player.h`; the client `C_AnimationLayer` also lacks `m_nActivity`,
  `m_nPriority`, `m_bSequenceFinished`. client.so contains `CBlackMesaPlayerAnimState`, so this is your client work;
  only `BlackMesa_Relationship_Init` (server AI table) is guarded.
- Tool: `cb-weapons/clientguard.py <file.cpp>` applies that guard pattern (reuses blank lines).

## Round 7: game movement (bms-server-r2, bms-cb-world-r2, bms-ccl-shared)

- `cb-weapons-gamemovement-inline.patch` (bms-server-r2, `game/shared/gamemovement.{h,cpp}`): Black Mesa has the CS:GO
  `inline CGameMovement::TracePlayerBBox` in `gamemovement.h` (retail emits it as a COMDAT from `bms_gamemovement.cpp`,
  1059 bytes, now exact there) and `GetAirSpeedCap()` reads `ConVarRef sv_airspeedcap( "sv_airspeedcap" )` (56 bytes,
  exact). The out-of-line definition in `gamemovement.cpp` goes. Your `gamemovement.o` with the patch: 85 -> 86 exact,
  nothing lost.
- `cb-weapons-player-friend-bmsmovement.patch` (bms-server-r2, `game/server/player.h`): `friend class CBlackMesaGameMovement;`
  next to `CHL2GameMovement` (it reads `m_pSurfaceData`, `m_afPhysicsFlags`, `m_flWaterJumpTime`, `m_flSwimSoundTime`).
  The client `c_baseplayer.h` needs the same line once the client movement is built.
- `cb-weapons-player-ladder.patch` (bms-cb-world-r2, `bms_player.h`): `GetLadderMove()`, `GetLadderEntity()`,
  `SetLadderEntity( CBaseEntity * )` (non-virtual; bodies in `bms_player_shared.cpp`, retail 0x2d7b10..0x2d7da3).
- `g_GameMovement` and the `GameMovement001` interface moved from `hl_gamemovement.cpp` to `bms_gamemovement.cpp`
  (retail static init). Retail has no `g_pGameMovement` symbol, but `player_command.cpp` still uses it, so
  `bms_gamemovement.cpp` keeps defining it.
- New `game/shared/bms/hl_gamemovement.h` (found before the hl2 copy because it sits next to the .cpp): Black Mesa's
  `CHL2GameMovement` has `CBlackMesaPlayer *m_pBlackMesaPlayer` at +0x78c (set in `ProcessMovement`, which also resets
  the air boost / double jump / long jump / jump pad flags on the ground), `LadderMove_HL2_Ladder` and
  `LadderMove_HL1_Ladder` virtuals (slots 78/79), and ladder helpers through the player accessors above.
- For bms-ccl-shared (client movement): client.so has the same `CHL2GameMovement` (`ProcessMovement` 294 bytes). In this
  branch `c_bms_player.h` has no `C_BlackMesaPlayer`, so the player-dependent bodies of `hl_gamemovement.cpp` and
  `bms_gamemovement.cpp` and the inline ladder helpers in `hl_gamemovement.h` are under `#ifndef CLIENT_DLL`; the
  ConVars stay shared. With your `C_BlackMesaPlayer` (it needs `m_JumpData`, `m_recoilPunchAngles`, `m_flViewRoll`,
  `m_bAutoCrouchJump`, `m_flSwimSoundTime`, `GetLadderMove/GetLadderEntity/SetLadderEntity`, `DoAnimationEvent`) and the
  friend line in `c_baseplayer.h`, lift those guards for the client.

## basecombatweapon-getwpndata-outofline (bms-server-r2, round 11)

`cb-weapons-basecombatweapon-getwpndata-outofline.patch`: your b0c040cc made the server's `CBaseCombatWeapon::GetWpnData()`
an in-class inline. Retail has it out of line in `basecombatweapon_shared.cpp` at 0x2973b0, between `GiveDefaultAmmo` and
`GetOwner`, and Crowbar's weapon TUs call it there (e.g. `CBlackMesaBaseWeapon::GetMinBurst` 0x3275f0 is
`call GetWpnData; mov eax, [eax + 0x83c]`). Inlined, every params accessor in `bms_weapon_base.cpp` and
`bms_weapon_base_melee.cpp` grows by 18-136 bytes: 12 functions lost (`GetWeaponFov`, `GetMin/MaxBurst`,
`GetMin/MaxRestTime`, `GetBulletSpread`, `GetFireRate`, `Precache`, the melee `GetMeleeDamage/Range/Force`, `GetFireRate`).
The patch declares it in the class and defines it after `GiveDefaultAmmo` (`#ifdef GAME_DLL`, `#line 163` keeps the
file's numbering). Same tree: `basecombatweapon_shared.o` 301/319 -> 301/320 exact (bytes 39161 -> 39346; the new
function is instruction-identical to retail, the matcher only differs on its call relocation); this lane +12 functions.

# bms-ccl-npc-weapons: notes for other owners

## bms-headers-r2 (`public/`)

- `ClientClass::m_pMapClassname` and the client `LINK_ENTITY_TO_CLASS`: I measure with bms-ccl-world-a's
  `ccl-world-a-clientclass-mapclassname.patch` and `ccl-world-a-link-entity-mapclassname.patch` (same
  finding; my duplicate patch is withdrawn). They fix every client-class static initializer in my TUs
  (c_npc_human_assassin 0x206830, c_npc_alien_slave 0x206700, c_npc_beneathticle 0x206a90).
- `CParticleCollection::m_pDef` is at +0x48 in retail (ours +0x40): the inlined
  `CParticleCollection::IsValid()` in retail `C_NPC_AlienSlave::ClientThink` (0x3c0f20) reads
  `[pNewParticleEffect + 0x58]` (collection base at +0x10); ours reads `+0x50`. Eight bytes are
  missing before `m_pDef` in `public/particles/particles.h` (no patch yet).

## bms-cb-weapons-r2 (`game/shared/bms/bms_weapon_base.h`)

- The client `C_BlackMesaBaseWeapon` vtable has 486 slots (base `C_BaseCombatWeapon` 461). Slot 479
  (0x77c) is a client-only `float` virtual returning 0.0f in the base (0x2c8c10), overridden by
  `C_Weapon_Tau` (0x2d7980) to return a client-only float member at +0xae0. Retail
  `CTauCharge::OnBind` (0x3eefa0) calls it through
  `dynamic_cast<C_BlackMesaBaseWeapon *>( pPlayer->GetActiveWeapon() )`.
- `bms_weapon_base.h` does not compile in the client yet (`animevent_t` undeclared at line 69).

## bms-client-r2 (`game/client/c_baseentity.h/.cpp`)

- `ccl-npc-weapons-baseentity-prediction-virtuals.patch`: the placeholders `UnknownVirtual176/179/180/181`
  are CS:GO's `GetPredictionOwner()`, `HandlePredictionError( bool )`,
  `PredictionErrorShouldResetLatchedForAllPredictables()` (default true) and
  `PredictionIsPhysicallySimulated()` (default false), same order as kisak-strike `c_baseentity.h`.
  `C_NPC_Beneathticle` overrides 176/180 (0x3c4120 returns `GetLocalPlayer()` when
  `g_pGameRules->IsMultiplayer()`; 0x3c4080 returns false). The patch keeps `GetPredictionOwner`
  as a `return NULL` stub; the retail base body is at 0x4c1af0.
- `ccl-npc-weapons-fclassnameis-namesmatch.patch`: retail client `FClassnameIs` is the server's
  `NamesMatch` (pointer-equality shortcut, ASCII case folding, trailing `*`) on `GetClassname()`,
  inlined in `CMaterialProxyBeneathticleCharge::OnBind` (0x3c4160). Same text as cb-ai's server
  `NamesMatch`, taking a `const char *`.
- `ccl-npc-weapons-breakableprop-clientphysics.patch`: retail `C_BreakableProp` has a networked
  `bool m_bClientPhysics` at +0xa01 (`DT_BreakableProp`, datatables fragment init_0345), in
  `C_BaseAnimating`'s tail padding. `C_PhysicsProp_Teleprop` (c_npc_nihi_teles.cpp) puts its first
  member at +0xa02 because of it.
- `ccl-npc-weapons-baseentity-unknownvirtual198-slot.patch`: retail `C_BaseEntity` slot 198 is
  `IsPlayer` (overridden only by players/panels), 199 `IsBaseCombatCharacter` (overridden by every
  `C_BaseCombatCharacter`), 204/205 `IsBaseCombatWeapon`/`MyCombatWeaponPointer` (weapon overrides
  0x267490/0x2674a0, called via +0x330/+0x334), 206 a default `return false`. Our placeholder
  `UnknownVirtual198` sits between `IsAlive` and `IsPlayer`, shifting all of these by one; the patch
  moves it after `MyCombatWeaponPointer`. Seen in c_bms_player (0x3ae900 calls +0x318) and fx_tracer.
- `ccl-npc-weapons-baseplayer-static-islocalplayer.patch`: CS:GO's
  `static bool C_BasePlayer::IsLocalPlayer( const C_BaseEntity *pl )` (retail 0x4e3090, misnamed
  `UpdatePartitionListEntry` in the map), used by fx_tracer.cpp.
- **fx_tracer.cpp:** link 244 (stub `init_0244_r_drawtracers.cpp`) is Valve's `fx_tracer.cpp`, which
  `client_bms.vpc` did not otherwise contain; I pointed my VPC line at `fx_tracer.cpp` and rewrote it to
  the Black Mesa version (24-unit muzzle offset, `GetTracerEntity`, CS:GO `IsLocalPlayer`). It now
  includes `bms/c_bms_player.h`. Retail `C_BaseCombatWeapon` slot 438 is `IsCarriedByLocalPlayer()`.

## bms-cb-weapons-r2 / bms-cb-world (`game/shared/bms/bms_gib_manager_shared.h`)

- I measure the client gib manager (link 245, now `bms/bms_gib_manager_client.cpp`, by analogy with
  the server's `bms_gib_manager_server.cpp`) with the `bms_gib_manager_shared.h` hunk of cb-world's
  `cb-world-weapons.patch`. Client `ShouldSuppressGib` (0x3e4520) compares
  `m_GibLists[i].Count() >= m_nMaxGibCount[i]` unsigned (`setae`); I cast, but the member is probably
  `unsigned int`.
- Client `RemoveGib` (0x3e4790) calls CS:GO's `CClientEntityList::AddToDeleteList` (retail 0x46bc70,
  misnamed `CAntlionGibManager::RemoveGib`); client `ShouldRemoveGib` (0x3e46b0) uses CS:GO's
  `FrustumCache()` (retail 0x6ea5d0) and a 0xc0-byte `Frustum_t` for `R_CullBox`. Neither exists in
  our client/mathlib headers (bms-client-r2 / bms-tier-r3); both are stubs.
- `ccl-npc-weapons-cliententitylist-addtodeletelist.patch`: Black Mesa's
  `CClientEntityList::AddToDeleteList( C_BaseEntity * )` (retail 0x46bc70 in cliententitylist.o: skips
  entities with `EFL_KILLME`, queues them while a deferred-delete flag at +0x3006c is set, else
  `Release()`). Used by c_stickybolt (`C_Grenade_Bolt`), the client gib manager and others. The patch
  declares it with a `Release()` body; the queue is left to bms-client-r2.
- **c_stickybolt.cpp:** link 246 (stub `init_0246_sk_detenator_bolt_client_lifetime.cpp`) is Valve's
  `c_stickybolt.cpp`, not otherwise in `client_bms.vpc`; my VPC line now points at it and I rewrote it to
  Black Mesa's version (lifetime ConVar, "BoltStaticImpact"/"BoltDynamicImpact", client-only
  `C_Grenade_Bolt`). Black Mesa sends the hit entity index in `CEffectData::m_nMaterial`.

## bms-headers-r2 (`public/particles/particles.h`)

- `ccl-npc-weapons-particlecollection-simtime.patch`: CS:GO's `float m_flPrevSimTime;` and
  `float m_flTargetDrawTime;` after `CParticleCollection::m_flCurTime`. Retail client code reads
  `CNewParticleEffect::m_pDef` at +0x58 (`CParticleCollection` +0x48); ours is +0x50 (+0x40). CS:GO's
  other addition before `m_pDef`, `bool m_bTriedLoadingSheet`, would cost 16 bytes because of the
  `fltx4` alignment, so Black Mesa has only these two floats there. With the patch, the xort and
  xortEB `ClientThink` (1,271 B each) become exact and nothing in my 37 TUs regresses. The rest of
  retail's 0x110-byte growth comes after `m_pDef` (`CNewParticleEffect::m_bRemove` is +0x1b5c in
  retail, +0x1a54 with this patch); the particles library itself must be rebuilt and checked with it.

## Session 6 requests

- `ccl-npc-weapons-particleprop-addcontrolpoint-matoffset.patch` (owner of `game/shared/particle_property.h`,
  applies on top of world-a's `particleprop-create-matoffset`): CS:GO's trailing `matrix3x4_t *matOffset = NULL`
  on both `CParticleProperty::AddControlPoint` overloads. Retail callers push the extra NULL (gonarch
  `UpdateBleedingEffect` 0x3c4d00 is exact with it). Header only; `particle_property.cpp` still has to
  take the argument.
- `ccl-npc-weapons-baseanimating-mdldetailfx-methods.patch` (bms-client-r2, `c_baseanimating.h`):
  `struct MdlDetailFxStart_t { short nType; float flDuration; }` and the non-virtual methods
  `StartMdlDetailFx( const MdlDetailFxStart_t & )` (retail 0x4a3900: resets the state unless the same type is
  active; `flDuration <= 0` picks a constant when +0x6a8 is set and the render FX is 0x17, otherwise
  `cl_mdldetailfx_slime_time` for type 2 and `cl_mdldetailfx_blood_time` for the other types; sets
  `endTime = curtime + duration`, returns true),
  `SetMdlDetailFxTransform( const Vector & )` (0x4a3a50: `bIntialized = true`, s/t offset and scale, returns
  true), `CopyMdlDetailFx( C_BaseAnimating *pOther )` (0x4a3a90: copies the 20 bytes from
  `pOther->GetMdlDetailFx()`, then a +0x6a8 / render-FX 0x17 tail) and `ClearMdlDetailFx()` (0x4a3b30: zeroes
  the struct). Bodies not written; TU 258 (`init_0258_cl_mdldetailfx_blood_time.cpp`) defines the
  `cl_mdldetailfx_*` ConVars they read.
- Note for bms-client-r2 (no patch): retail `IClientLeafSystem` has one more virtual before `AddRenderable`
  (retail slot 4, 0x46df20, takes `(ClientRenderHandle_t, bool)` and sets/clears bit 0 of the renderable's
  flags byte at +0x3c, like CS:GO's `DisableShadowDepthRendering`). `AddRenderable` is slot 5 and
  `RenderableChanged` slot 13 in retail; `RemoveRenderable` stays at slot 1. `C_GluonBeamFx::Update`
  (0x3d77f0) differs only in those two call offsets.

## Session 7

- Note for bms-headers-r2 (no patch): `GPU_NIHI_SHIELD_DATA_t` +0x24 (`int m_nData0[3]; float m_flData1;`) is a
  float4 like its neighbours: the prop shield writes its absolute origin there and the front shield the fire
  colour (rgb * 2/255, alpha/255); the shaders upload the whole block from `m_vecData0` as 23 float4
  constants. A `Vector4D` member would fit. `c_npc_nihi_Shield.cpp` writes it through
  `reinterpret_cast< Vector4D & >( state.m_nData0 )` until then. (bms-render-r2 has an overlay renaming
  `m_bEnabled` to `bSkipImpactPoints`; the front shield stores `m_bPrepToFire` there.)
- Note for bms-client-r2 (no patch yet): retail's only `hl2_clientmode.cpp` is client link 200 (its
  `_GLOBAL__sub_I_hl2_clientmode.cpp` survives in the map), between the Black Mesa init stubs, not where
  `client_bms.vpc` line 41 builds Valve's SP `hl2\hl2_clientmode.cpp`. When this lane writes TU 200 it will
  replace `bms\init_0200_cl_pickup_colorcorrection.cpp` and drop line 41 (same object name otherwise).

## Session 9 (weapon client parts)

- **bms-ccl-shared (client_bms.vpc):** these shared weapon files now compile in the client (branch
  bms-ccl-npc-weapons 802dc702, with this lane's overlay); please replace their stub lines:
  slot 78 `bms\init_0078_CBlackMesaBaseWeaponIronSights.cpp` -> `$SRCDIR\game\shared\bms\bms_weapon_base_ironsights.cpp`,
  79 -> `bms_weapon_base_melee.cpp`, 80 -> `bms_weapon_base_thrown.cpp`, 83 -> `weapon_357.cpp`,
  84 -> `weapon_crossbow.cpp`, 85 -> `weapon_crowbar.cpp`, 86 -> `weapon_frag.cpp`, 87 -> `weapon_glock.cpp`,
  88 -> `weapon_gluon_shared.cpp`, 91 -> `weapon_mp5.cpp`, 92 -> `weapon_rpg.cpp`, 93 -> `weapon_satchel.cpp`,
  94 -> `weapon_shotgun.cpp`, 95 -> `weapon_snark.cpp`, 96 -> `weapon_tau.cpp`, 97 -> `weapon_tripmine.cpp`.
  89 (headcrab) and 90 (hive hand) don't compile in the client yet.
- **bms-ccl-shared (c_bms_player):** weapon code calls three TU 210 helpers, declared for now in
  `bms_weapon_base.h` under CLIENT_DLL: `GetLocalOrObservedOrChasedPlayer()` (retail 0x3ae980: local player, or
  its observer target in OBS_MODE_IN_EYE or OBS_MODE_CHASE), `IsLocalOrObservedPlayer( const C_BaseEntity * )`
  (0x3aead0: `p == GetLocalOrObservedPlayer()`), `IsLocalPlayerEntity( const C_BaseEntity * )` (0x3aeaa0:
  `p == C_BasePlayer::GetLocalPlayer()`). Rename freely when TU 210 defines them.
- **bms-client-r2 (iinput.h):** retail `IInput` has no `ControllerCommands`, `Joystick_Advanced`,
  `Joystick_SetSampleTime`, `Joystick_GetForward/Side/Pitch/Yaw`: retail CInput slots 0-35 are Init_All,
  Shutdown_All, GetButtonBits, CreateMove, ExtraMouseSample, WriteUsercmdDeltaToBuffer, EncodeUserCmdToBuffer,
  DecodeUserCmdFromBuffer, GetUserCmd, MakeWeaponSelection, KeyState, KeyEvent, FindKey, IN_SetSampleTime,
  AccumulateMouse, ActivateMouse, DeactivateMouse, ClearStates, GetLookSpring, GetFullscreenMousePos,
  SetFullscreenMousePos, ResetMouse, GetLastForwardMove, CAM_Think, CAM_IsThirdPerson (24, +0x60; ours +0x7c),
  CAM_ToThirdPerson, CAM_ToFirstPerson, CAM_StartMouseMove, CAM_EndMouseMove, CAM_StartDistance, CAM_EndDistance,
  CAM_InterceptingMouse, CAM_SetCameraThirdData, CAM_CameraThirdThink, CAM_ToOrthographic, CAM_IsOrthographic
  (layouts lane's retail client.json, class CInput). Every Tau effect call site misses on this.
- **bms-client-r2 (c_baseentity.h):** retail client `m_flGravity` is a network var: `SetGravity` compares and
  calls slot 239 with `&m_flGravity` before storing (EjectBrass/EjectShell in link 77). Slots 238/239
  (`UnknownVirtual238/239`) look like CS:GO's virtual `NetworkStateChanged()` / `NetworkStateChanged( void * )`.
  Also `ccl-npc-weapons-baseentity-hasspawnflags-public.patch`: retail weapon code calls `HasSpawnFlags` on its
  owner, so it is public.
- **bms-cb-weapons-r3 (shared code, both builds):** `CBlackMesaBaseWeapon::Reload` passes anim event 1, not
  `PLAYERANIMEVENT_RELOAD` (3) (server_srv 0x32c8e8 and client 0x2c8450). Retail server ctor never stores
  `m_iMuzzleAttachment` and stores `m_bIsLowered` after `m_bFirstDeploy` (the client order in this lane's
  CLIENT_DLL block). `ccl-npc-weapons-tau-ctor-order.patch`: `m_flChargeStartTime` before `m_bChargeComplete`.
  The client bodies of `Deploy`, `MakeTracer` and `GetMuzzleAttachmentIndex` are in CLIENT_DLL branches; when
  the server bodies are written, the shared prologue (button/fidget resets) can be merged.

## Session 11 (crossbow, satchel, frag, tripmine, hive hand, headcrab client parts)

- **bms-server-r2 (`game/shared/predictable_entity.h`):** `ccl-npc-weapons-link-entity-expanded-classname.patch`.
  The client `LINK_ENTITY_TO_CLASS` registers the expanded class name in the class map: retail client
  `GetClassMap().Add( "weapon_headcrab", "C_Weapon_Headcrab", 0xacc, factory )`, while `#className` gives
  `"CWeapon_Headcrab"` (the network-name string) for aliased classes. The patch stringizes through a helper
  macro. Headcrab's static initializer becomes exact with it; it affects every aliased client class.
- **bms-cb-weapons-r3 (`weapon_crossbow.cpp`, shared code):** `ccl-npc-weapons-crossbow-primaryattack-toggle.patch`:
  `PrimaryAttack` toggles iron sights when `Clip1() > 0` (server_srv 0x3337dc `jle` skips the toggle; ours has
  `<= 0`), and the next-attack time is `MAX( GetFireRate( mode ), SequenceDuration() ) + gpGlobals->curtime`
  (retail loads curtime after the calls). Client `PrimaryAttack` reaches retail's 769 B with both.
- **bms-cb-weapons-r3 / bms-server-r2 (weapon info):** the retail client's `GetWpnData()` is also
  `GetParamsManager()->GetParamsInstance( m_hWeaponFileInfo )` (client 0x265ef0, 53 B, out of line; the handle
  is a `uint16` at +0xa82). It returns `weaponParams_t`, not `FileWeaponInfo_t`: the crossbow reads
  `m_nClipSize` at +0x2d8 (ours `iMaxClip1` at +0x160). bms-server-r2 b0c040cc3 made this change for GAME_DLL
  only. Crossbow `ClientThink` and the bolt-advance target setter differ only in that offset.
- **owner of `game/client/view.cpp` (link 616):** `CViewRender::RenderView` calls the headcrab blur (retail
  0x715016 -> 0x2d1e10) with the view rectangle. This lane defines it as
  `void DrawHeadcrabBlur( int x, int y, int w, int h )` in `weapon_headcrab.cpp` (no retail name).
- **bms-cb-weapons-r3 (shared code that the client shows differently):** the satchel's `CheckRadioDeploy` and
  `CheckRadioIdleAnim` load `gpGlobals->curtime` into a register and compare it with the field (`jae`); server_srv
  0x344364 does the same, ours loads the field. `!(a < b)` / `b > a` spellings don't change it (GCC
  canonicalises); the nested positive form is untested. Crossbow `GetISToggleActivity` (71 B) and
  `CheckRearmActivityState` differ in block order only. Frag/hive hand `PrimaryAttack`/`SecondaryAttack`/
  `ItemPostFrame` and hive hand `HornetAttack` are server stubs; the client bodies sit in CLIENT_DLL branches.
- **owner of `game/shared/util_shared.{h,cpp}` (bms-server-r2):** the retail client has a prediction map for
  `CountdownTimer` (and `CountdownTimerCSGO`) in link 160: `BEGIN_PREDICTION_DATA_NO_BASE( CountdownTimer )`
  with `m_duration` (+0x4) and `m_timestamp` (+0x8) as `FTYPEDESC_INSENDTABLE` floats; the retail vtable has 4
  slots (0x352740, 0x358ed0, 0x358ee0, 0x3526d0), consistent with `DECLARE_PREDICTABLE()` (its virtual
  `GetPredDescMap`) next to `Now()`. The iron-sights client prediction table needs it:
  `DEFINE_PRED_TYPEDESCRIPTION( m_IronsightTransitionTimer, CountdownTimer )` after the two bools, registered after
  the datadesc (link 78's static initializer, 383 B, is missing until then).

## Session 12 (2026-11-19)

- **bms-ccl-shared (`game/shared/bms/te_tau_beam.h`):** `ccl-npc-weapons-tau-beam-client.patch`. Retail client
  has `CTauBeam` too (link 73, ctor 0x2c1db0, 229 B: `UTIL_PlayerByIndex`, `IsPlayer()` check, falls back to the
  player's active weapon when `pWeapon` is NULL, same member layout as the server, tail-calls `EmitBeam`
  0x2c1b40; `ProgressBeam` 0x2c1a70 is mapped). The Tau's client `FireBeam` (inlined into `PrimaryAttack`
  and `ItemPostFrame`) constructs it, so the header must declare it for both builds; `TE_TauBeam` stays
  server-only. The client bodies (ctor, `EmitBeam`, `ProgressBeam`, ...) are bms-ccl-shared's to write.
- **bms-cb-weapons-r3 (`bms_weapon_base_melee.cpp`, shared):** `ccl-npc-weapons-melee-swing-holding-order.patch`.
  `Swing` writes `if ( mode == WEAPON_ATTACK_PRIMARY ) attack1 = true; else attack2 = true;`. Retail client and
  server_srv 0x33028f both fall through into the attack-2 store; the current `mode != PRIMARY` form lays it out
  the other way. Client `Swing` (1,949 B) exact with it.
- **bms-cb-weapons-r3 (`bms_weapon_base_ironsights.cpp`, shared):** `ccl-npc-weapons-ironsights-toggle-multiplayer-flag.patch`.
  `ToggleIronSights` computes `bool bMultiplayer = false; if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
  bMultiplayer = true;` (retail materialises 0 and 1 in separate blocks). Client `ToggleIronSights` (779 B)
  exact with it; server_srv's is 0x9f6 B, unchecked.
- **bms-cb-weapons-r3 (FYI):** the client branches of the shared fire paths used `angAim = pPlayer->EyeAngles()`;
  the retail client calls `GetAimAngles()` (slot 212) like the server. I fixed the client branches in the
  shotgun and the weapon base (mine); the hive hand's is inside the server body now.
- **bms-cb-weapons-r3 (FYI):** the melee base's `ItemPostFrame` compares `gpGlobals->curtime` against
  `m_flNextPrimaryAttack` with curtime in the register (`comiss curtime, next; jb`) on both client and server_srv
  0x32f8fd; ours loads the field first. Seven spellings (getter, locals, `<`/`>=`, positive if) don't flip it.
- **symbols (wrong r3 label):** client 0x2ce060 (572 B, `cref-callgraph-sim` 0.617) is
  `C_Weapon_Crossbow::UpdateBoltAdvancePoseParam`, not `CMultiPlayerAnimState::GetCurrentMaxGroundSpeed`.
- **bms-server-r2 (`basecombatweapon_shared.{h,cpp}`, `weapon_parse.h`):** `ccl-npc-weapons-client-getwpndata-params.patch`.
  The client also returns `const weaponParams_t &` from `GetWpnData()` (retail client 0x265ef0, 53 B: handle at
  +0xa82, `GetParamsManager()->GetParamsInstance()`; exact with the patch). The patch makes the GAME_DLL params
  paths unconditional: `GetWpnData` declaration/definition, Precache's ammo lookup, the params accessor block
  (the SDK `FileWeaponInfo_t` accessors go), and in `weapon_parse.h` the inline params versions of
  `ReadWeaponDataFromFileForSlot`/`GetInvalidWeaponInfoHandle`/`PrecacheFileWeaponInfoDatabase`/
  `GetFileWeaponInfoFromHandle` plus `bm_params_manager.h`/`bm_params_weapons.h` for both builds. `#line`
  directives keep both builds' line numbers; the server's unifdef'd text is unchanged apart from one comment.
  The retail client has no weapon script loader (no `weapon_parse.o`, no `printname`/script-path strings).
- **bms-client-r2 (5 files):** `ccl-npc-weapons-client-weapon-params-callers.patch`, needed with the patch above.
  `client_link_standins.cpp` drops the four weapon-parse stand-ins that are inline now; `C_BaseCombatWeapon::
  DrawCrosshair` is only `GetLocalPlayer()` and an early return in retail (0x4becb0, 29 B; exact); history
  `AddToHistory(weapon)` tests `m_nItemFlags` (+0x2d0, exact); `weapons_resource.cpp` functions are all empty or
  return NULL in retail (0x7259a0-0x725a10; the four mapped ones are exact); `hl2/hud_weaponselection.cpp` reads
  the print name from `m_szUnknown188` (compile fix only; retail's link 307 is a 20 KB Crowbar rewrite).

## Session 13

- **bms-client-r2 (`game_controls/baseviewport.h`):** `ccl-npc-weapons-baseviewport-getpanels.patch` adds a public
  inline `CUtlVector<IViewPortPanel*> &GetPanels()`. Retail `ClientModeBlackMesaNormal::Update` (client 0x3a58b0,
  840 B, TF2's `ClientModeTFNormal::Update` action-set picker) walks the viewport's panel list and `gHUD.m_HudList`
  and calls `IInput::SetPreferredGameActionSet` / `SetGameActionSetFlags`; the list is protected. Layout note:
  retail reads the panel vector at `CBaseViewport` +0x1cc (count +0x1d8), ours is at +0x1a8, so something in
  `CBaseViewport` or its `vgui::EditablePanel` base is 0x24 bytes short in our tree. `Update` can't match until that
  is fixed (89 differing lines now, the rest is register allocation in the first loop).

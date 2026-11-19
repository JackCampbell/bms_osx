# Requests from bms-cb-ai (bms-cb-ai-r3, continuing bms-cb-ai-r2)

Patches in this directory are applied as an uncommitted overlay by
`devtools/bytematch/bms/cb-ai/overlay.sh` for this lane's measurements (together with
`server-r2-*.patch`). All of them apply on top of bms-server-r2 a3153c00.

## bms-tier-r2 (merged)

- The ConVar virtual getters, `CUtlRBTree`/`CUtlMemory` and the 108-byte `CTakeDamageInfo` that the first
  round requested are in bms-tier-r2 / bms-server-r2; the old request patches were removed.
- Still different from retail (tier1 templates): `CUtlMemory<T, unsigned short>::Grow` (block layout of
  the index overflow check), `CUtlMemory<int,int>::Grow` gets inlined into `CUtlVector::AddToTail` (retail
  calls it out of line), CUtlRBTree constructor store order and `Find` keeping the index in a 16-bit stack
  slot. Examples: `BehaviorTreeNodeSafePointerSaveRestoreOperations()`,
  `CBehaviorTreeNodeSafePointerSaveRestoreOperations::FindFactory`, `CBehaviorTreeNodeNPCInterrupter::AppendCondition*`.

## bms-headers-r2

- Landed and removed: `cb-ai-const-mp-flags.patch`, `cb-ai-cond-hear-grenade.patch`,
  `cb-ai-takedamageinfo-float64.patch`.
- `cb-ai-debugoverlay-persist.patch` (`public/engine/ivdebugoverlay.h`): retail
  `NDEBUG_PERSIST_TILL_NEXT_SERVER` is 0.01023f, the CS:GO value (`CBlackMesaDirector::DebugDraw`,
  `CDirectorScenarioSurvival::DebugDraw` pass 0x3c279bbb).

## bms-server-r2

- `cb-ai-ai_hint-mini-hint-types.patch` (`game/server/ai_hint.h`, `ai_hint.cpp`): Crowbar's hint types 1200-1208,
  `HINT_MINI_BOSS_NODE` .. `HINT_MINI_NIHILANTH_AIR`, and their nine `g_pszHintDescriptions` rows. Read from retail
  `g_pszHintDescriptions` (35 rows; ours has 26; each new description string is the enum name). Users still
  write the numbers: `CAI_TauntBehavior` 1200 (local `HINT_GARGANTUA_TAUNT`), `npc_apache` 1200, `npc_nihilanth`
  1203/1207/1208; they switch to the names once this lands. Applies to bms-server-r2 92020e9f.
- `cb-ai-squadmanager-onsquadsinitialized.patch` (`game/server/ai_squad.h`, `ai_squad.cpp`): Black Mesa's
  `CAI_SquadManager::OnSquadsInitialized()` (retail 0x50ae80, right after `DeleteAllSquads`): for every squad, every
  live member gets `CAI_BaseNPC::OnSquadInitialized()` (slot 545, already declared). Called once per level by
  `CSquadManagerSystem::FrameUpdatePostEntityThink` (this lane, exact with the patch; it doesn't link without it).
  Ours is 144/144 bytes: only the inner loop's exit compare has its operands swapped (retail `cmp 0x48(%edi), %esi;
  jge`); `Count() > i`, `FOR_EACH_VEC` and indexing twice all give the same. Applies to bms-server-r2 92020e9f.
- `cb-ai-util-entityplacementtest-decl.patch` (`game/shared/util_shared.h`): declares Crowbar's
  `bool UTIL_EntityPlacementTest( CBaseEntity *, const Vector &vOrigin, Vector &outPos, bool bDropToGround,
  unsigned int mask, ITraceFilter *pFilter, float flZTolerance )` (retail 0x3e0000, 2,415 bytes, in
  `util_shared.cpp` after `UTIL_DropToGround`; the CS/DOD gamerules `EntityPlacementTest` with a mask, filter and
  Z tolerance). `CBlackMesaDirector::GenerateSpawnLocation` calls it as `( pEntity, spot, vecOrigin, false,
  MASK_NPCSOLID, NULL, 0.03125f )`. Only the declaration: the definition is still unwritten in `util_shared.cpp`
  (link blocker for server.so until it is). Applies to bms-server-r2 92020e9f.
- `cb-ai-debugoverlay-screentextline.patch` (`game/shared/debugoverlay_shared.h`): declares Black Mesa's
  `NDebugOverlay::ScreenTextLine( float x, float y, int line, const char *, int r, int g, int b, int a,
  float duration )` (retail `_ZN13NDebugOverlay14ScreenTextLineEffiPKciiiif`, 119 bytes). Its body calls
  `IVDebugOverlay` slot 7 (`+0x1c`) with `( x, y, line, duration, r, g, b, a, text )`: the CS:GO-era
  `AddScreenTextOverlay` overload with a line offset, which our `ivdebugoverlay.h` doesn't have
  (bms-headers-r2 / bms-engine-r3 for the interface, bms-server-r2 for the definition).
- `CBaseEntity::m_spawnflags` is a network variable in retail: `RemoveSpawnFlags` inlined in
  `CAI_BaseZombie::OnStateChange` goes through the change-accessor path (`NetworkStateChanged` on +0x114).
  No patch yet; measured cost here is one zombie function.
- `cb-ai-nextbot-mybotaipointer.patch`: `NextBotCombatCharacter` has a new virtual
  `MyBotAIPointer() const` at slot 344 (before `Ignite(float, CBaseEntity*)`).
- Committed on bms-cb-ai-r2 at the coordinator's request (no longer a request patch): Black Mesa's shared
  `Animevent` enum in `game/shared/eventlist.h` (retail `EventList_RegisterSharedEvents` order = enum
  values: seven client events after `AE_RD_ROBOT_POP_PANELS_OFF`, `AE_ZOMBIE_ATTACK_RIGHT` (0x33) ..
  `AE_ZOMBIE_POPHEADCRAB` (0x40) before `AE_TAUNT_*`, `AE_CL_REMOVE_PARTICLE_EFFECT` last) and
  `animevent_t::Event()` in `game/shared/npcevent.h` (16-bit id at +2 when `type & AE_TYPE_NEWEVENTSYSTEM`).
  Registration in eventlist.cpp still needs the same entries (flags not recovered). Note for the NPC
  lanes: retail `HandleAnimEvent` bodies read the id once (`int nEvent = pEvent->Event();` then an
  if-chain on `nEvent`); that made the zombie's exact.
- `cb-ai-cond-hear-grenade.patch`: `COND_HEAR_GRENADE` (0x3c) after `COND_HEAR_SPOOKY`; every later shared
  condition moves up by one (retail `CAI_BaseNPC::InitDefaultConditionSR` ids).
- (Withdrawn: the earlier `cb-ai-behaviorhost-debugflag.patch`. The unused byte at 0xe55 is
  `CAI_BaseZombie`'s own schedule loader: its `DEFINE_CUSTOM_AI` is the first member.)
- `cb-ai-behaviorhost-no-debugflag.patch`: bms-server-r2 d8689950 applied the withdrawn request anyway
  (`m_fDebugInCreateBehaviors` outside `#ifdef DEBUG`). It moves every `CAI_BehaviorHost<>` subclass's
  members by one byte: retail `m_fIsTorso` is at 0xe56, ours 0xe57, and `ai_basezombie.cpp` drops from
  94 to 59 exact functions. Please put the `#ifdef DEBUG` back. (The copy committed in dbbd03b0 was an
  empty file; fixed after the drive outage.)
- `cb-ai-detonator-damage-radius.patch` (for the owner of `game/shared/bms/bms_basedetenator.h`):
  `GetDamageRadius`/`SetDamageRadius` and `GetDetenatorID` inline accessors. The copy committed in
  9680b935 deleted the whole header; the fixed patch only adds the three lines. Don't apply the
  9680b935..832ed3b7 version.
- `cb-ai-dmg-flags.patch`: Black Mesa's damage bits from retail `s_damageClassNames` (filters.cpp):
  `DMG_FREEZE` 1<<4 where the SDK has `DMG_VEHICLE`, `DMG_SLOWFREEZE` 1<<22, `DMG_REMOVENORAGDOLL` 1<<23,
  `DMG_PLASMA` 1<<24, unnamed 1<<25, `DMG_DISSOLVE` 1<<26 .. `DMG_BUCKSHOT` 1<<29, `DMG_SNIPER` 1<<30.
  `DMG_PHYSGUN` is not in the table; the patch parks it at 1<<31 (unverified) and aliases `DMG_VEHICLE`
  to `DMG_FREEZE`.
- `cb-ai-namesmatch-inline.patch`: `NamesMatch` and `CBaseEntity::ClassMatchesComplex` are header inlines
  (retail has no `NamesMatch` symbol and emits `ClassMatchesComplex` in baseentity.cpp's COMDAT tail;
  `FClassnameIs` call sites inline the whole compare).
- `cb-ai-ragdoll-submodel-force.patch`: `CreateServerRagdollSubmodel` takes a sixth `const Vector &`
  (mangled name); the zombie passes its velocity (headcrab) or `vec3_origin` (legs). The patch feeds it to
  `InitRagdoll` as the force (unverified).
- `cb-ai-util-entities-partitionmask.patch`: `UTIL_EntitiesInBox`/`UTIL_EntitiesInSphere` take the
  partition mask as a fourth argument (retail passes it to `EnumerateElementsInBox`).
- `cb-ai-util-shared-blood-qangle.patch`: `UTIL_BloodDrips`/`UTIL_BloodImpact` take a trailing
  `CBaseEntity *` (callers pass NULL), and `QAngle UTIL_QAngleFromConVar( ConVar & )` (util_shared.cpp:
  parses the ConVar string into three floats).
- Class_T slots 15/16/20/22/23: nothing in this lane's finished code names them yet.
- `game/server/ai_behavior_fear.h` and `game/server/ai_behavior_rappel.h`: Black Mesa moved and changed
  these classes; the lane's versions are `game/server/bms/ai_behavior_{fear,rappel}.h`. The SDK copies in
  `game/server/` should go once nothing else includes them.

## bms-cb-world

- `game/server/bms/BotAI.h` was created here with the minimal `CBotAI` declaration the bot actions need
  (vtable slots 350-366 in retail order, two unnamed pure virtuals at 350/351, covariant
  `CBotAIBody`/`CBotAILocomotion` getters with `SetAcceleration`/`SetVelocity` at locomotion slots
  104/105). Please take it over (and split the component classes into their own headers).
- `CBlackMesaNavMesh` (`CollectPlayerBaseAreas`) is needed for `CBotSeekAndDestroy::ChooseGoalArea`.

## bms-cb-npc1 / bms-cb-npc2 (base classes now on bms-cb-ai-r2, commit 3e0fc426)

Declarations with retail offsets and sizeof (checked with offsetof probes against the datatables and
the derived factories); virtuals in retail vtable order; bodies are stubs that forward to the base.

| header | class | sizeof | notes |
|---|---|---:|---|
| `ai_basemarine.h` | `CAI_BaseMarine` : `CAI_PlayerAlly` | 0x14a4 | behaviors `m_AssaultBehavior` (0x1188, `CAI_MarineAssaultBehavior`), `m_StandoffBehavior` (nested `CMarineStandoffBehavior`), `m_FollowBehavior`, `m_FuncTankBehavior`, `m_RappelBehavior`, `m_ActBusyBehavior`; `DEFINE_CUSTOM_AI` is last (loader at 0x14a0) |
| `ai_basecolleague.h` | `CAI_BaseColleague` : `CNPC_PlayerCompanion` | 0x1550 | |
| `ai_baseflyer.h` | `CAI_BaseFlyer` : `CAI_BaseAviator<CAI_BaseNPC>` | 0xe68 | |
| `ai_baseswimmer.h` | `CAI_BaseSwimmer` : `CAI_BaseFlyer` | 0xe6c | |
| `ai_basehelicopter.h` | `CAI_BaseHelicopter` : `CAI_BaseAviator<CAI_TrackPather>`, `CTargetMotionEvent` | 0xfb4 | `m_RotorSound` is 20 bytes of storage until bms-cb-world's `dopplereffecthelper.h` is merged |
| `ai_basesentry.h` | `CAI_BaseSentry` : `CAI_BaseNPC` | 0xecc | `DEFINE_CUSTOM_AI` last (loader 0xec8) |
| `ai_baselandvehicle.h` | `CAI_BaseLandVehicle` : `CAI_BlendedNPC` | 0xe68 | aim-cone fields 0xe50-0xe60 unnamed; loader 0xe64 |
| `ai_baseaviator.h` | `template CAI_BaseAviator<BASE>` | base + 0x2c | flight-model virtuals 616-645 (on CAI_BaseNPC) |
| `ai_behaviortreehost.h` | `template CAI_BehaviorTreeHost<BASE>` | base + 0x44 | `BEGIN_BEHAVIORTREEHOST_DATADESC( typedef )` + `DEFINE_BEHAVIORTREEHOST_FIELDS()` emit the instantiation's datamap under the retail typedef name (`CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost`) |

Return types of Black Mesa's brand-new virtuals were read from retail bodies; unverified ones:
`CAI_BaseMarine::ChooseWeapon/SelectModel/SelectWeapon` (void), `CAI_BaseHelicopter::FindNearestCrashPoint`
(`CBaseEntity *`). Unknown fields are named by offset (`m_iUnknown1440`, aviator `m_vecUnknown00` ...).

## bms-cb-npc2 (zombie subclasses)

- `game/server/bms/ai_basezombie.h` declares `CAI_BaseZombie` with the retail layout and vtable
  (new virtuals 651-671; `GetLegsModel`/`GetTorsoModel` pure at 660/661; Black Mesa's `npc_zombie.*`
  sounds are inline defaults). `DEFINE_CUSTOM_AI` comes first (loader 0xe55), `m_fIsTorso` 0xe56,
  sizeof 0xf34, correct on a plain tree. Zombie spawnflag 1<<16 is named `SF_ZOMBIE_NO_HEADCRAB` (name guessed).

## manifest-server

- The `CBehaviorTreeNodeSafePointerSaveRestoreOperations` functions and their CUtlRBTree COMDATs
  (0x57f620-0x5805a0) belong to `behaviortreenode_saverestoreoperations.cpp`, not
  `behaviortreenode_repeatuntilfail.cpp` (they sit between the two TUs' link positions).

## bms-cb-world

- `BotAI.h` (committed, 2f636bc2) includes `BotAIAnimationLayer.h`, which is only staged, not committed,
  in the bms-cb-world worktree. Every TU including `BotAI.h` (six of this lane's `ai_bot_*` TUs, and
  theirs) fails to compile on a branch that merges bms-cb-world. This lane measures with a local copy.

## Delivered to other lanes (committed on bms-cb-ai-r3)

- cb-weapons: `coop/director.h` (`CBlackMesaDirector final`, sizeof 0x11c, `extern IDirector *g_pDirector`),
  interfaces in `coop/idirector.h`.
- cb-npc2: `CAI_BaseAviator<>` constructor (200/1200) and real bodies incl. `UpdateAnimations`;
  `CAI_BaseFlyer` declares one task and one condition (unregistered) and three schedules, so
  `NEXT_TASK`/`NEXT_CONDITION` are `LAST_SHARED_* + 1` and `NEXT_SCHEDULE` is `LAST_SHARED_SCHEDULE + 3`;
  `CAI_JumpBehavior::SetJumpRange/SetJumpSpeed`.
- cb-npc1: `CAI_BaseMarine` data size 0x14a4 (`m_iWeaponChoice` at 0x14a0, loader at 0x1145),
  `CAI_BaseColleague` sizeof 0x1540, `CAI_FragEvadeBehavior` 0x18; `CBehaviorTreeNodeNPCRootBase<HOST>` /
  `CBehaviorTreeNodeNPCTaskBase<HOST>` with `DEFINE_BEHAVIORTREEROOT_FIELDS()` /
  `DEFINE_BEHAVIORTREETASK_FIELDS()` (see the comment in `ai_behaviortreehost.h` for the typedef pattern;
  `TraverseKeyValuesNode` is still a stub).

## bms-cb-weapons-r2

- `bm_nav_mesh.cpp`/`bm_nav_area.cpp` (yours) have no headers. The director needs
  `CBlackMesaNavMesh::CollectPlayerBaseAreas( CUtlVector<CBlackMesaNavArea *> & ) const`,
  `CBlackMesaNavArea::FindRandomSpot() const` and `CBlackMesaNavArea::m_nNextGameVistedIndex`;
  `director_scenario_survival.cpp` declares the first two classes locally until `bm_nav_mesh.h` exists.
  Retail's `CNavArea::m_center` is at +0x2c (`SpawnPlayerBase` reads it there).

## bms-server-r2 (CountdownTimer)

- Same finding as cb-npc1's: retail `CountdownTimer` stores go through a real virtual
  `NetworkStateChanged` call. It costs this lane the survival scenario and elimination scene
  constructors, `OnSceneStarted` and `OnSceneCompleted`.

## Landed from bms-cb-npc2-r2 (1a391ac7)

- `cb-npc2-cb-ai-motortracks.patch`: `CAI_MotorTracks` and the shared `ACT_GESTURE_*` globals in `ai_rotorwash.h/.cpp`.
- `cb-npc2-cb-ai-baselandvehicle.patch`: aim members are `QAngle`, 0xe60 is a float timer, loader first (sizeof 0xe64).
- `cb-npc2-cb-ai-basehelicopter-ctor.patch` and `cb-npc2-cb-ai-rotorwash-dtor.patch`: already on this branch
  (`CAI_BaseHelicopter( const char *pszRotorSound = NULL )` with real body; `~CAI_RotorWash` out of line).

## bms-server-r2 / bms-cb-weapons-r2 (new this round)

- `cb-ai-network-listnodesinbox-public.patch`: `CAI_Network::ListNodesInBox` is called by `CAI_BaseMarine::GetSuppressionPoint`.
  Retail also has `CNodeListFilterSimple` (out-of-line ctor in ai_network.cpp); `ai_basemarine.cpp` declares it and
  `INodeListFilter` locally until `ai_network.h` does.
- `cb-ai-detonator-damage-radius.patch` (cb-weapons): `Get/SetDamageRadius` on `CBlackMesaBaseDetonator` (the marine's
  failed alt-fire grenade scales `m_flDamageRadius`), and `GetDetenatorID()` (`CAI_BaseColleague::OnTakeDamage_Alive`
  reads `m_nDetenatorID` at +0x4d4 of a detonator inflictor and compares it with `DETENATOR_TRIPMINE`).
- `cb-ai-baseactor-expressiontime-protected.patch` (bms-server-r2): `CAI_BaseActor::m_flNextRandomExpressionTime` is
  written by `CAI_BaseColleague::PlayScene`/`OnStartSpeaking`; the patch makes it protected (no layout change).
- cb-npc1: `CNPC_AlienSlave` has no header; `ai_basecolleague.cpp` declares it locally (with one non-inline virtual so
  its typeinfo stays external, as retail's GOT load shows). An `npc_alien_slave.h` would replace that.
- Black Mesa's `mstudioevent_t` keeps the new-event-system id in the high 16 bits of `event` (same as
  `animevent_t::Event()`); `CAI_BaseColleague::PrecacheModelComponents` reads it with a local helper. A
  `mstudioevent_t::Event()` accessor in `public/studio.h` (bms-headers-r2) would be the natural home. `CBlackMesaBaseGrenade` has no header yet; the marine declares it.
- `CGameSystemTacticalAwareness` (cb-world) has no header; the marine declares the two methods it calls.
- Class_T 20 is what a floor turret returns (HL2's `CLASS_COMBINE` check in `SelectScheduleAttack`), 22 is the
  headcrab class (melee check). `UTIL_PointContents( vec, mask )` is a two-argument function in retail.

## bms-cb-npc3 (Nihilanth; was addressed to bms-cb-npc2-r2)

- `CAttackComponentBlastRain::Tick` (this lane) writes three `CNPC_Nihilanth` members when its last blast finishes:
  an int at +0x1a6ac (decrement, clamped at 0) and, when it stayed >= 0, two ints at +0x1a67c and +0x1a684
  (`-= 1.0f`). Please declare those members in `npc_nihilanth.h`; the blastrain TU only forward-declares
  `CNPC_Nihilanth`. `BlastRainAttackConfiguration` (36 bytes: origin, delay min/max, charge min/max, damage,
  damage radius, attack radius, ring spacing) is now defined in `attackcomponent_blastrain.h`.
- The Nihilanth embeds `CAttackComponentPsychokinesis` at +0x1a758 (0x50 bytes, `attackcomponent_psychokinesis.h`).
  That header also declares `IPsychokinesisEventListener` (slots 2/3: lifted/launched, `( CBaseEntity *, bool bSummoned )`;
  names guessed) for the listener entities.

## bms-cb-weapons3 (bm_nav_area.h)

- `cb-ai-cb-weapons3-navarea-haspotentiallyvisibleactors.patch`: a non-virtual inline
  `bool HasPotentiallyVisibleActors( void ) const { return m_potentiallyVisibleActor[ 0 ].Count() > 0; }`
  (name is a guess). `CBlackMesaDirector::GenerateSpawnLocation` skips candidate areas whose
  `m_potentiallyVisibleActor[0]` count (+0x180, offsetof-checked) is above zero; retail reads the count directly,
  so it can't be `CNavArea`'s virtual `IsPotentiallyVisibleToTeam`. Applies to bms-cb-weapons3 1644e09f.

## bms-cb-weapons2 (prop_physics_psychokinesis.cpp, prop_bonemerge.cpp)

- `cb-ai-cb-weapons2-prop-physics-psychokinesis-header.patch` creates `game/server/bms/prop_physics_psychokinesis.h`
  (`CPropPhysicsPsychokinesis : CPhysicsProp`, serverclass + datadesc, out-of-line virtual dtor, out-of-line
  `IsGlowing() const`/`SetGlowing( bool )`, `CNetworkVar( bool, m_bIsGlowing )` at 0x709, sizeof 0x70c; retail's TU
  has exactly those functions). `attackcomponent_psychokinesis.cpp` includes it; please commit it with your .cpp
  (adjust freely, keep the class name, the member offset and `SetGlowing`).
- `charactersystem.cpp` declares `void PropBoneMergeCreate( CBaseAnimating *, const char * )` and
  `void PropBoneMergeRemoveAll( CBaseAnimating * )` locally (prop_bonemerge.cpp). A header from you is welcome;
  the return types are guesses (not in the mangled names).

## bms-server-r2 (physics_prop_ragdoll)

- `cb-ai-ragdoll-mimicname.patch`: retail `CRagdollProp` has `string_t m_iszMimicName` at 0x4ac, immediately before
  `m_ragdoll` (0x4b0; ours is at 0x4ac, offsetof-checked), keyfield `MimicName` last in the datadesc.
  `CAI_CharacterSystem::OnEntityPreSpawned` reads it (public). The patch keeps the line count of both files.

- Landed and retired: the `BotAI.h` +0x96c accessor (bms-cb-world-r2 482a059f, `IsMeleeAttacking()`) and the
  two-argument `UTIL_PointContents` (bms-server-r2 15a32f1d).
- Possible request for bms-server-r2 (`ai_hint.h`): Crowbar hint type 1200 (gargantua taunt spots); the taunt
  behavior uses a file-local `HINT_GARGANTUA_TAUNT` meanwhile.

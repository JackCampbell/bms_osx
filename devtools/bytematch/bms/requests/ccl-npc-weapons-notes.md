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

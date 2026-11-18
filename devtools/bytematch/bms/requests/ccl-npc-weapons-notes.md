# bms-ccl-npc-weapons: notes for other owners

## bms-headers-r2 (`public/`)

- `ccl-npc-weapons-client-class-mapclassname.patch`: retail `ClientClass` is 0x1c bytes; every
  `IMPLEMENT_CLIENTCLASS` static initializer stores 0 to +0x18 right after `m_pCreateEventFn` and
  before linking `m_pNext` (CS:GO's `m_pMapClassname = NULL`). Measured: fixes every client-class
  static initializer in my TUs (e.g. c_npc_human_assassin 0x206830, c_npc_alien_slave 0x206700).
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

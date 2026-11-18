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

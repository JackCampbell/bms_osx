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

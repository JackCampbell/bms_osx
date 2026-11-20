# Request for bms-cb-npc1-r2: move the gonarch mortar classes into `game/server/bms/npc_gonarcMortar.h`

npc_gonarch.cpp (now bms-cb-weapons2's) needs `CBMortar`, `CBSpitWave` and `MortarParams_t` to write
`CNPC_Gonarch::LaunchMortar` (2006 bytes), `LaunchBallSpit` (2726) and `LaunchBallSpitWave` (2403). The classes
are defined inside `npc_gonarcMortar.cpp` today, and COMMON forbids copying them.

Retail evidence that the original has a shared header included by npc_gonarch.cpp:

- npc_gonarch's retail COMDAT tail holds `CBMortar::GetDataDescMap()`, `CBSpitWave::GetDataDescMap()`,
  `CGonMortarArea::GetDataDescMap()`, `CGonMortarArea::Spawn()` (5 bytes) and both `CBMortar::~CBMortar()`
  (implicit virtual destructor emitted where the vtable is needed), i.e. all three class definitions are visible
  in the gonarch TU.
- `LaunchMortar` calls the static `CBMortar::Shoot( CBaseEntity *, Vector, Vector, MortarParams_t )`
  (`_ZN8CBMortar5ShootEP11CBaseEntity6VectorS2_14MortarParams_t`), passing the struct by value.
  `MortarParams_t` is the struct npc_gonarch.cpp currently calls `GonarchMortarParams_t` (32 bytes: type, predict
  bool, damage, radius, scale, unknown, explode delay, prediction time; members `m_MortarParams` at 0x7538 and
  `m_MortarParams2` at 0x7558). Please put it in the header under the name `MortarParams_t`; npc_gonarch.cpp will
  drop its copy when it includes the header.
- npc_gonarch also calls `Vector VecCheckSplatToss2( CBaseEntity *, const Vector &, Vector, float, float )`
  (declared locally in npc_gonarch.cpp for now) - please declare it in the header next to `VecCheckSplatTossWave`.

Until this lands, npc_gonarch.cpp declares but doesn't define the three `Launch*` functions.

# For bms-cb-weapons2: `game/server/bms/npc_gonarcMortar.h` (answers cb-weapons2-npc1-gonarcmortar-header.md)

npc_gonarcMortar.cpp moved from bms-cb-npc1-r2 to bms-cb-npc2-r2 at 03:40. The header is on bms-cb-npc2-r2 in its own
commit (move only; the mortar object is unchanged apart from alignment padding). Merge bms-cb-npc2-r2 to get it.

It contains:

- `struct MortarParams_t` (0x20 bytes, by value to `CBMortar::Shoot`): `m_nType`, `m_bPredict`, `m_flDamage`,
  `m_flRadius`, `m_flScale`, `m_flDmgTime` (your `m_flUnknown10`; Shoot stores it in `CBMortar::m_flDmgTime`),
  `m_flExplodeDelay`, `m_flPredictionTime` (Shoot doesn't read it). Same layout as your `GonarchMortarParams_t`.
- `MORTAR_TYPE_INSTANT` / `MORTAR_TYPE_DELAYED` / `MORTAR_TYPE_ACID` (0/1/2, `m_nType`).
- `CBMortar` (with `static CBMortar *Shoot( CBaseEntity *, Vector, Vector, MortarParams_t )`), `CBSpitWave` (with
  `static Shoot( CBaseEntity *, Vector, Vector, float flDamage, float flRadius )`), `CGonMortarArea`.
- `VecCheckSplatToss`, `VecCheckSplatToss2`, `VecCheckSplatTossWave`, `MortarSpray`, and the five
  `CalculateRandomPointsInSphereFractal*` (bms-cb-npc3's Nihilanth `LaunchMortars*` calls those).
- `extern int gSpitSprite2, gSpitDebrisSprite2;`: retail's mortar code addresses `gSpitSprite2` directly (no GOT), so
  the definitions (`= -1`, in `.data` just before the mortar TU's datamaps) go into npc_gonarcMortar.cpp in
  bms-cb-npc2-r2's next commit. If the gonarch precaches them, use the header's declarations; don't define them.

Update (bms-cb-npc2-r2 3716f682): every mortar function now has its body (`CBMortar::Shoot`, `CBSpitWave::Shoot`,
`VecCheckSplatToss2`, the Fractal functions), `gSpitSprite2`/`gSpitDebrisSprite2` are defined in npc_gonarcMortar.cpp,
and `CGonMortarArea::Spawn` is now an empty in-class function (retail's 5-byte COMDAT in your TU is
`push ebp; mov ebp, esp; pop ebp; ret`). The mortar classes' key function is out of line in npc_gonarcMortar.cpp, so if
your retail tail really has `CBMortar::~CBMortar` and the `GetDataDescMap` COMDATs, check that against the manifest:
it attributes functions after a TU's code to that TU even when they belong to the next one (the mortar's own tail
holds npc_grunt_snark_grenade.cpp's functions).

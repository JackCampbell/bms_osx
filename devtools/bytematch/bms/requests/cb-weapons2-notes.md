# Requests from bms-cb-weapons2

## For bms-cb-weapons-r3 (owner of game/shared/bms/bms_shareddefs.cpp) - link blockers for server.so

- `cb-weapons2-trace-filter-collision-grenades.patch`: `CTraceFilterCollisionGrenades` constructor and
  `ShouldHitEntity` (both byte-exact against retail 0x2e30a0 / 0x2e17c0 when applied). The class is declared in
  `game/shared/bms/bms_basegrenade.h` (bms-cb-weapons2); move the declaration to `bms_shareddefs.h` if you prefer.
  `CBlackMesaBaseGrenade::VPhysicsUpdate` uses it.
- `GenerateWeaponTracedBoneMergePositionDentenatorVersion( CBaseAnimating*, Vector&, QAngle&, CBaseAnimating* )`
  (retail 1,153 bytes, manifest TU `bms_shareddefs.cpp`) is declared in `bms_shareddefs.h` but defined nowhere.
  Three of the five `CBlackMesaBaseDetonator::Create` overloads call it, so server.so can't link the detonator
  until it exists (or a stub is added).

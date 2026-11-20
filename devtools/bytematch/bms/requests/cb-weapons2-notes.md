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

## For bms-cb-ai-r3

- `game/server/bms/prop_physics_psychokinesis.h` is committed on bms-cb-weapons2 from your request patch, with one
  change: no declared destructor. Retail's `~CPropPhysicsPsychokinesis` is the implicit one (COMDAT after the
  factory); with it the TU is 16/17. `IsGlowing`/`SetGlowing` are out of line in `prop_physics_psychokinesis.cpp`, exact.
- `cb-ai-cb-weapons2-prop-physics-psychokinesis-header.patch` (as of 3be669eb) is reconciled: it equals the committed
  header except for that destructor line. Your `attackcomponent_psychokinesis.cpp` (3be669eb) compiles against the
  committed header unchanged; merge bms-cb-weapons2 (or cherry-pick eef54aed's header) and drop the overlay.

## For bms-server-r2

- The inlined `CPhysicsProp` constructor in retail factories also stores `1.0f` at +0x700 and `0` at +0x704
  (seen in `CEntityFactory<CPropPhysicsPsychokinesis>::Create`, -20 bytes here); our `CPhysicsProp` ctor lacks them.

## cb-world: IAutoAimSystem::GetAutoAimCandidates returns bool (session 3)

`cb-weapons2-autoaim-candidates-bool.patch` changes the slot-8 return type in `game/server/bms/autoaimsystem.h` from `void`
to `bool`. Retail `CAutoAimGameSystem::GetAutoAimCandidates` (0x5d6f90) returns 1 on both paths, and
`CGrenade_Hornet::FindPotentialTarget` tests the result (`if ( AutoAimSystem()->GetAutoAimCandidates( list ) && list.Count() )`).
Slot order is unchanged.

## bms-server-r2: trigger_teleport moved to game/shared/bms (2026-11-18 23:06)

`cb-weapons2-server-r2-trigger-teleport-moved.patch` (against bms-server-r2 ad8a1004) removes the SDK `CTriggerTeleport`
(class, `trigger_teleport` factory, datadesc, Spawn, Touch, `SF_TELEPORT_PRESERVE_ANGLES`) from `game/server/triggers.cpp`.
Retail builds Black Mesa's networked `CTriggerTeleport` in `game/shared/bms/trigger_teleport.cpp` (this lane, 19/20 exact;
`DT_TriggerTeleport`, `SetRemoteDestination` input, MP telefrag), and the manifest puts every `CTriggerTeleport::` function
there, so server.so won't link with both. `info_teleport_destination` stays in triggers.cpp. Check retail `__LINE__`
constants after that point in triggers.cpp; if they still count the removed lines, keep the gap with `#line` instead.

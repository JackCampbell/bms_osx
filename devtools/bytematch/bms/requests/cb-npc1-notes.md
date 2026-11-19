# cb-npc1 requests

Patches in this directory named `cb-npc1-*.patch` (shared headers; npc1 measured with them applied via
`devtools/bytematch/bms/cb-npc1/overlay.sh`):

- networkvar `!=` and the multiplayer `FL_` block: landed in bms-headers (d6de6c5c and earlier); patches retired.
- `cb-npc1-cond-hear-grenade.patch` (game/server/ai_condition.h): `COND_HEAR_GRENADE` = 60 after
  `COND_HEAR_SPOOKY` (from `CAI_BaseNPC::InitDefaultConditionSR`).
- `cb-npc1-collision-groups.patch` (game/shared/hl2/hl2_shareddefs.h): Black Mesa collision groups 20..31 from
  retail `SetCollisionGroup` callers (gonarch 20, baby crab 22, nihilanth 23, editor lights/xog 24, grenades 25,
  projectiles 26, headcrab 28, dynamic props 29, crow 31). Names are guesses.
- `cb-npc1-takedamageinfo-size.patch` (game/shared/takedamageinfo.h): the +0x64 member is a float (retail copies
  it with movss), on top of bms-server-r2's 108-byte layout.

Class_T: superseded by bms-server-r2 a3153c00. Class 23 is the baby headcrab (`CBabyCrab::Classify`,
`CBabyCrab::ShouldProbeCollideAgainstEntity`), so `CLASS_UNKNOWN_23` could be `CLASS_BABYCRAB`.

## Round 3 notes (no patches; facts for the owners)

- `cb-ai-namesmatch-inline.patch` (bms-cb-ai's request) is in npc1's overlay too: retail inlines the
  wildcard-aware `NamesMatch` into `FClassnameIs` callers (houndeye and bullsquid `Spawn`, boid `FallHack`).
- Hulls (game/server/ai_hull.h, bms-server-r2): Black Mesa appends `HOUNDEYE_HULL` 10, `GARGANTUA_HULL` 11,
  `AGRUNT_HULL` 12, `BULLSQUID_HULL` 13, `NIHILANTH_HULL` 14 after `HULL_MEDIUM_TALL` (retail strings
  `Houndeye_Hull`...; `SetHullType(10)` in `CNPC_Houndeye::Spawn`, 11 gargantua, 13 bullsquid). npc1 uses casts.
- For bms-cb-ai-r2 (their headers; npc1 pads locally until fixed):
  - `CAI_BaseMarine`: retail data size is 0x14a4 (derived `CNPC_Human_Medic`'s schedule loader sits at
    0x14a4, `m_HealBehavior` at 0x14a8). Ours is `sizeof` 0x14a4 with tail padding, so the loader moves into
    it and members land 4 bytes early. npc_human_medic has `m_pad_marine_tail[4]`.
  - `CAI_FragEvadeBehavior` is 0x18 bytes in retail (assassin: 0x1098, loader 0x10a8, next member 0x10b0);
    ours is 0x14. The extra 4 bytes at +0x14 aren't touched by any retail method (ctor-only or unused).
  - `CAI_BaseColleague` is 0x1550 bytes in ours; retail `CNPC_Human_Scientist::m_FearBehavior` is at 0x1544
    (`CScientist_BehaviorHeal` at 0x157c), so retail's colleague ends by 0x1544. The scientist keeps its pad.
- For bms-server-r2 (game/shared/util_shared.h / public/networkvar.h): retail constructs `CountdownTimer`
  members (alien grunts, 0x1200..0x121c) with a real virtual call to `NetworkStateChanged(void*)` (vtable +4)
  on each network-var store; our build devirtualizes the empty inline and drops it. Factories with timers
  differ by ~250 bytes for that alone.

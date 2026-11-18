# cb-npc1 requests

Patches in this directory named `cb-npc1-*.patch` (shared headers; npc1 measured with them applied via
`devtools/bytematch/bms/cb-npc1/overlay.sh`):

- `cb-npc1-networkvar-set.patch` (public/networkvar.h): `CNetworkVarBase::Set` compares with `!=`
  (retail int and float sets are `cmp`/`comiss` + jne, never memcmp). Same as server-r2-networkvar-set.patch.
- `cb-npc1-const-flags.patch` (public/const.h): Black Mesa uses the multiplayer `FL_` block (FL_ANIMDUCKING);
  retail tests `FL_FLY` as 1<<11 and `FL_ONFIRE` as 1<<28.
- `cb-npc1-cond-hear-grenade.patch` (game/server/ai_condition.h): `COND_HEAR_GRENADE` = 60 after
  `COND_HEAR_SPOOKY` (from `CAI_BaseNPC::InitDefaultConditionSR`).
- `cb-npc1-collision-groups.patch` (game/shared/hl2/hl2_shareddefs.h): Black Mesa collision groups 20..31 from
  retail `SetCollisionGroup` callers (gonarch 20, baby crab 22, nihilanth 23, editor lights/xog 24, grenades 25,
  projectiles 26, headcrab 28, dynamic props 29, crow 31). Names are guesses.
- `cb-npc1-takedamageinfo-size.patch` (game/shared/takedamageinfo.h): the +0x64 member is a float (retail copies
  it with movss), on top of bms-server-r2's 108-byte layout.

Class_T: superseded by bms-server-r2 a3153c00. Class 23 is the baby headcrab (`CBabyCrab::Classify`,
`CBabyCrab::ShouldProbeCollideAgainstEntity`), so `CLASS_UNKNOWN_23` could be `CLASS_BABYCRAB`.

# bms-cb-world-r2 requests: headers for classes other TUs use

Each class below is defined in its owner's .cpp only, and other lanes' TUs carried local copies of it (a second
class definition breaks the one-definition rule and goes wrong silently when the owner's layout changes).

| Patch | Owner | What |
|---|---|---|
| `cb-world-npc1-alien-slave-header.patch` | bms-cb-ai-r3 (was bms-cb-npc1-r2; `npc_alien_slave.cpp` moved at the coordinator's 09:35 note, and cb-ai writes `npc_alien_slave.h` itself) | Reference only: moves `CNPC_AlienSlave` verbatim from `npc_alien_slave.cpp` into a new `npc_alien_slave.h` (with the five behavior headers its members need). Against bms-cb-npc1-r2 5f35f068. |
| `cb-world-weapons-frag-header.patch` | bms-cb-weapons-r3 (client part: bms-ccl-npc-weapons) | Moves `CWeapon_Frag` and the client's `#define CWeapon_Frag C_Weapon_Frag` from `weapon_frag.cpp` into a new `game/shared/bms/weapon_frag.h`, and adds `friend class CBlackMesaPlayer;` (server only) before the private fields: retail `CBlackMesaPlayer::Event_Killed` writes `m_flFuseTime` and reads `m_flPrimeTime`. Against bms-cb-weapons-r3 b878171e. |
| `cb-world-npc3-psychokinesis-projectile-header.patch` | bms-cb-npc3 | `npc_nihilanth.cpp` drops its copy of `CPsychokinesisProjectile` and includes this lane's new `misc_psychokinesis_projectile.h` (committed on bms-cb-world-r2). Against bms-cb-npc3 37e4dd20. Not compile-checked here (needs that branch's Nihilanth headers). |

Checked: compiling `npc_alien_slave.cpp` and `weapon_frag.cpp` before and after the first two patches gives
identical code, relocations and non-debug sections (only `.debug_info`/`.debug_line` change).

What this lane does meanwhile: `bms_player.cpp` no longer declares either class. `IRelationType` and the primed-frag
drop in `Event_Killed` wait for the headers; once both have landed, `git apply
devtools/bytematch/bms/cb-world/pending/foreign-headers.patch` restores them. Measured with both headers present:
`bms_player` 163 / 194 (161 with the old local copies).

bms-cb-ai-r3's `ai_basecolleague.cpp` copy of `CNPC_AlienSlave` (base `CAI_BaseActor`, which retail's type info
confirms) goes away when they publish `npc_alien_slave.h`.

## `cb-world-server-movelinear-table.patch` (bms-server-r2)

Retail's `DT_FuncMoveLinear` (bms-headers-r2 `headers-r2-README.md`): the table goes in `func_movelinear.cpp` (retail
puts `ServerClassInit<DT_FuncMoveLinear>` there, not in this lane's `func_movelinear_shared.cpp`), and
`m_netWaterMaterial` is a 255-byte `CNetworkString` (retail buffer length 0xff; the client's `char[255]` agrees).
Against bms-server-r2 323fed92. Measured with it applied: `ServerClassInit<DT_FuncMoveLinear>` exact,
`func_movelinear.cpp` 26 / 36. Still missing from that file (Crowbar additions, not in the patch): the `WaterMaterial`
keyfield and the `TeleportToTarget` / `ResetPosition` inputs (`datatables/cpp/server_srv/func_movelinear.cpp` has
retail's datadesc order), and a `SendProxy_CropFlagsToConveyorFlagBitsLength` that retail keeps just before the table.

# Requests from bms-cb-weapons

Each patch is applied in the cb-weapons working tree (never committed there) and measured.
`devtools/bytematch/bms/cb-weapons/overlay.sh status` lists the overlays.

## bms-headers: `cb-weapons-networkvar.patch` (public/networkvar.h)

Retail `CNetworkVarBase` does not construct its value and `Set()` compares with `!=`:

- `CBaseToggle::CBaseToggle()` is 63 bytes in retail (only the vptr and the `-1` handle);
  ours zero-fills `m_vecMoveTarget`, `m_flMoveTargetTime` and friends (108 bytes). Every
  entity constructor with network vars misses in the bms-server l5 build for this reason
  (`CBaseEntity`, `CBaseAnimating`, `CBaseCombatCharacter`, `CBasePlayer`, `CBeam`,
  `CSprite`, `CBaseViewModel`, `CPlayerLocalData`, ...).
- `CBlackMesaJumpData::CBlackMesaJumpData()` (bms_movedata.cpp) compares float network vars
  with `comiss` before calling `NetworkStateChanged`; `memcmp` compiles to an integer compare.

The patch changes only `CNetworkVarBase`; `CNetworkArray` still constructs and uses `memcmp`
(no retail evidence for arrays yet).

## bms-server: `cb-weapons-igamemovement.patch` (game/shared/igamemovement.h)

Retail `CMoveData` is 176 bytes (ours 164); `CHLMoveData` (`m_bIsSprinting` at 0xb0, read by
`CGameMovement::CheckJumpButton`) is 180, which is `sizeof(g_MoveData)` in bms_playermove.

- `m_flOldForwardMove` after `m_flForwardMove`, as in the 2018 leak: `CPlayerMove::SetupMove`
  stores the player's `m_flOldForwardMove` (local data +0x940) to `mv+0x30`, forward/side/up
  move are zeroed at 0x2c/0x34/0x38, `m_vecVelocity` moves to 0x44.
- Two floats before `m_vecAbsOrigin` (0xa4 in retail): 0x9c is never touched by server code;
  0xa0 is a time `CBlackMesaGameMovement::CheckJumpButton` compares with
  `sv_long_jump_hold` and clears, and `CBlackMesaMoveData`'s constructor zeroes.
  Names are guesses.

## Also overlaid (already committed on bms-headers, not yet merged into bms-server)

- `public/SoundEmitterSystem/isoundemittersystembase.h` (6f912a2f): `CSoundParameters` music
  fields; brings `CBasePlayer` to its retail 4492 bytes, which `CBlackMesaPlayer` needs.
- `public/dt_send.h`, `public/dt_send.cpp`: SendProp priority argument; needed for every
  `ServerClassInit<>` and the `__tcf_N` that destroys its props.

## Headers this lane creates for shared Black Mesa classes

Other crowbar lanes include these instead of declaring their own copies:

| header | classes |
|---|---|
| `game/shared/bms/bms_movedata.h` | `CBlackMesaMoveData`, `CBlackMesaJumpData` |
| `game/server/bms/bms_player.h` | `CBlackMesaPlayer` (vtable 524/528 words equal to retail, sizeof and 36 member offsets checked by `cb-weapons/probe/`), `PlayerPersistentData_t`, `SpeechPriorityType`, `ToBlackMesaPlayer()` |

`CBlackMesaPlayer`'s constructor, destructor, datadesc and send tables are in
`bms_player_shared.cpp` (this lane), so the class declaration lives here; bms-cb-world's
`bms_player.cpp` should include it. Unknown member names are guesses from constructor use.

## bms-server: base-class vtable entries seen through `CBlackMesaPlayer`

`cb-weapons/vtcheck.py` on the player probe leaves four words different, all inherited:
slot 121 `MakeTracer` is `CBaseCombatCharacter::MakeTracer` in retail (ours resolves to
`CBasePlayer::MakeTracer`), slots 130/131 `NetworkStateChanged_m_iMaxHealth` are implemented by
`CBaseCombatCharacter` (ours inherit `CBaseEntity`'s), and `WantsLagCompensationOnEntity`
takes `CBitVec<4096>` (`MAX_EDICT_BITS` 12, already requested from bms-headers).

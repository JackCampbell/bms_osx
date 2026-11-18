# Requests from bms-server

## bms-headers (`public/`)

1. `MAX_EDICT_BITS` 12 (`MAX_EDICTS` 4096). Retail server symbol
   `CBasePlayer::WantsLagCompensationOnEntity(CBaseEntity const*, CUserCmd const*, CBitVec<4096> const*) const`
   (vtable slot 346) needs it for the mangled name to match. The bms-headers worktree already has
   this change uncommitted; nothing else to do.
2. `CSoundParameters` (`public/SoundEmitterSystem/isoundemittersystembase.h`) is 172 bytes in
   retail, 8 more than SDK MP / the leak (164). Evidence: `CBasePlayer::PlayStepSound` indexes
   `m_StepSoundCache[side]` with `imul 0xb4` (sizeof `StepSoundCache_t` = 180) and reads
   `m_usSoundNameIndex` at `StepSoundCache_t + 0xac` (172). `StepSoundCache_t` itself
   (game/server/player.h, bms-server) has 4 more bytes after `m_usSoundNameIndex`; bms-server
   adds those once the `CSoundParameters` members are known. CS:GO-era `CSoundParameters` adds
   two 4-byte members after `delay_msec` (sound-script hash and random seed); worth checking
   against `CSoundEmitterSystemBase::GetParametersForSound*` in `soundemittersystem_srv.so`.

## bms-build (`vpc_scripts/`)

`server-vpc-bms-game.patch`: registers the `BMS` game and `game/server/server_bms.vpc` so
`gen_makefiles.sh` can run with `GAME=bms` (`vpc_linux /linux32 /f /nop4 /bms +server`).

## client lane (`game/client/`)

`server-client-shared-signatures.patch`: `C_BaseEntity` declarations matching game/shared
changes made for the server (`ImpactTrace`/`DoImpactEffect` take the damage as a float,
`GetAimAngles` is a new virtual defined in baseentity_shared.cpp). Callers of
`UTIL_ImpactTrace`/`ImpactTrace` in client code need the extra float too (0 where there is no
damage, as the server does). Other shared changes with client impact:
- `IntervalTimer`/`CountdownTimer` (game/shared/util_shared.h) are CS:GO-style embedded network
  vars with `DT_IntervalTimer`/`DT_CountdownTimer`; the client RecvTables are in util_shared.cpp
  under `CLIENT_DLL`, untested.
- baseentity_shared.cpp ragdoll-separation counters are compiled for `GAME_DLL` only; if the
  retail client has them, `C_BaseEntity` needs the members and the guard can go.

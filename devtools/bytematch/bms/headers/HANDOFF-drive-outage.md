# Handoff: bms-headers-r2, stopped for the drive outage (2026-11-18 17:49)

Not committed: this worktree's git dir is on /Volumes/Storage, so git can't run until the
drives are back. First thing on restart: `git status` and commit as below.

## Committed (branch bms-headers-r2, head 5b0aa186)

- d4aafba5 merge bms-tier-r3 (tier paths only; brings `public/mathlib/camera.h`).
- d41beb58 vertexfog / cullmode NONE / NO_WINDOW_BORDER; 2c998a2a CPotteryWheelPanel 0x4d8;
  87bfb43e slot 161 `bool IsWindowedBorderlessMode` + `requests/headers-windowedborderless-engine.patch`;
  5b0aa186 `int EmitAmbientSound`.
- Pending-sends item 1 was already landed (40586d10, e3234fc6); gametrace.h stays (CHANGES 37).

## Uncommitted in this worktree

1. Commit as one "intake" commit: `devtools/bytematch/bms/headers/CHANGES.md` (request rows + entry 37),
   `devtools/bytematch/bms/requests/headers-r2-README.md` (only the windowedborderless row is ready;
   see 3), this file.
2. Network-var port, header half (NOT measured yet; don't commit before the numbers):
   `public/networkvar.h`, `public/dt_send.h`, new `public/networkvar_vector.h`
   (= `/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/networkvar-public.patch`, the dead
   session's version: CS:GO classes, XYZ DetectChange marks only its component, XY_SeparateZ marks [0]
   for x/y and [2] for z; both match retail `CBaseEntity::SetLocalOrigin` 0x551240, which reports
   0x31c for X/Y and 0x324 for Z).
3. Its other halves, in `devtools/bytematch/bms/requests/`: `headers-networkvar-server.patch`
   (bms-server-r2; against its 434669e9) and `headers-networkvar-engine.patch` (bms-engine-r3;
   CS:GO flag-based `BuildPropOffsetToIndexMap`, needed for single-player local transfer). The README
   rows for them say "header half on this branch"; true only once (2) is committed.

## Why the port matters at runtime

Since 40586d10 `SendProp::GetOffset()` masks to 20 bits, so the SDK's negative `SENDINFO_VECTORELEM`
offsets (m_vecViewOffset[], m_vecVelocity[], func_rotating m_angRotation[], te_particlesystem) read
about 1 MB past the entity and their flags read as all set. The smoke run (no client) doesn't show it.
The full port (headers + server + engine patches, same merge) fixes it.

## Measurements so far (/Volumes/Expansion/mac-ports/blackmesa-work/headers-r2/)

- Tree `x` = detached bms-server-r2 434669e9, makefiles generated (GAME=bms).
  Baseline variant `hr3b`: 785/785 server TUs compile; fnmatch_named on server_srv:
  exact 21941 / 24628 named (24950 funcs), bytes 69.8% (`res_hr3b_server.json`).
- Variant `hr3p` (port header + server patch applied in `x`) finished building at 16:39; check
  `out/hr3p/logs/game_server__server_linux32_srv_bms.log` for errors, then run
  `devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search --json $H/res_hr3p_server.json <retail server_srv.so> $H/x/game/server/obj_hr3p_srv_server_bms`
  and compare with `devtools/bytematch/bms/headers/resdiff.py`. Also count out-of-line
  `NetworkVar_*::NetworkStateChanged` (retail 61, ours 18 before).
- Tree `m` = detached bms-engine-r3 3658a45c + this branch's public/common (5b0aa186) +
  windowedborderless engine patch, makefiles generated; nothing built. Plan: engine_srv (and engine)
  base, then + `ccl-world-b-viewsetup.patch` (blob ff5e0a72; 66 of 174 engine_srv TUs include
  view_shared.h). Old m overlays saved in `../m_overlay_f1880f61.patch`.

## Next steps

1. Port: measure hr3p; if server_srv is not worse, commit (2), fix README wording, add CHANGES entry 38
   (numbers, retail SetLocalOrigin evidence, cb-world-headers superseded). Then a client compile check
   of shared TUs (client makefiles exist in `m`, not in `x`).
2. ccl-world-b-viewsetup: measure engine_srv in `m` as above; decide; record in CHANGES.
3. Rescan requests: `LC_ALL=C bash devtools/bytematch/bms/headers/intake.sh` (needs LC_ALL=C);
   add decided blobs to `seen.txt` (57c48a54, 58165440, f323d850, ed7c9bbe, fd2f24a2, e646c87c,
   1c0b16ee, and ff5e0a72 once decided).
4. Update /Volumes/Storage/sco/bms-survey/lane-headers-r2.md Handoff.

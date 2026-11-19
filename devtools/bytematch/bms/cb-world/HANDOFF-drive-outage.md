# bms-cb-world-r2: handoff at the drive outage (2026-11-18 ~17:49 local)

State: branch `bms-cb-world-r2`, last commit `98caac92`. Lane metric there (full rebuild):
32/90 TUs exact, 1416/2665 functions (53.1%), 199618/687932 bytes (29.0%).

Not committable during the outage: this worktree's git dir is
`/Volumes/Storage/sco/source-engine/.git/worktrees/t3-316007e8-dda7d5b4649457c4`.
When the drives are back, commit this file (`git add devtools/bytematch/bms/cb-world/HANDOFF-drive-outage.md`).

Working tree = `98caac92` + uncommitted request overlays (other owners' files, never commit them here):
`game/server/player.{h,cpp}`, `game/server/util.{h,cpp}`, `game/shared/bms/bm_mp_gamerules.{h,cpp}`,
`game/shared/bms/bm_mp_teamplay_gamerules.h`, `game/shared/bms/bms_viewmodel.h`, `public/networkvar.h`.
The same edits are committed as `devtools/bytematch/bms/requests/cb-world-{server,weapons,headers}.patch`;
if the working tree is lost, reapply those three patches.

Nothing was in flight: no builds or matcher runs were running when the stop came.

Next steps and tool notes: see the "Round 2" section of the lane report
(`/Volumes/Storage/sco/bms-survey/lane-cb-world.md`). In short: build with
`CTR=bms-cb-world-r2 JOBS=3 devtools/bytematch/bms/cb-world/cc.sh ...` (sleep a few seconds after edits, the
Docker mount lags), measure with `tumatch.py`; next targets are newlights, newxog, the bms_player near misses,
env_cascade_light, misc_xen_shield.

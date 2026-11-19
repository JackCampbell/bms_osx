# bms-client-r2 handoff (drive outage, 2026-11-18 17:49 local)

Stopped on the coordinator's STOP: /Volumes/Expansion and /Volumes/Storage are unmounted. No build
or matcher job of this lane was running.

- Branch `bms-client-r2`, last commit `78ffcb35` (r15). All lane work is committed. This file could
  not be committed: the worktree's git directory is on /Volumes/Storage
  (`/Volumes/Storage/sco/source-engine/.git/worktrees/t3-d30b64f1-24ed7222c403e400`). Commit it once
  the drive is back.
- r15 (clean full rebuild, variant `r12`): client.so high-confidence 6590/6959 (94.7%, bytes 88.6%),
  all names 10462/11796 (88.7%, bytes 70.3%), 237/425 objects fully exact.
- Uncommitted overlays in this worktree (other owners' paths; never stage them):
  `devtools/bytematch/bms/linux/modules.tsv`, `vpc_scripts/projects.vgc` (bms-build client row/line),
  `game/shared/particle_property.cpp`, `game/shared/gamemovement.cpp` (server-r2 requests),
  `public/matsys_controls/potterywheelpanel.h` (headers-r2 request), `vgui2/matsys_controls/potterywheelpanel.cpp`
  (ui-r2 request). The same diff was saved as
  `/Volumes/Storage/sco/bms-survey/requests/client-overlay-r15.patch` before the outage.
- Full Handoff and next steps: the "Handoff" section of `/Volumes/Storage/sco/bms-survey/lane-client.md`
  (updated for 78ffcb35 before the outage). Short version: viewrender `Draw` bodies (new
  `CRendering3dView` flags/entries), CS:GO `CPrediction::PreEntityPacketReceived` (needs server-r2's
  `predictable_entity.h`), then c_baseentity / particles_new / clientleafsystem misses; re-merge the
  ccl branches once their own requests are upstream and drop the `prediction`/`g_pMoveData` stand-ins.
- After the drives return: check `git status` works, commit this file, and rerun
  `NO_BUILD=1 JOBS=3 devtools/bytematch/bms/linux/tree_report.sh r12 client` to confirm the objects
  are intact before building anything new.

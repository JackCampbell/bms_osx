# bms-ccl-world-b: handoff for the 2026-11-18 drive outage

- Branch `bms-ccl-world-b`, last commit **f17650c9**. All lane code was committed before the outage. This
  file is uncommitted: the worktree's git directory is on /Volumes/Storage, so git is unavailable until the
  drive is back. Commit this file first.
- Lane metric at f17650c9: 307/470 retail functions found (65.3%), 83,015/289,544 bytes (28.7%), 5/12 TUs
  exact.
- Uncommitted on purpose (other lanes' files, request overlays): `public/view_shared.h` and
  `public/materialsystem/imaterialsystem.h` from `ccl-world-b-{viewsetup,cullmode}.patch`
  (`devtools/bytematch/bms/ccl-world-b/overlay.sh` applies them, `-R` removes them).
- No builds or matcher runs were in flight. Container `bms-ccl-world-b` (scout image, sleep infinity)
  mounts only this worktree.
- Full Handoff (next steps, header facts, the Steam Input blocker) is in the lane report
  /Volumes/Storage/sco/bms-survey/lane-ccl-world-b.md, section "Handoff", session 5. Next: finish
  `C_NewLightSpot::OnDataChanged` (887 vs 877 B), the rest of slot 379, the four missing slot 352 CSM
  functions, then slots 546/545.

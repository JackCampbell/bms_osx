# cb-npc2-r2 handoff (drive outage, 2026-11-18 17:49)

Stopped on the coordinator's request: /Volumes/Expansion and /Volumes/Storage unmounted.

- Branch `bms-cb-npc2-r2`, last commit **7fc08335** (made before the outage). The tree was clean at that commit
  apart from untracked scratch; this file is the only change since. It is not committed yet because the worktree's
  git metadata lives on /Volumes/Storage. Commit it first when the drives are back.
- Lane metric at 7fc08335: 641/1435 functions (44.7%), 149,287/739,418 bytes (20.2%); four TUs whole-file exact.
- No builds or matcher runs were in progress.
- The full Handoff (next steps, request patches, tool notes) is in /Volumes/Storage/sco/bms-survey/lane-cb-npc2.md,
  section "Handoff". Short version: finish the CAI_BehaviorTreeHost bodies in
  `requests/cb-npc2-cb-ai-behaviortreehost-bodies.patch` (git apply it, edit the header, re-diff, git checkout),
  then npc_xontroller, then the Xen grunt leftovers and the Nihilanth pieces.
- After remount: check for leftover empty mount-point files from interrupted `tu.sh` runs
  (`git status --short | grep '^??'`, e.g. 0-byte `*.rej` or headers) before merging, and check for
  `obj_logs/npc2/*.variants-orig.cpp` (variants.py restores it on its next start).

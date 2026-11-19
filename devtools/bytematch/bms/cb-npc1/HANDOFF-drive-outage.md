# cb-npc1-r2 handoff (drive outage, 2026-11-18 ~17:49)

- Branch `bms-cb-npc1-r2`, last commit `30061df0`. All work was committed before the outage; this note is the
  only uncommitted file. Commit it once `/Volumes/Storage` is mounted again (the worktree's git dir lives there).
- Metric at `30061df0`: 1,410/1,844 functions exact (76.5%), 316,494/794,085 bytes (39.9%), 5 whole-file TUs.
- Full report and next steps: `/Volumes/Storage/sco/bms-survey/lane-cb-npc1.md` (Handoff section).
- No builds or matcher runs were in progress. The scout container `bms-cb-npc1-r2` mounts this worktree (internal
  disk) and can stay; the tools need the retail `server_srv.so` on `/Volumes/Expansion` to measure.
- Next steps: small-function sweep in alien_grunt_elite, beneathticle and assassin (`todo.py TU 400`), then the
  barnacle's BMS-modified methods against `dec/npc_barnacle.c`, then assassin `CheckForceFlip`.

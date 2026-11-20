# bms-engine-r3 handoff: drive outage (2026-11-18 evening)

Both external drives were unmounted. This worktree's git metadata lives in the main repo on
/Volumes/Storage (`.git/worktrees/t3-6f6702f0-...`), so nothing could be committed during the
outage. This file is uncommitted; commit it once the drives are back.

## State

- Branch `bms-engine-r3`, last commit `3658a45c` (`CBlackMesaWorkshopClient`). All session-3 work
  is committed except the overlay below.
- Uncommitted, intentional: the overlay of open requests in `public/`
  (`public/engine/IEngineSound.h`, `public/materialsystem/materialsystem_config.h`), applied by
  `devtools/bytematch/bms/engine/overlay.sh`. Revert with `overlay.sh -R` before merging.
- No builds or matcher runs were in progress at the stop.
- Numbers: engine.so `cZ2` found 11,924 / 12,488 (95.5%), coverage 87.7%, named exact 10,454;
  engine_srv `rW` 6,503 / 6,698 (97.1%), 89.0% bytes, 120 full TUs. Object dirs `engine/obj_cZ2`,
  `obj_rV`, `obj_rW` are in the worktree.
- The lane report `/Volumes/Storage/sco/bms-survey/lane-engine-r3.md` was updated before the outage
  (session-3 bottom line, findings, Handoff). Check it survived; if not, the commit messages
  616c5284..3658a45c carry the same numbers.

## Next steps (after the drives return)

1. Commit this file.
2. Workshop client: `MountAddon` and `MountSubscribedAddons` still differ (disassembly with strings
   in `/Volumes/Expansion/mac-ports/blackmesa-work/engine-r3/dec/wsclient.rdis`, temporary name map
   `/Volumes/Storage/sco/bms-survey/engine-r3-scratch/wsc.map` for `fdiff.py`). Try putting the client
   code into `CBlackMesaWorkshopBase.cpp` to lose our extra static initializer; find where
   `g_pWorkshop` is assigned in engine.so.
3. `sys_getmodes.o`: `DrawStartupGraphic`, `TakeSnapshotTGA`.
4. Trace and collision misses: `enginetrace.o` 6, `cmodel.o` 15 (`CM_TransformedBoxTrace`,
   `TEST_TRACE_POOL` 1 / `CTSPool`).
5. engine_srv clusters: `modelloader`, `sv_steamauth`, `l_studio`, `baseclient`, `staticpropmgr`, `sv_main`.

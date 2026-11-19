# cb-weapons handoff: drive outage (2026-11-18 ~17:50)

Both external drives were unmounted and git doesn't work (the `.git` dir lives on /Volumes/Storage).
No builds or matcher runs were in progress when the stop arrived. Nothing was written under /Volumes after it.

## State before the outage

- Branch `bms-cb-weapons-r3`, last commit **824428b8** (all lane work committed).
- Lane metric at 824428b8: 1160/3460 functions (33.5%), 151,332/927,237 bytes (16.3%), 28 TUs whole-file exact.
- Report already updated: `/Volumes/Storage/sco/bms-survey/lane-cb-weapons.md` (round 3 section at the top). Check that the
  file survived once the drive is back. It was written at about 17:40.

## Uncommitted in this worktree (expected)

- `dmxloader/dmxelement.cpp` and `game/server/bms/bms_player.h`: request overlays for other owners. Never commit them here.
  Snapshot: `/Volumes/Storage/sco/bms-survey/requests/cb-weapons-overlay-824428b8.patch`.
- This file: commit it once git works (`git add devtools/bytematch/bms/cb-weapons/HANDOFF-drive-outage.md`).

## On restart

1. Confirm that `git status` works and HEAD is 824428b8. Only the two overlay files and this note should be modified.
2. Confirm the report and the overlay snapshot on /Volumes/Storage are intact. Rewrite the snapshot with `git diff HEAD` if not.
3. Check that `/Volumes/Expansion/mac-ports/blackmesa-work/cb-weapons/` (my Ghidra project copy and `dec/` outputs) is intact.
   It can be recreated by copying `cb-npc1/proj` there; `dectu.sh` regenerates `dec/`.
4. Re-measure before editing: `cc.sh` all lane TUs (JOBS=3), then
   `tumatch.py --json obj_logs/cbw-base.json all`. Expect 1160 / 151,332.
5. Continue with the next steps in the report: the bms_weapon_base stubs (FireBullet, Deploy, UpdateButtons, ItemBusyFrame,
   SendWeaponAnimResetAttack, Operator_HandleAnimEvent, AddViewKick, PrimaryAttackNPC), then the shared gib manager.

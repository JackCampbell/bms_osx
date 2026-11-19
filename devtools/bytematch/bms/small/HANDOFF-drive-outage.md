# bms-small-r2 handoff (session 6, stopped for the drive outage, 2026-11-18 17:50)

The lane report /Volumes/Storage/sco/bms-survey/lane-small-r2.md could not be updated (drives
unmounted). Fold this file into its "Session 6" and "Handoff" sections when the drives are back.

## State

Branch `bms-small-r2`, worktree `/Users/yashsingh/.t3/worktrees/source-engine/t3-dd73f04c-d2ab39c0e001dbe7`.
Merged at session start: `bms-tier-r3` b431fffd, `bms-headers-r2` 1f8ac8d2 (bms-xengine unchanged).
Uncommitted overlays (other owners' files, keep uncommitted; `small/overlay.sh` applies both):
`vpklib/vpklib.vpc` (small-vpklib-crypto) and `public/materialsystem/imaterialsystem.h`
(small-gpu-xog-godray). Build variant `small6a` (i386 SDK image) is in `obj_bms/small6a`;
trial files for convar are in `obj_logs/cv/` (mk.py, run.sh, hdr.sh), shaderapiempty scripts in
`obj_logs/res6/` (both git-ignored).

Note: `git stash` is shared by all worktrees of this repo; another lane's stash got popped once
by accident here (cleaned up, nothing lost). Don't use stash.

## Results

- **shaderapiempty_srv.so is byte-identical to retail** (0 differing bytes after the 24-byte
  build-id/debuglink patch; 756/756 functions). Commit `f250411f` (my file: 18 fixed-function
  methods retail lacks removed, CShaderAPIEmpty's inline methods in retail emission order) plus
  request `small-gpu-xog-godray` (`1cad1a40`, for bms-headers-r2: GPU_XogState_t 0x200 bytes,
  4-aligned, trivially copyable, empty non-trivial ctor; GPU_GodRayState_t() sets
  m_flData1 = -1.0f). Without the request: 754/756, 141,360 bytes differ.
  Rule found: in-class inline virtuals are emitted in class-definition order, not vtable order
  (`small/vtdiff.py` showed the 552-slot vtables already equal).
- scenefilecache_srv: still 1,565 B (reproduced). Request `small-convar-queue-helper`
  (`f161df32`, for bms-tier-r3): the material-thread queue check as an IPA-inlined bool helper
  makes ConVar::InternalSetValue exact (convar.o 127/127) and explains why retail emits
  ConCommand::Dispatch before the setters, but InternalSetIntValue's clone order is unsolved
  (IPA badness = -48695 x relative time benefit; Int's call frequency 0.51 from the integer ==
  heuristic puts it before Float), so whole-file goes to 5,568 B. Function-level gain only.
- soundemittersystem_srv: everything except Dispatch is tier1 KeyValues.o inlining (tier lane's
  open ~1000-insn budget gap). dedicated_srv: reproduced 2,948,893 B, dedicated objects 974/976;
  IsDirectory is a CUtlMemory::Purge inline-site budget difference, no source lever found.
- Whole-file, not yet worked: datacache_srv 382,697 B (same size), studiorender_srv 1.0 MB.

## Next steps

1. Re-run `build_tree.sh small6a shaderapiempty_srv` + `wholefile.py` to confirm 0 B, then the
   client twin `shaderapiempty.so`: its client tier0 link needs the telemetry stand-in
   (`thirdparty/telemetry/lib/libtelemetryx86.link.a`, see `linux/standins.sh` /
   `standin_mounts.sh`); build was stopped there.
2. datacache_srv (same file size as retail): symdiff/name-order diff like shaderapiempty.
3. Write Session 6 into lane-small-r2.md (numbers above).

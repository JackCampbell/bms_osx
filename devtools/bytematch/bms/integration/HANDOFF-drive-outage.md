# Integration 2 handoff: drive outage, 2026-11-18 17:49

Branch `bms-int-2`, HEAD `dc464276` (unchanged this session). Nothing was committed: the worktree's
git dir is on /Volumes/Storage (`.git` points to `/Volumes/Storage/sco/source-engine/.git/worktrees/...`),
so git doesn't work until the drive is back. This file is the only new file. Commit it with
`git add devtools/bytematch/bms/integration/HANDOFF-drive-outage.md`.

## Done this session (outputs on the internal disk unless noted)

- Incremental whole-tree rebuild of variant `int2-i3` (`obj_logs/build_int2-i3d.log`, 1177 s; it
  recompiled server and server_srv for the shared headers in 9c528c47/dc464276). **All 4,170 TUs
  compile, 0 failed.** Only three modules fail to link: server.so and server_srv.so (65 undefined
  symbols each, the same list as `int2-scratch/server_undef_int2-i3.txt`: CBlackMesaPlayer 37,
  CBlackMesaSharedGibManager 9, CBlackMesaBaseDetonator 4, CBotAIAnimationLayer 3,
  CGameSystemTacticalAwareness 3, plus a few singles) and client.so (91 unique symbols: gib
  manager, BotAI animation layer, CNewRenderer/CDeferredLightManager, CBlackMesaMoveData,
  GetBMSPostProcess, ...). The files exist here as skeletons; newer lane heads not in this round
  (`bms-cb-world-r2` 98caac92, `bms-cb-weapons-r3` 824428b8) carry more of them. Lists:
  `/Volumes/Storage/sco/bms-survey/int2-scratch/undef_int2-i3d_*.txt`.
- `wholefile.py` on every linked module (`int2-scratch/wholefile_all.sh`, output
  `int2-scratch/wholefile_int2-i3.txt`), after the 24-byte build-id/debuglink patch:
  - `srcds_linux`: **byte-identical**.
  - Same size and section layout, few bytes off: libtier0 210, libtier0_srv 215, scenefilecache
    1,561, sourcevr 1,797, scenefilecache_srv 5,036 (amd64 image; bms-small-r2 reported 1,565
    with the i386 image, the gap is libgcc_eh/.strtab).
  - bms_linux 2,197 bytes (same size, .text 1236 vs 1476: layout differs).
  - Same size but different layout: datacache, datacache_srv, inputsystem. Everything else
    differs in size.
- Smoke (`SMOKE=each`), interrupted after three runs (results in `obj_bms/int2-i3/smoke/run-*`):
  - all 13 linked `_srv` files plus srcds_linux swapped together: **FAIL**, SIGSEGV before
    `ServerActivate`, in `CStudioRenderContext::R_AddVertexToMesh<0>` (studiorender_srv) <-
    `R_StudioBuildMeshGroup` <- `CMDLCache::BuildHardwareData` (datacache_srv) <-
    `Mod_TouchAllData` / `CModelLoader::Studio_LoadModel` (engine_srv). Next step: bisect by
    swapping studiorender_srv alone and studiorender_srv + datacache_srv.
  - libtier0_srv alone: PASS (26 steps). libvstdlib_srv: cut off, no result.
- `engine-dt-send-netvar-flags.patch` is already in (bms-headers-r2 40586d10); no overlay needed.
- Match report: 83 per-module result JSONs are in `obj_bms/int2-i3/res/`, but report.py was
  killed before writing `reports/linux.md` (it writes only at the end, after smoke).
- i386-image subset build `int2-x86` (libtier0*, libvstdlib_srv, scenefilecache*,
  soundemittersystem_srv, sourcevr, srcds_linux, bms_linux) was started and died with the drives;
  rerun it from scratch.

## Next steps when the drives are back

1. `git status`; commit this file.
2. Report without smoke (fast, writes linux.md):
   `NO_BUILD=1 JOBS=4 devtools/bytematch/bms/linux/tree_report.sh int2-i3`.
   No rebuild needed (the tree hasn't changed since build_int2-i3d).
3. Smoke separately: `NO_BUILD=1 SMOKE=each ...tree_report.sh int2-i3 > obj_logs/report_smoke.log`
   (rewrites linux.md with the smoke table), or run `smoke/smoke.sh --override` per module.
4. Comparison table in integration-2.md. Integration 1 (`reports/linux.md` before regeneration,
   variant i2): _srv + static libs 92.1% fn / 74.8% bytes; engine_srv 94.7/84.2; server_srv
   85.7/61.1; dedicated_srv 99.7/97.8; materialsystem_srv 98.6/82.4; client (map) 79.1/53.6.
   Lane last numbers: engine_srv 97.1/89.0 (engine-r3 rV), engine.so named 94.6% (cZ2);
   server_srv 88.7/69.1 (server-r2 m17x); client high-conf 94.7/88.6, all 88.7/70.3
   (client-r2 r15); stdshader_dx9 2135 exact / 76.2% bytes (render-r2 r4g);
   soundemittersystem_srv own 146/146 and dedicated_srv lane objects 1950/1953 (small-r2).
5. i386 subset: `IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 JOBS=2
   build_tree.sh int2-x86 libtier0 libtier0_srv libvstdlib_srv scenefilecache scenefilecache_srv
   soundemittersystem_srv sourcevr srcds_linux bms_linux`, then `wholefile_all.sh <worktree> int2-x86`.
6. Fill in integration-2.md's Bottom line, commit, report branch + SHA.

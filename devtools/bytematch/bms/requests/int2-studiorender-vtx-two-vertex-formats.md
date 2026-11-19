# studiorender_srv crashes on classic VTX files (for bms-small-r2, bms-headers-r2)

From integration 2 (`bms-int-2`, variant `int2-i3`). No patch, only findings.

## Symptom

Smoke with our `studiorender_srv.so` alone (everything else retail): SIGSEGV before
`ServerActivate` on `credits`, first model precache (`CSimpleBot::Precache` from
`CPrecacheRegister::LevelInitPreEntity`):

    R_AddVertexToMesh<0>+125  movss xmm0, [edi+0x10]   edi = 0x69650110
    <- R_StudioBuildMeshGroup <- R_StudioCreateSingleMesh <- R_StudioCreateStaticMeshes
    <- LoadModel <- CMDLCache::BuildHardwareData (retail datacache_srv) <- Mod_TouchAllData

Run: `obj_bms/int2-i3/smoke/run-studiorender_srv/` in the integration-2 worktree. Our
`datacache_srv`, `materialsystem_srv`, `shaderapiempty_srv` and `engine_srv` each pass alone;
studiorender_srv + datacache_srv fails the same way.

## Cause

`R_AddVertexToMesh<0>` itself matches retail up to the fault. The bad input is the `Vertex_t*`.
`small-vtx-vertex-int.patch` (bms-headers-r2 CHANGES entry 34) made `OptimizedModel::Vertex_t`
always 11 bytes with a 32-bit `origMeshVertID`. Retail supports both layouts and chooses one per
strip group with a new flag bit `0x10` in `StripGroupHeader_t::flags` (byte `+0x18`):

- flag set: 11-byte entries, `int origMeshVertID` at +4 (retail `lea eax,[esi+4*esi]; lea
  eax,[esi+2*eax]` = i*11, then `mov eax,[ecx+eax+4]`);
- flag clear: classic 9-byte entries, `unsigned short origMeshVertID` at +4 (`lea edx,[esi+8*esi]`
  = i*9, `movzx eax, word [edx+4]`), copied field by field into an 11-byte local `Vertex_t`
  (`[ebp-0x20c]` in retail `R_StudioBuildMeshGroup` @0x875d0, loop at 0x88000) whose address is
  passed to `R_AddVertexToMesh`.

Our build always strides by 11, so any model compiled with the classic format reads garbage
indices. Every `pStripGroup->pVertex(i)` site in `studiorender/studiorendercontext.cpp` (lines
394, 751/755, 833, 1177, 1342 at bms-int-2 cf23df13) needs the two-format access; these are the
non-matching functions in `studiorendercontext.o` (`CountFlexedVertices`, `R_StudioBuildMeshGroup`,
`BuildDecalBoneMap`, `R_StudioCreateSingleMesh`, `R_StudioBuildMorph`). The retail loop at
0x87fa6 shows the same flag test for the index-only reads, so an inline accessor in
`public/optimize.h` (for example `StripGroupHeader_t::GetOrigMeshVertID(i)` plus a flag name such
as `STRIPGROUP_USES_INT_VERTEX_ID = 0x10`) is likely what Crowbar wrote. Check datacache's VTX
byteswap (`StudioByteSwap`) for the same flag.

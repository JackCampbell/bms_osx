# Request intake for the tier lane (bms-tier-r3)

Scope: `tier0/ tier1/ mathlib/ vstdlib/ public/tier0/ public/tier1/ public/mathlib/
public/vstdlib/ utils/lzma/ tier2/ tier3/ appframework/` plus the lane-claimed `interfaces/` and
`public/interfaces/`. Scan with `reqscan.py` (patches) and `reqscan.py --notes` (prose notes);
both read every `bms-*` branch's `devtools/bytematch/bms/requests/`.

Measurement for every accepted patch: lane recipe (`build_tier.sh`, `meas.sh`), lane objects
against `libtier0_srv`, `libvstdlib_srv`, `engine_srv` and `dedicated_srv`. "0 lost" means no
function of those objects stopped matching.

## Scan 1 (2026-11-18 11:00, bms-tier-r3 on bms-xengine ec5fe4fd + bms-tier-r2 + bms-headers-r2)

| Patch (branch) | Files in scope | Decision | Evidence / effect |
|---|---|---|---|
| `headers-appsystem-tier1` (bms-headers-r2 and most lanes) | `public/tier1/tier1.h` | Applied (5f6899a9) | Retail `CTier1AppSystem<...>::Connect` is 48 bytes with no primary-system test; `GetTier` returns `APP_SYSTEM_TIER1`. Required to compile against bms-headers-r2's `CTier0AppSystem`. Lane: 0 lost. |
| `engine-tier1-gettier` (bms-engine*, int-1) | `public/tier1/tier1.h` | Applied (same change as above) | |
| `dedicated-appsystem-csgo` (bms-dedicated, small-r2, int-1) | `public/tier1/tier1.h`, `appframework/sdlmgr.cpp`, `public/interfaces/interfaces.h` | tier1.h: applied (as above). sdlmgr.cpp: applied. interfaces.h: superseded by the lane's full CS:GO `interfaces.h` (bms-tier). Headers parts are bms-headers-r2's. | sdlmgr only compiles on `$SDL` builds; it gains the three CS:GO `IAppSystem` methods. Also dropped the removed `bIsPrimaryAppSystem` argument from `vstdlib/processutils.cpp` (Windows-only TU). |
| `dedicated-stringpool` (bms-dedicated, small-r2, int-1) | `public/tier1/stringpool.h`, `tier1/stringpool.cpp` | Applied | filesystem_stdio `CStringPool(StringPoolCase_t)` builds an int-indexed tree with a case-selected less function (dedicated lane: filesystem_stdio +48). Lane: tier1 0 lost in engine/dedicated. |
| `small-utlstringmap` (small-r2, int-1) | `public/tier1/UtlStringMap.h` | Applied | CS:GO file byte for byte; datacache `precachesystem.o` static initializer exact. Lane: 0 lost. |
| `small-utlsymbol-find` (small-r2, int-1) | `public/tier1/utlsymbol.h` | Applied | vphysics `GetSurfaceIndex` inlines `LockForWrite`/`Find`/`UnlockWrite` (vphysics_srv +1). bms-tier-r2 saw no change in dedicated; still 0 lost here. |
| `tier-tier23-interfaces` (bms-tier*, many) | `tier2/tier2.cpp`, `tier3/tier3.cpp` | Applied (now in scope) | Globals move to `interfaces.cpp`; retail `ConnectTier3Libraries`, `DisconnectTier3Libraries`, `DisconnectTier2Libraries` are 5-byte functions. |
| `render-tier1-md5-tobase36` (bms-render*) | `public/tier1/checksum_md5.h` | Applied, plus the body | Retail `MD5_ToBase36` sits at the end of tier1 `checksum_md5.o` in engine_srv and dedicated_srv (with `szBase36Characters`). No CS:GO or leak source; reconstructed from disassembly. `checksum_md5.o` 11/11 exact (+1 named, +1 exact in both modules). |
| `cb-weapons-gamerules` (cb-weapons-r2) | `public/tier0/memalloc.h` | Applied (memalloc.h part only) | CS:GO `CMemZeroOnNew`; inline-only class, no codegen in lane objects. |
| `libs-tier0-telemetry` (libs, small-r2, int-1) | `public/tier0/vprof_telemetry.h` | Already in (bms-tier) | |
| `headers-cvar-tier` (bms-headers*) | `vstdlib/cvar.cpp` | Superseded | bms-tier-r2 implements the real `QueueMaterialThreadSetValue( ConVar*, const Vector& )` (vstdlib 343/343); the patch's empty stub conflicts. |
| `libs-tier1-appsystem`, `libs-tier1-convar`, `libs-tier1-utlmemory`, `libs-tier1-utlrbtree` (libs, small-r2, int-1) | `public/tier1/*` | Superseded | bms-tier/bms-tier-r2 carry the full versions (TF2 `utlrbtree.h`, signed `IsIdxValid`, Black Mesa `ConVar`, CS:GO `tier1.h`). |
| `cb-ai-convar-virtual-getters` (cb-ai), `cb-weapons-convar`, `cb-weapons-iconvar` (cb-weapons*, cb-world, cb-npc1) | `public/tier1/convar.h`, `iconvar.h` | Superseded | bms-tier-r2's `ConVar` has the same virtual getters and vtable plus the full 0x78 layout. |
| `tier-icvar-cvar-linkage`, `tier-icvar-vector` | `public/icvar.h` | Done by bms-headers-r2 | |
| `tier-appsystem` | headers | Superseded by bms-headers-r2's `IAppSystem` (no primary flag) | |
| `tier-engine` | engine | Still open for bms-engine-r3 | |

Prose notes read: `cb-ai-notes.md` (tier1 template differences in server code:
`CUtlMemory<T,unsigned short>::Grow` block layout, `CUtlMemory<int,int>::Grow` inlined into
`AddToTail`, `CUtlRBTree` constructor store order, `Find` keeping the index in a 16-bit slot) is
tracked as lane work, not a patch. Our `CUtlMemory<T,I>::Grow` is already identical to CS:GO's
(Kisak-Strike 9cec48a `public/tier1/utlmemory.h`), so the server differences are inlining
decisions in those TUs, not header text.

## Scan 2 (2026-11-18 11:30)

New: `server-r2-cb-weapons-gamerules.patch` (bms-server-r2) is the same blob as
`cb-weapons-gamerules.patch` (memalloc.h part already applied). New revisions of `cb-ai-notes.md`
and `cb-npc2-headers.md` only restate the template note above.

## Coordinator question: bms-tier-r2 245da0c3 (vmatrix by-value copy) vs server_srv

Kept. The commit only changes four out-of-line functions in `mathlib/vmatrix.cpp`; no server
TU can inline them (no LTO). `vmatrix.o` against server_srv: reference form 19296 exact bytes,
by-value form 20133 (+4 functions: `Vector3DMultiply`, `Vector4DMultiplyPosition`,
`MatrixTransformPlane`, `VMatrix::operator*(VPlane)`), 0 lost; the same +4 as in engine_srv.

bms-cb-npc1's `CFastHeadcrab::StartTask` (`npc_baby_headcrab.o`, 1814 bytes both sides) differs
in two spill slots around `CalcAbsolutePosition` + an inlined `GetAbsOrigin() + Vector` add:
`xmm1`/`xmm2` swapped between `[ebp-0x118]` and `[ebp-0x104]`. That is register allocation in
the server TU itself. cb-npc1 got bms-tier-r2 only through bms-server-r2 (merged together with
bms-headers), and the only bms-tier-r2 headers a server TU sees are `convar.h`/`iconvar.h`
(retail ConVar), `KeyValues.h` and `strtools.h`. Those are the candidates, not vmatrix.

## Requests from this lane

| Patch | Owner | Why |
|---|---|---|
| `tier-engine.patch` | bms-engine-r3 | Unchanged from bms-tier (see `requests/tier-requests.md`). |
| `tier-appsystemgroup.patch` | bms-headers-r2 | `public/appframework/IAppSystemGroup.h` as CS:GO's (Kisak-Strike 9cec48a), keeping the virtual `~IAppSystemGroup` and without `CreateAppWindow`/`SetAppWindowTitle` (retail vtable: 12 slots, dtor first, `LoadModuleDLL` last). Adds `ReloadModule`, `AddNonAppSystemFactory`, `RemoveNonAppSystemFactory`, `ReconnectSystems`, `LoadDependentSystems`, `ComputeDependencies`, `SortDependentLibraries`, `FindSystemName`, `SortLessFunc`, `sm_pSortDependencies`, all present in retail engine_srv and dedicated_srv; `GetErrorStage`/`m_nErrorStage` become `GetCurrentStage`/`m_nCurrentStage`, stage 1 is `DEPENDENCIES`. Layout unchanged (0x64). Needed by the lane's CS:GO `AppSystemGroup.cpp`. |
| `tier-filesystem-init-posix.patch` | bms-headers-r2 | `public/filesystem_init.cpp`: `FileSystem_GetFileSystemDLLName` has no `stat`/`filesystem_steam` fallback on Linux (retail engine_srv 0x64400, dedicated_srv 0x6a830, launcher 0x69d0: 632 bytes, 0x23c frame, returns `FS_OK` after the `filesystem_stdio` snprintf). With it `filesystem_init.o` is 50/50 exact (was 49/50). Same line count. engine, dedicated and launcher compile this file too. |
| `tier-imesh-end-nullcheck.patch` | bms-headers-r2 | `public/materialsystem/imesh.h`: Black Mesa's `CMeshBuilder::End` starts with `if ( !m_pMesh ) { DevMsg( "%s: %d - You have already drew me or something bad happened.\nI won't try to start drawing again, because mesh is nullptr!\n\n", __FUNCTION__, __LINE__ ); return; }`. Retail engine_srv has the string and four `CMeshBuilder::End(bool, bool)::__FUNCTION__` copies; the `__LINE__` argument is 0xd8e (3470), which the patch reproduces. tier2 `renderutils.o` 14/25 -> 25/25 (+11 functions, about 27 KB). Every module that inlines `CMeshBuilder::End` (engine, matsys, studiorender, client, shaders) should re-measure. |
| `tier-iprecachesystem-include-case.patch` | bms-headers-r2 | `public/datacache/iprecachesystem.h` includes `appframework/iappsystem.h`; the file is `IAppSystem.h`. It only builds because the macOS mount is case-insensitive. tier2.cpp now includes this header. |
| `tier-launcher-currentstage.patch` | bms-small-r2 | `launcher/launcher.cpp` calls `GetCurrentStage()` (retail has no `GetErrorStage`); against bms-small-r2's file. Needed to compile with `tier-appsystemgroup.patch`. |

## Integration 1 (bms-xengine 79fb2cc9)

`tier-build-image-env.patch` landed on bms-xengine (fcd00fdd) and was removed. The merge changed
nothing in the lane's paths.

## Scan 3 (2026-11-18 12:00, after integration 1)

| Patch (branch) | Files in scope | Decision | Evidence / effect |
|---|---|---|---|
| `cb-weapons-tokenset` (cb-weapons-r2) | `public/tier1/tokenset.h` (new) | Applied | CS:GO header (Kisak-Strike 9cec48a); template-only, no lane object includes it. Needed by Black Mesa's `DamageIDToClassname`/`ClassnameToDamageID`. |
| `engine-utlstringmap-initsize` (engine-r3) | `public/tier1/UtlStringMap.h` | Already in | Same constructor as the CS:GO `UtlStringMap.h` taken from `small-utlstringmap`. |
| `cb-weapons-gamerules` (now also as `server-r2-cb-weapons-gamerules`) | `public/tier0/memalloc.h` | Already in | |

## Request from bms-ccl-world-b: CS:GO mathlib camera / volume culler (ccl-world-b.md, no patch)

Applied. Kisak-Strike 9cec48a `public/mathlib/camera.h`, `volumeculler.h`, `aabb.h`, `vertexcolor.h`,
`mathlib/camera.cpp`, `mathlib/volumeculler.cpp` (added to `mathlib.vpc`). Black Mesa compiles both
.cpp files: built here, all 31 `camera.o` functions plus its static initializer and all 9
`volumeculler.o` functions are byte-exact in retail client.so (`camera.o` at 0x7aab50-0x7aef80 just
before `color_conversion.o`, `volumeculler.o` right after `vmatrix.o`; the client's mathlib members are
in alphabetical order). Adaptations, all codegen-neutral elsewhere: CS:GO's `Frustum_t` is
`FrustumCSM_t` (Black Mesa's name, already in `ssemath.h`); `camera.h` declares the `X_AXIS`/`Y_AXIS`/
`Z_AXIS`/`ORIGIN` names it uses (CS:GO's `MatrixAxisType_t` lives in `math_pfns.h`, where
`movieobjects` would clash); `aabb.h` defines an empty `schema` annotation; `volumeculler.h` includes
`tier0/memalloc.h` for `CAlignedNewDelete`. Supporting CS:GO inlines: `VMatrix::As3x4()` non-const,
`Vector::SmallestComponentValue`, two-argument `VectorMin`/`VectorMax`, `Snap`, `BoxSurfaceArea`,
`AbsSIMD`, `IsPlatformOSX()`.

Note for the client/build lanes: retail client.so also keeps tier2 `camerautils.o` copies of four of
the same functions (`ComputeViewMatrix(VMatrix*, const Camera_t&)` is byte-identical at 0x823e60), so
linking mathlib's `camera.o` and tier2's `camerautils.o` into one module may need attention.

## bms-small-r2 whole-file requests (5a5d9513)

| Patch | Files | Decision |
|---|---|---|
| `small-wf-tier1` | `tier1/strtools.cpp`, `tier1/convar.cpp`, `tier1/tier1.vpc`, `interfaces/interfaces.cpp`, new `interfaces/interfaces.vpc` | Applied (coordinator-approved together with the build patch). |
| `small-wf-build` | `gen_makefiles.sh` LIBS, `vpc_scripts/projects.vgc`, `vpc_scripts/source_posix_base.vpc` | Applied except the `image_env.sh` hunk (already on bms-xengine); coordinator granted the out-of-lane lines for this change. |
| `small-wf-headers` | `public/interfaces/interfaces.h`, `public/tier1/convar.h` (COMMAND_COMPLETION_MAXITEMS 1024), `public/tier1/strtools.h` | Applied (lane paths). The `public/p4lib/ip4.h` hunk (VP4001) is bms-headers-r2's; `interfaces.cpp` no longer includes `ip4.h`, so the lane does not need it. |

Measured on every retail `_srv` module that links tier1 (`meas_srv.sh`): +18 functions in each
(shaderapiempty_srv +3), 0 lost; tier0, vstdlib, mathlib, tier2, tier3, appframework unchanged.

## Console completion constants (coordinator question, bms-ui-r2 vs bms-tier / bms-small-r2)

Both values in `public/tier1/convar.h` match retail; no change.

- `COMMAND_COMPLETION_ITEM_LENGTH` 512: every symbol-bearing retail module mangles the item array as
  `char (*)[512]` and none as `[64]` (engine_srv 15, server_srv 12, dedicated/vstdlib/materialsystem
  _srv 5 each: `ConCommand::ConCommand(..., int (*)(char const*, char (*)[512]))`,
  `DefaultCompletionFunc`, `MapList_ListMaps`, the `Host_*_CompletionFunc`s). Retail GameUI.so's
  `CC_GameMenuCompletionFunc` (0x1ecc10) passes 0x200 to `V_snprintf` and advances the item pointer by
  0x200. bms-ui-r2's "64" comes from GameUI's name map, whose mangled name
  (`_ZL25CC_GameMenuCompletionFuncPKcPA64_c`) was taken from a compiled `BasePanel.o` built with the
  leak's header (`cref-order`, "compiled ... in BasePanel.o"), so it is not retail evidence.
- `COMMAND_COMPLETION_MAXITEMS` 1024: retail `ConCommand::AutoCompleteSuggest` (engine_srv 0x1e6000)
  reserves 0x8003c bytes of stack, a 0x80000 = 1024 x 512 `commands` array; GameUI's
  `CC_GameMenuCompletionFunc` stops at `slot > 0x3ff`. (Engine `Host_Map_f` keeps no completion array
  in retail: 0x9c-byte frame.)

## bms-ccl-world-b: "CS:GO-style VPROF" in C_CascadeLight::ClientThink (lane-ccl-world-b.md)

No tier0 change. On Linux CS:GO's `VPROF` expands to the same code as ours: `VPROF_1` uses
`TM_ZONE` (CS:GO) instead of `tmZone` (ours), and both are empty with telemetry off; CS:GO's
`CVProfScope` derives from `CVProfSnMarkerScope`, which outside PS3 is an empty class with an empty
constructor; `CVProfile::EnterScope`/`ExitScope` and `~CVProfScope` are identical.

Retail `C_CascadeLight::ClientThink` (client.so 0x5049e0, 299 B) and bms-ccl-world-b's object (378 B)
are identical except the exception landing pad: retail calls the out-of-line
`CVProfile::ExitScope` (0x247e90) before `_Unwind_Resume`, ours inlines it. Compiling their TU
(read-only, their tree at 3f44fab6) with a CS:GO-style `CVProfScope` gives the same 378 bytes. Our
engine builds already call the out-of-line `ExitScope` from landing pads (264-877 call relocations
per build, retail engine_srv 139), so the header produces retail's form; inlining it here is an
inline-budget decision in `c_env_cascade_light.cpp`.

## bms-small-r2: small-convar-queue-helper.patch (f161df32)

Taken in part. The helper goes into `ConVar::InternalSetValue` only, and the constructors with
min/max (+ callback) and min/max/comp (+ callback) swap definitions. `convar.o` is 127/127 in all 12
`_srv` modules that link it, its function order is unchanged (only `ConCommand::Dispatch` stays out
of place, as before), and whole-file `scenefilecache_srv` goes from 1,565 to 1,534 differing bytes
(variant `tierwf1`, i386 image, bms-small-r2's `SceneFileCache.cpp` as a local overlay).

Why not the whole patch:
- The helper adds an IPA inline candidate, and the six `Create` -> constructor edges tie at badness
  -3280, so their inline order (and so the constructors' emission order) follows the inliner's
  Fibonacci-heap state. Every helper variant moves one or two constructors, including the patch as
  sent (part of its 5,568 B). The emission order is a fixed permutation of definition order for a
  given heap state, so it can be inverted: with the helper in `InternalSetValue` only, swapping the
  two definitions gives retail's order back.
- Retail's order (`ChangeStringValue`, `ClampValue`, `Dispatch`, Vector, Float, Int) is the same in
  every BMS build from 2018 (3404616, GCC 4.8.1, other flags) to now, so it comes from structure, not
  a tie. The setters are emitted after `Dispatch.part.0` when they reach a newer call-graph node, an
  IPA-inlined copy of the helper's split part; the last call site inlined reuses the oldest node.
- Float was not ipa-split in retail: it passes `ClampValue` the address of its incoming parameter
  slot (`lea edx,[ebp+0xc]`), and GCC refuses to split a function with an addressable parameter.
- Int cannot take the helper: with it, the normal path is dominated by the branch on the result, so
  GCC's call heuristic marks both arms (71% and 29%, combined 50%), and the queue block is laid out
  inline with `nValue` in memory; retail has the inline form's 29%. Forms that keep Int exact (the
  `g_pCVar` part as a helper, a bool local, the branch inverted) are either early-inlined (no late
  node) or canonicalized to the same code. 81 per-setter combinations of inline/helper/template
  forms and four Int-only forms were measured (`tutry.sh`, `tuorder.py`); none gives retail's order
  with Int exact.

## bms-small-r2: small-keyvalues-color-note.md (016a18b8)

Taken, and it closes most of the long-standing `KeyValues.o` inline-budget gap. Two retail-backed
changes in `tier1/KeyValues.cpp`:
- `RecursiveSaveToFile` writes `TYPE_COLOR` like `TYPE_FLOAT`, with `char buf[48]` and
  `"%d %d %d %d"` over `m_Color[0..3]` (retail engine_srv `SaveKeyToFile.part.66` 0x1ec608 and
  `SaveToFile` twice; retail has no TODO string). TF2 and CS:GO both keep the TODO there.
- `RecursiveLoadFromBuffer` reads the overflow flag before the float scan, and the scan is
  `strtof` (retail 0x1f0092: `strtol`, `errno == ERANGE`, then `strtof`, the module's only
  `strtof` call). TF2, CS:GO and the leak call `(float)strtod` before the `errno` read.

`KeyValues.o` against engine_srv: 104/119 to 118/121 (retail's `SaveKeyToFile.part.66` split now
appears too). tier1 engine 980/995 to 994/997, dedicated 714/731 to 728/733 (+15 each); lost
`FromString`, which now calls the `KeyValues(const char*)` constructor where retail inlines it: the
unit stops at 12997 of 13000 (`inline-unit-growth`) and that edge needs 15. Remaining:
`FromString`, `SaveToFile` (4740 vs 4836) and `SaveKeyToFile.part.66` (3080 vs 3096, jump targets
and `ecx`/`edx` swaps), and `GetPtr` is emitted before `IsEmpty` (retail after). Raising the growth
limit to 31-33% makes it worse, so it is the last few inline choices, not headroom.

## Scan 10 (2026-11-18 22:20, after merging bms-xengine 2f2fc03f / integration 2)

`reqscan.py` now also covers `dmxloader/` and `public/dmxloader/` (the lane's round-3 paths). All
23 patches that touch the older paths were already decided above. One patch was new to this lane:

| Patch (branch) | Files in scope | Decision | Evidence / effect |
|---|---|---|---|
| `cb-weapons-dmxloader` (bms-cb-weapons-r2 d8f31c0c, now on most branches) | `public/dmxloader/dmxelement.h`, `dmxloader/dmxelement.cpp` | Header half landed through bms-headers-r2. The `dmxelement.cpp` stub (applied by integration, f1320318) is replaced by the reconstruction below. | |
| `tier-dmxloader-unpack-retail` (new, this lane) | `public/dmxloader/dmxelement.h` (bms-headers-r2), `particles/particles.cpp` (this lane since the coordinator assigned `particles/` to it) | `particles/` half committed by this lane; header half with bms-headers-r2. Needed by this lane's `dmxelement.cpp`, which does not compile without it. | Retail server_srv has only `UnpackIntoStructure( void*, const DmxElementUnpackStructure_t*, const char* )` (0xbc3a80, 905 B) and `AddAttributesFromStructure( const void*, const DmxElementUnpackStructure_t* )` (0xbc4220, 650 B); no size-taking forms. `CParticleSystemDefinition::ParseChildren` passes a NULL suffix (default argument). With the patch: dmxloader in server_srv 272/280 to 274/279 (89,622 to 91,177 exact B), `dmxelement.o` 45/45; particles `particles.o`+`psheet.o` 152 to 158 (`Read`, `Write`, `ParseChildren`, `ParseOperators`, `WriteChildren`, `WriteOperators`), 0 lost; engine_srv unchanged. |

## Scan 11 (part 6) and the `InsertBefore` question

No undecided patches. `reqscan.py` now also covers `particles/`.

| Item | Files | Decision | Evidence / effect |
|---|---|---|---|
| `CUtlVector::InsertBefore` as `inline` (coordinator, from bms-cb-ai-r3) | `public/tier1/utlvector.h` | **Rejected.** | Both overloads `inline`, 157 TUs recompiled on integration 2's tree (`hdrtry.sh ib2`, `hdrmeas.py`): **−610 exact functions, +38/−648**, in all 12 `_srv` modules (server_srv −297, engine_srv −67, libvstdlib_srv −35, materialsystem_srv −35, dedicated_srv −33, datacache_srv −28, studiorender_srv −26, vphysics_srv −23, soundemittersystem_srv −22, scenefilecache_srv −20, replay_srv −19, shaderapiempty_srv −5; table in `tier/data/insertbefore-inline.txt`). The losses include retail's own out-of-line `InsertBefore( int, const T& )` copies, which `inline` lets GCC inline everywhere (the `max-inline-insns-single` limit applies instead of `-auto`), so retail's declaration is not `inline`. That also rules out `inline` on that overload alone. CS:GO's `utlvector.h` agrees (both are plain templates). |

## Part 8: particles (outgoing requests)

| Patch (this lane) | Files, owner | Why | Effect (measured with it applied) |
|---|---|---|---|
| `tier-particles-attribute-table-struct` | `public/particles/particles.h`, bms-headers-r2 | Their `a74677ba` has retail's layout as six flat arrays. Retail has `CParticleAttributeAddressTable::CopyParticleAttributes(int,int) const` (server_srv 0xbf2260; `MoveParticle` calls it on the three tables), so the tables are CS:GO's struct with its `FORCEINLINE` accessors; the collection accessors become CS:GO's text, plus `GetAttributeMemory`/`GetPrevAttributeMemory` and the `CopyParticleAttributesToPreviousAttributes` declaration. Same layout and same inline code as theirs. | Needed by this lane's `particles.cpp` (`1d6ca55b`). server_srv particles.o 240/243; client.so particle TUs 1077/1082 high-confidence names. |
| `tier-particle-parse-manifest` | `game/shared/particle_parse.cpp`, bms-server-r2 | Retail defines both `GetParticleManifest` overloads in particles.o (0xbfd690, 0xbfd8b0) and none in particle_parse.o; `particles.cpp` now has them, so the game copy has to go (duplicate definition when server.so/client.so link). `#line 82` keeps the later lines. | particles.o +2 (both exact). |

## Part 9: particles (outgoing request)

`tier-particles-attribute-table-struct` landed (bms-headers-r2 `872f4a76`, merged in `95ff50d4`; identical to this lane's overlay apart from one trailing space).

| Patch (this lane) | Files, owner | Why | Effect (measured with it applied) |
|---|---|---|---|
| `tier-particles-m128-write-no-hushasserts` | `public/particles/particles.h`, bms-headers-r2 | `CParticleCollection::GetM128AttributePtrForWrite` wraps its three `Assert`s in `if ( !HushAsserts() )` (TF2/leak text). `HushAsserts` is a real tier0 call in release builds, so every inlined use calls it. CS:GO's accessor has the bare `Assert`s. Ours had 30 `HushAsserts` call sites in the particle objects; retail client.so has 2 in the particle range, both the source-level ones in `builtin_particle_render_ops.cpp` (`C_OP_RenderSpritesTrail::Render` 0x804050, `C_OP_RenderSprites::RenderSpriteCard` 0x80a1c3). | See part 9 in lane-tier.md. |
| `tier-particles-interpolated-rendering` | `public/particles/particles.h`, bms-headers-r2 | CS:GO's `CParticleCollection::IsUsingInterpolatedRendering()` without the `m_bFrozen` term (BMS has no `m_bFrozen`). Retail `CGeneralSpin::Operate` (client.so 0x7ef010) computes exactly `m_flTargetDrawTime < m_flCurTime && m_flTargetDrawTime >= m_flPrevSimTime && m_pPreviousAttributeMemory` right after the zero-rate return, as CS:GO's `bIsInterpolating`. | Needed by `tier/cgeneralspin-interpolating.patch` (this lane, not committed until the header lands): retail skips the whole spin loop while interpolating. Best form found (early `return` before the loop) has retail's frame and `this` register, 666 vs 658 B, not exact yet; no function gained or lost. |

CValidatableThread question from bms-headers-r2 (studiobyteswap inline budget): ruled out, note `requests/tier-note-cvalidatablethread.md` (`5030fb7a`).

Scan 12 (part 9): no undecided patches. `cb-weapons2-tier-utlbuffer-getuint64` (bms-cb-weapons2 617051a0) is the `CUtlBuffer::GetUint64()` request landed in `e37e8985` (part 7).

## Part 10

Both part 9 requests landed in bms-headers-r2 `912396b2` (CHANGES 77), merged in `882b098a` (and `3e080a4e` in `e711959b`). The `CGeneralSpin` half is committed (`0fc26fda`) and `tier/cgeneralspin-interpolating.patch` is gone.

Scan 13 (part 10): no undecided patches.

| Patch (this lane) | Files, owner | Why | Effect (measured with it applied) |
|---|---|---|---|
| `tier-nihi-shield-params-vector` | `public/materialsystem/imaterialsystem.h`, bms-headers-r2 | `GPU_NIHI_SHIELD_DATA_t` +0x24 as `Vector m_vecParams; float m_flParamsW;`. bms-headers-r2 `3b834820` (CHANGES 46) made it one `Vector4D` and saw no metric change, but the fresh `tfr1` build shows it costs `CShaderAPIEmpty::GetNihiShieldState` (integration 2 had it exact with `int[3]` + `float`). Retail shaderapiempty_srv 0x9e90 copies the static dummy state with movss for +0x4..+0x20 (two `Vector4D`s, user copy constructor), plain dword moves for +0x24/+0x28/+0x2c and movss for +0x30: a trivially copyable `Vector` then a `float`, which also fits their origin/colour reading. Same size and offsets; client code that wrote `.w` uses `m_flParamsW`. | shaderapiempty.o vs shaderapiempty_srv: 740/741 -> 741/741. |

Note for bms-server-r2 (coordinator question): `requests/tier-note-callqueue.md` (`12af51e0`); `tslist.h`/`callqueue.h` need no change.

Scan 14 (part 11): `reqscan.py` now also covers the paths this lane took over (`vpklib/`, `bitmap/`, `ivp/`, `vphysics/`, `datacache/`, `studiorender/`, `scenefilecache/`, `soundemittersystem/`, `materialsystem/shaderapiempty/`). Four patches had no entry:

| Patch | Files, from | Decision |
|---|---|---|
| `small-vpklib-crypto` | `vpklib/vpklib.vpc`, bms-small-r2 (on bms-cb-weapons2) | **Landed.** `common/crypto.cpp` in vpklib's "Crypto" folder ahead of `simplebitstring.cpp` (retail dedicated_srv links crypto.o between packedstore.o and simplebitstring.o); the lane's generated makefile already had it and crypto.o is exact there. |
| `matsys-bitmap` | `bitmap/imageformat.cpp`, bms-cb-ai-r3's copy | Same text as `04e08697`'s `D3DFormatToImageFormat` (the patch reverse-applies); nothing more to do. |
| `headers-lightstate-staticlight-tier` | `materialsystem/shaderapiempty/shaderapiempty.cpp`, bms-ccl-npc-weapons | Already in the tree (`e59fae7c`, the `LightState_t::m_bStaticLight` rename). |
| `render-shareable-lock-shaderapiempty` | `materialsystem/shaderapiempty/shaderapiempty.cpp`, bms-render-r2 | Landed as `f3f7ed3f` (`CompareExchangeShareableTextureLock` returns `uint32`); the patch no longer applies because the tree has it. |

## Windows intake (2026-11-20, bms-win-r1 229959a3a)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`), base vs patched files
mounted read-only, then `tier/seccmp.py` (every non-debug section, relocations, symbols) and strict
`fnmatch_named.py`. Driver and results: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-bitmap-d3dformat-tables` | `bitmap/imageformat.cpp` | **Landed** (`f2686879`), no `#ifdef` | Code, relocations and symbols identical; strict 8/8 in materialsystem_srv, engine_srv, engine.so (`.r3d`). `.rodata` gains: `ImageFormatToD3DFormat`'s `CSWTCH.66` (200 B) had 12 default entries; patched it equals retail's table in both `_srv` modules and occurs in stripped engine.so/materialsystem.so (the old one doesn't). |
| `win-r1-ivp-scoped-precision-msvc` | `ivp/ivp_physics/ivp_physics.hxx` | **Landed** (`285ebb10`) | With the next row: all 195 ivp+vphysics TUs identical; ivp 3415/3448, vphysics 1365/1372 unchanged. |
| `win-r1-ivp-msvc-fixes` | `base_math.h`, `qhull_geom2/io/poly2.cxx`, `ivp_core.cxx`, `ivu_types.hxx` | **Landed** (`d25eb767`) | As above; qhull `.s` identical even in debug info. Rechecked after merging bms-small-r2 `5519e61f` (9 TUs, identical). |

## Windows intake round 2 (2026-11-20, bms-win-r1 8dffd2d59) & Vector::IsValid (bms-engine-r3 e52806f1c)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`), `tier/seccmp.py`, and
strict `fnmatch_named.py` (with `.r3d` for stripped modules). Drivers and objects:
`/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/{win2,vecvalid}/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-ivp-win-layouts` | `base_types.h`, `ivp_friction.hxx`, `ivp_core.hxx`, `ivp_real_object.hxx`, `ivu_linear.{cxx,hxx}`, `ivu_types.hxx` | **Landed** (`fc1cefdc4`), as written | All 195 ivp+vphysics TUs: `seccmp` 189/195 identical; **vphysics_srv +7 exact (+6,791 B, 0 losses)**: ivp 3425/3448 -> 3431/3449 (`ivp_car_system` `.part.6`, all 4 remaining misses in `ivp_controller_raycast_car` -> 100% TU, `ivp_friction` `friction_force_local_constraint_2d_wheel`), vphysics 1367/1372 -> 1368/1372 (`physics_airboat` `DoSimulationSteering` -> 100% TU); combined 4782/4810 -> 4789/4811. |
| `win-r1-ivp-physics-ob2` | `ivp/ivp_physics/ivp_physics.vpc` | **Landed** (`5d8d78371`), as written | `$Compiler [$WINDOWS]` only; `vpc_linux_leak` regenerated `ivp_physics_linux32.mak` and `ivp_physics_linux32_srv.mak` byte-identical before/after and vs worktree. |
| `win-r1-convar-accessors-win` | `public/tier1/convar.h` | **Landed** (`0ce779f38`), `#ifdef _MSC_VER` + `#line 500` | Tested unguarded across 183 TUs (`tier1_srv` 43, `tier1` 43, `vstdlib_srv` 8, `dedicated_srv` 18, `datacache_srv` 8, `studiorender_srv` 12, `vphysics_srv` 23, `engine_srv` 27, `engine` 9): unguarded `GetVector()` regresses `_ZNK6ConVar9GetVectorEv` (98 B, `y`/`z` order swapped) in `convar.o` (engine_srv 971->970, dedicated_srv 723->722, libvstdlib_srv 659->658, engine.so `.r3d` 1022->1021) and `cl_bounded_cvars.o` (engine.so `.r3d` 642->641), and unguarded `GetFloat()` swaps `xmm1`/`xmm2` in `snd_dma.o` `S_Update`. Guarded with `#ifdef _MSC_VER` + `#line 500` (preserving Assert lines 610/698/704): Windows gets exact `win-r1` code; Linux is 100% byte-identical (`seccmp` 0 diffs on `convar.o` srv/nrm, `cl_bounded_cvars.o`, `snd_dma.o`). |
| `engine-tier-vector-isvalid-fltmax` | `public/mathlib/vector.h` (+ `vphysics/physics_shadow.cpp` cleanup) | **Landed** (`78f98d256`, `7622f5477`), as written | 89 TUs across 6 modules, 0 losses: `engine_srv` (7 TUs, er3 `bcd415cca`) 433->435/443 (+1,355 B: `Overlay_BuildBasis`, `CreateFragments`; `&&` and component-wise score +0), +`wip-enginetrace-isvalid` `enginetrace.o` 82->84/84 (+2,473 B, `TraceRay`); `engine.so` (`.r3d`, 4 TUs) 383->385/396 (+1,355 B) + `enginetrace.o` 91->92/92 (+2,345 B); `client.so` (`.r3d`, 13 TUs, int4 `0e721ee8c`) 1399->1403/1536 (+17,358 B: `C_BaseAnimating::BuildTransformations`, `C_BasePlayer::InFirstPersonView`, `C_BasePlayer` C1/C2); `server_srv` (18 TUs, int4) 2746->2746/2954 (+0/-0); `mathlib_srv` 24/24 identical; `vphysics_srv` 23/23 identical (and simplified `physics_shadow.cpp` `GetLastImpulse` 1/1 identical, 135/135 exact). |

## Windows intake round 3 (2026-11-20, bms-win-r1 b6ecc09e1)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`), `tier/seccmp.py`,
`tier/cvorder.py`, and strict `fnmatch_named.py`. Objects:
`/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win3/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-convar-xorfloat-inplace` | `tier1/convar.cpp` | **Landed** (`c7bc0a24f`): `XorFloat` in-place + `InternalSetVectorValue` compare order unguarded; `InternalSetVectorFromString` switch guarded `#ifdef _MSC_VER` (+ `#line 824`) | Per-hunk test on both `tier1_linux32_srv.mak` and `tier1_linux32.mak`: `XorFloat` in-place (`h1`), `InternalSetVectorValue` compare order (`h3`), and both together (`h13`) are 100% identical to base (`seccmp` 1/1 identical on srv & nrm, strict 127/127 = 23,577/23,577 B vs `engine_srv`/`libvstdlib_srv`/`dedicated_srv`, `cvorder` 0/105 misplaced). Unguarded `InternalSetVectorFromString` switch (`h2`/`full`) regresses Linux `convar.o` 127/127 -> 114/127 (23,577 -> 13,009 B, -13 fns / -10,568 B) and shifts 34 functions in `cvorder`. Final guarded form (`c7bc0a24f`): `seccmp` 1/1 identical on srv & nrm, 127/127, 0/105 misplaced. |
| `win-r1-convar-cvvalue-zero` | `tier1/convar.cpp` | **Already landed** (`3fbd01e94`, `memset` x3 + `V_memset` at `InternalSetValue`) | Superseded by `3fbd01e94` (already dropped from `bms-win-r1`'s `build.py` `OVERLAYS`): Windows `convar.obj` is function-for-function identical to 4x `memset` while Linux keeps 127/127 and `cvorder` 0/105 misplaced (4x `memset` misplaces 10). |

## Windows intake round 4 (2026-11-20, bms-win-r1 916cfd79e & bms-win-r2 71b41636f)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py` (with `.r3e` for `launcher.so`). Objects:
`/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win4/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-ivp-inline-isqrt` | `ivp/ivp_utility/ivu_linear.{cxx,hxx}` | **Landed** (`3ac6ba7d2`), as written | `seccmp` 20/20 identical across `ivp_physics_linux32_srv.mak` & `ivp_physics_linux32.mak` (7/7 each: `ivu_linear`, `ivp_mindist_mcases`, `ivp_friction`, `ivp_mindist_event`, `ivp_mindist_friction`, `ivp_core`, `ivp_car_system`) and `vphysics_linux32_srv.mak` & `vphysics_linux32.mak` (3/3 each: `physics_object`, `physics_constraint`, `physics_shadow`); strict vs `vphysics_srv.so` 831/832 (99.9%, 197,294/197,809 B) unchanged, 0 losses. |
| `win-r2-tier-keyvalues-appsystem` | `tier1/KeyValues.cpp`, `appframework/AppSystemGroup.cpp` | **Landed** (`86b79645d`): `KeyValues.cpp` as written (`#ifdef _MSC_VER` / `#ifndef _MSC_VER` + `#line`); `AppSystemGroup.cpp` `SortLessFunc` unguarded `return false;` (+ `#line 446`) | `KeyValues.o`: `seccmp` 1/1 identical on `tier1_linux32_srv.mak` and `tier1_linux32.mak`; strict vs `engine_srv.so` 118/121 (97.5%, 39,964/48,651 B) unchanged. `AppSystemGroup.o`: guarded form is `seccmp` 1/1 identical on srv & nrm; unguarded `SortLessFunc` matches retail Linux as well as Windows (**+1 exact, +437 B, 0 losses**): `engine_srv.so` **75/76 -> 76/76 (100.0% FULL TU, 21,041/21,041 B)**, `dedicated_srv.so` **72/76 -> 73/76 (18,643 B)**, `launcher.so` `.r3e` **72/76 -> 73/76 (18,643 B)**. |

## Windows intake round 5 (2026-11-20, bms-win-r1 064c2bd5a)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py`. Objects:
`/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win5/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-vstdlib-jobthread` | `vstdlib/jobthread.cpp` | **Landed** (`f08846111`), as written (`#ifdef _MSC_VER` / `#else` / `#endif` + `#line 321`) | `seccmp` 1/1 identical on both `vstdlib_linux32_srv.mak` and `vstdlib_linux32.mak`; strict vs `libvstdlib_srv.so` `jobthread.o` 125/125 (100.0% FULL TU, 31,942/31,942 B) unchanged, 0 losses. |
| `win-r1-vphysics-win-fixes` | `ivp/ivp_intern/ivp_controller_phantom.cxx`, `ivp/ivp_intern/ivp_friction.cxx`, `ivp/ivp_intern/ivp_mindist_friction.cxx` | **Landed** (`6f0f162b1`), unguarded as written | `seccmp` 6/6 identical (3/3 each on `ivp_physics_linux32_srv.mak` & `ivp_physics_linux32.mak`: `ivp_controller_phantom.o`, `ivp_friction.o`, `ivp_mindist_friction.o`); strict vs `vphysics_srv.so` 148/148 (100.0%, 3/3 FULL TUs, 41,065/41,065 B) unchanged, 0 losses. |

## Windows intake round 6 (2026-11-20, bms-win-r1 3358730e5)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, `tier/cvorder.py`, and strict `fnmatch_named.py` (with `.r3f` for `engine.so`).
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win6/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-convar-getstring-local` | `public/tier1/convar.h` | **Landed** (`2d8962d1c`), unguarded as written | `seccmp` across 33 `GetString`-calling TUs in 8 makefiles (`tier1_srv` 5, `tier1_nrm` 2, `vstdlib_srv` 1, `vstdlib_nrm` 1, `datacache_srv` 1, `vphysics_srv` 1, `engine_srv` 15, `engine_cli` 7): 32/33 100% identical, `sys_dll2.o` differs only in `.rodata.str1.1` `__TIME__` (0 `.text`/reloc/symbol diffs). `convar.o` `cvorder`: 105/105 named, 0 misplaced; strict 127/127 (100.0% FULL TU, 23,577/23,577 B) vs `engine_srv.so`, `libvstdlib_srv.so`, `dedicated_srv.so`. Strict fnmatch unchanged (0 losses): `tier1_srv` 256/259 (65,518/74,205 B), `vstdlib_srv` `cvar.o` 90/90 (100.0% FULL TU, 12,219/12,219 B), `engine_srv` (15 TUs) 1,122/1,171 (280,709/328,051 B), `engine_cli` (7 TUs, `.r3f`) 709/783 (228,445/321,579 B). |
| `win-r1-vphysics-win-fixes2` | `ivp/ivp_intern/ivp_controller_phantom.cxx`, `vphysics/physics_object.cpp` | **Landed** (`7f685ff21`): `ivp_controller_phantom.cxx` unguarded as written; `physics_object.cpp` `WrapRestoredAngles` + call guarded `#ifdef _MSC_VER` (+ `#line 1922`) | `ivp_controller_phantom.o` (unguarded): `seccmp` 2/2 identical (`ivp_physics_linux32_srv.mak` & `ivp_physics_linux32.mak`); strict vs `vphysics_srv.so` 47/47 (100.0% FULL TU, 8,989/8,989 B) unchanged, 0 losses. `physics_object.o`: unguarded patch regresses `_Z20RestorePhysicsObjectRK19physrestoreparams_tPP14CPhysicsObject` exact (925 B) -> named_diff (933 B) (-1 fn, -925 B; `fprem`/`mulss` and clamp `cmp` order differ on GCC 4.8), dropping 129/129 (22,375 B) -> 128/129 (21,450 B). Guarded `#ifdef _MSC_VER` (+ `#line 1922`): `seccmp` 2/2 identical (`vphysics_linux32_srv.mak` & `vphysics_linux32.mak`); strict vs `vphysics_srv.so` 129/129 (100.0% FULL TU, 22,375/22,375 B) unchanged, 0 losses. |

## Windows intake round 7 (2026-11-20, bms-win-r2 45fd50bf8)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, `tier/cvorder.py`, and strict `fnmatch_named.py` (with `.r3f` for stripped modules).
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win7/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r2-headers-convar-forceinline` | `public/tier1/convar.h` | **Landed** (`a2d021afd`), unguarded as written | `FORCEINLINE_CVAR` expands to `inline` on POSIX (`FORCEINLINE` on `_WIN32`). `seccmp` across 18 TUs in 6 makefiles (`tier1_srv` 5, `tier1_nrm` 2, `vstdlib_srv` 1, `vstdlib_nrm` 1, `engine_srv` 6, `engine_cli` 3): 18/18 100% identical (0 diffs). `convar.o` `cvorder`: 105/105 named, 0 misplaced; strict 127/127 (100.0% FULL TU, 23,577/23,577 B) vs `engine_srv.so`, `libvstdlib_srv.so`, `dedicated_srv.so`. Strict fnmatch unchanged (0 losses): `tier1_srv` (5 TUs) 477/482 (115,668/124,787 B), `vstdlib_srv` `cvar.o` 90/90 (100.0% FULL TU, 12,219/12,219 B), `engine_srv` (6 TUs) 531/548 (161,371/186,247 B), `engine_cli` (3 TUs, `.r3f`) 297/337 (87,349/130,706 B). |
| `win-r2-tier-bitmap-dxt-rgba16f` | `bitmap/colorconversion.cpp`, `bitmap/stb_dxt.h` | **Landed** (`4c34b3414`), unguarded as written | Tested per-hunk & combined on both `bitmap_linux32_srv.mak` and `bitmap_linux32.mak` (`stb_dxt.h` is included only by `colorconversion.cpp`). Hunk 1 (`colorconversion.cpp` `RGBA16F_To_RGBA8888`): `seccmp` 2/2 100% identical vs base on srv & nrm (1,291 B exact). Hunk 2 (`stb_dxt.h` `minp = NULL, maxp = NULL`) & combined (`seccmp` 2/2 identical to hunk 2; srv == nrm 1/1): **improves Linux across every bitmap-linking module, 0 losses** (`_Z22stb_compress_dxt_blockPhPKhii` 5,274 B `named_diff` -> 5,287 B **exact**): `materialsystem_srv.so` **93/94 -> 94/94 (100.0% FULL TU, 39,401/39,401 B, +5,287 B)**; `client.so` `.r3f` **93/94 -> 94/94 (100.0% FULL TU, 39,401/39,401 B, +5,287 B)**; `engine.so` / `replay.so` / `GameUI.so` `.r3f` **85/89 -> 89/89 (100.0% named, 33,375/33,375 B, +4 `CompressSTB` exact +1,744 B; `found_anywhere` 93/94 -> 94/94)**; `shaderapidx9.so` / `vguimatsurface.so` `.r3f` **86/90 -> 90/90 (100.0% named, 33,434/33,434 B, +4 exact +1,744 B; `found_anywhere` 93/94 -> 94/94)**. |

## Windows intake round 8 (2026-11-20, bms-win-r1 f9090270f)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py` (with `.r3f` for `filesystem_stdio.so`).
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win8/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-vpklib-packedstore-ctor` | `vpklib/packedstore.cpp` | **Landed** (`305afc108`), unguarded as written | Tested per-hunk & combined on both `vpklib_linux32_srv.mak` and `vpklib_linux32.mak` (`packedstore.o`; srv == nrm 1/1 identical on every variant). Hunk 1 (`if (!bLegacy) sprintf(..._dir.vpk) else sprintf("%s", ...)`): `seccmp` 2/2 100% identical vs base on srv & nrm. Hunk 2+3 (early `return;` on non-VPK header, drop `bNewFileFormat`) & full patch (`seccmp` 2/2 identical to hunk 2+3, live tree 2/2 identical to `full`): **improves Linux with 0 losses, completing `packedstore.o` and `vpklib` to 100.0% FULL TU/LIB** (`_ZN12CPackedStoreC1EPKcPcP15IBaseFileSystemb` and `_ZN12CPackedStoreC2EPKcPcP15IBaseFileSystemb` each 5,291 B `named_diff` -> **5,157 B exact**, +10,314 B exact): `dedicated_srv.so` **105/107 -> 107/107 (100.0% FULL TU, 62,336/62,336 B, +2 exact, +10,314 B, 0 wrong_target/wrong_literal)**; `filesystem_stdio.so` `.r3f` **104/106 -> 106/106 named (100.0% named, 62,277/62,277 B, +2 exact, +10,314 B; sole non-named is `_GLOBAL__sub_I_packedstore.cpp` 59 B)**; `dedicated.so` (`dedicated.lnx.retail.map`) **92/95 -> 93/95 (+1 exact `C2`, +5,157 B; `C1` unnamed in map)**. |

## Windows intake round 9 (2026-11-20, bms-win-r2 ae59cb3f8)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, `tier/cvorder.py`, and strict `fnmatch_named.py`.
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win9/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r2-headers-utlmemory-signed-index` | `public/tier1/utlmemory.h` | **Landed** (`af54fad94`), unguarded as written | Replaces `m_pMemory[(uint32)i]` with `m_pMemory[i]` in all 4 `CUtlMemory<T,I>::operator[]` / `Element` overloads (fixes SIB base/index on MSVC across Windows DLLs). `seccmp` across 31 TUs in 11 makefiles (`tier1_srv` 9: `convar`, `KeyValues`, `stringpool`, `datamanager`, `utlbuffer`, `utlbinaryblock`, `utlbufferutil`, `utlstring`, `utlsymbol`; `tier1_nrm` 4; `vstdlib_srv` 3: `cvar`, `KeyValuesSystem`, `jobthread`; `vstdlib_nrm` 2; `appframework_srv` 1: `AppSystemGroup`; `vpklib_srv` 1: `packedstore`; `datacache_srv` 3: `datacache`, `mdlcache`, `studio_virtualmodel`; `studiorender_srv` 2: `r_studiodecal`, `studiorendercontext`; `dmxloader_srv` 2: `dmxelement`, `dmxloader`; `particles_srv` 1: `particles`; `engine_srv` 3: `host`, `net_chan`, `sv_main`): **31/31 100% identical (0 diffs in all non-debug sections, relocations, and symbols)**; 27/31 `.s` byte-identical even with debug info (4 differ solely in `.debug_info`). `convar.o` `cvorder`: 105/105 named, 0 misplaced. Strict fnmatch across all 9 `_srv` sets (2,151/2,186 exact, 615,862/671,690 B): 100% unchanged, 0 losses (`tier1_srv` 467/470, `vstdlib_srv` 264/264, `appframework_srv` 76/76, `vpklib_srv` 107/107, `datacache_srv` 378/387, `studiorender_srv` 201/206, `dmxloader_srv` 82/82, `particles_srv` 241/243, `engine_srv` 335/351). |

## Windows intake round 10 (2026-11-20, bms-win-r1 22f7192c8)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, `tier/tdiff.py`, and strict `fnmatch_named.py` vs `vphysics_srv.so`.
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win10/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-vphysics-win-fixes3` | `local_constraint_system.cpp`, `ivp_mindist_minimize.cxx`, `ivp_controller_raycast_car.cxx`, `ivp_sim_unit.cxx`, `ivu_quat.cxx` | **Landed** (`bc0407d54`): `local_constraint_system.cpp`, `ivp_sim_unit.cxx`, and `ivp_mindist_minimize.cxx` `p_minimize_FF` unguarded (+ `#line 464`); `ivp_mindist_minimize.cxx` `recalc_invalid_mindist` `#ifdef _MSC_VER` (`win-r1` exact) / `#else` (Linux `while(1)` without `pierce_counter`, `#line 228`/`#line 231`); `ivp_controller_raycast_car.cxx` & `ivu_quat.cxx` guarded `#ifdef _MSC_VER` (+ `#line`) | Unguarded patch regressed 2 Linux functions (`CalcSteeringForces` -712 B, `set_interpolate_smoothly` -373 B). Final live tree across all 5 TUs (`havana_constraints_linux32_{srv,}.mak` & `ivp_physics_linux32_{srv,}.mak`): **+2 exact, +3,098 B, 0 losses vs `vphysics_srv.so` (185/188 -> 187/188, 35,356 -> 38,454 B)**: `ivp_mindist_minimize.o` **18/20 -> 20/20 (100.0% FULL TU, 5,929 -> 9,027/9,027 B: `recalc_invalid_mindist` 481 B exact + `p_minimize_FF` 2,617 B exact; MSVC `CORE;` line numbers verified 100% identical to `win-r1`)**; `ivp_sim_unit.o` `seccmp` 2/2 identical (**56/56 FULL TU, 12,863 B**); `local_constraint_system.o` **32/33 unchanged (3,903/5,553 B)** with `apply_effector_PSI` strictly closer to retail (1,677 -> 1,650 vs 1,632 B, `tdiff` diffs 187 -> 159); `ivp_controller_raycast_car.o` `seccmp` 2/2 identical (**60/60 FULL TU, 8,946 B**); `ivu_quat.o` `seccmp` 2/2 identical (**19/19 FULL TU, 3,715 B**). |
| `win-r1-headers-vector-isvalid-msvc` | `public/mathlib/vector.h` | **Landed** (`93d9fe331`), as written (`#ifdef _MSC_VER` / `#else` / `#endif`) | `seccmp` across 8 TUs in 4 makefiles (`mathlib_srv` 2: `mathlib_base`, `vmatrix`; `mathlib_nrm` 2; `vphysics_srv` 2: `physics_shadow`, `physics_object`; `engine_srv` 2: `Overlay`, `enginetrace`): **8/8 100% identical (0 diffs)**. |

## Windows intake round 11 (2026-11-20, bms-win-r1 063ede1a5)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py` vs `vphysics_srv.so`.
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win11/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r1-vphysics-friction-dot` | `ivp/ivp_intern/ivp_friction.cxx` | **Landed** (`2e144a6cb`), unguarded as written | `seccmp` **2/2 100% identical (0 diffs)** across `ivp_physics_linux32_srv.mak` and `ivp_physics_linux32.mak`; strict vs `vphysics_srv.so` `ivp_friction.o` **90/90 exact (100.0% FULL TU, 25,176/25,176 B)** unchanged, 0 losses. |

## Windows intake round 12 (2026-11-20, bms-win-r2 35a81ad96)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py` vs `server_srv.so` and `client.so` (`client.lnx.retail.map`).
Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win12/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r2-tier-particles-simulate` | `particles/particles.cpp` | **Landed** (`2bb9746dc`), unguarded as written | Moves `bool bSaveOldValuesForInterpolation = false;` directly above `while( flRemainingDt > 0.0 )` in `CParticleCollection::Simulate` (same line count). `seccmp` **2/2 100% identical (0 diffs)** across `particles_linux32_srv.mak` and `particles_linux32.mak` (`srv == nrm` 1/1 identical); strict `particles.o` unchanged, 0 losses: `server_srv.so` **241/243 exact (65,082/65,546 B)**, `client.so` (`client.lnx.retail.map`) **213/223 exact (51,993/58,419 B)**. |

## Cross-lane unblocker & final non-100% pass (2026-11-20, part 27)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, `tier/tdiff.py`, GCC `-fdump-tree-optimized` / `-fdump-ipa-inline`, and strict
`fnmatch_named.py`. Objects and dumps: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/pass13/`.

| Item | Files | Decision | Evidence / effect |
|---|---|---|---|
| `utlhashtable.h:438` (`bms-cb-weapons-r3` `SetupPreservedEntList` 4 unmasked B) | `public/tier1/utlhashtable.h` | **No header change (already retail's exact source)** | Checked Kisak-Strike 9cec48a (`utlhashtable.h:438` byte-identical to ours), tested 6 header variants (`u1`..`u6`: swapped `<`/`>` operands and cached `curSize = m_table.Count()`) on `bms-cb-weapons-r3` `bm_mp_gamerules.cpp`, and dumped `-fdump-tree-optimized`. Even though `utlhashtable.h:438` already writes `m_table.Count() > m_nMinSize*2`, GCC 4.8 PRE creates `prephitmp_200 = PHI <_63, pretmp_33>` for `m_table.Count()` with SSA version `200 > 109, 112` (`_109 = newSize*4`, `_112 = m_nMinSize*2`), so `tree_swap_operands_p` canonicalizes BOTH to `_109 < prephitmp_200` and `_112 < prephitmp_200` (`cmp ecx, eax; jge` and `cmp edx, eax; jge`) regardless of header operand order; caching `curSize` additionally flips `0x348` (`jg` -> `jle`/`jmp`). Retail's `cmp eax, ecx; jle` / `cmp eax, edx; jle` occurs when `prephitmp` recycles a lower SSA version `< 109` from GCC's freelist (like `pretmp_33`), which depends on `SetupPreservedEntList`'s own SSA freelist state in `bm_mp_gamerules.cpp`, not `utlhashtable.h`. |
| `particles/particles.cpp` last 2 misses (`241/243` on `server_srv.so`) | `particles/particles.cpp` | **Deferred (0-regression gate)** | Both remaining misses are 100% root-caused: (1) `CParticleCollection::operator new(size_t, int, const char*, int)` (84 vs 79 B) calls `MemAlloc_AllocAlignedFileLine(nSize, 16, pFileName, nLine)` (matches Kisak-Strike 9cec48a:958 -> **79/79 B exact** in BOTH `server_srv.so` and `client.so`; `CWorldCollideContextData` and `CParticleOperatorInstance` stay `MemAlloc_AllocAligned` 84 B exact); (2) `CParticleSystemMgr::UncacheAllParticleSystems` (380 == 380 B) returns early on `if ( !m_pParticleSystemDictionary ) return;` before `FlushAllSheets()` -> **380/380 B exact** in `server_srv.so`. However, `particles.cpp` sits on `--param inline-unit-growth` (35 hits on `CUtlMemory<CParticleOperatorInstance*>::Purge()` in `~CParticleSystemDefinition`), and adding `MemAlloc_AllocAlignedFileLine` raises initial unit size `12024 -> 12052` (+28), raising the 30% cap enough to inline 1 extra `Purge()` into `~CParticleSystemDefinition` D1/D2 (`2054 -> 2030 B`, losing 2x 2,054 B = -4,108 B); changing `UncacheAllParticleSystems` alone also flips the Fibonacci-heap tie between the `+0x22c` and `+0x240` `Purge()` call sites in D1/D2. Kept unmodified until the ~28-statement unit-size gap is found cleanly. |
| `HAVOK_MOPP` unused overloads in `ivp/` (`vphysics_srv.so`) | `ivp_compact_ledge_solver.{hxx,cxx}`, `ivp_rot_inertia_solver.{hxx,cxx}` | **Landed** (`522fc5258`), `#if defined(HAVOK_MOPP) && defined(_MSC_VER)` | Retail `vphysics_srv.so` has 0 `Mopp` symbols; defining `HAVOK_MOPP` on Linux emitted 3 dead `IVP_Compact_Mopp*` functions (`unnamed=2` + `unnamed=1`) whose extra `~IVP_U_BigVector<IVP_Compact_Ledge>` calls prevented GCC from inlining `clear()` into EH landing pads. Guarding all 4 files (only files in `ivp/`/`vphysics/` referencing `HAVOK_MOPP`; 0 callers, 0 Windows diff) makes **BOTH TUs 100.0% FULL TUs (+2 exact, +361 B, 0 real losses)**: `ivp_compact_ledge_solver.o` **24/25 -> 24/24 (9,540/9,540 B, `calc_radius_to_given_center` +212 B exact, `unnamed` 2 -> 0)**; `ivp_rot_inertia_solver.o` **10/11 -> 11/11 (5,212/5,212 B, `calc_mass_center_and_rotation_inertia` +149 B exact, `unnamed` 1 -> 0)**; `ivp_surbuild_ledge_soup.o` `seccmp` 1/1 identical (31/31 FULL TU); `physics_collide.o` `seccmp` 1/1 identical (133/133 FULL TU, absorbing the exact 71 B `clear()` COMDAT); `srv == nrm` 3/3 identical. |

## Windows intake round 13 (2026-11-21, bms-win-r2 5a0a398f6)

Measured with the FASTAS flow (`tier/cvvar.sh`: amd64 `cc1plus`, i386 `as`, `--rm --cpus 2`),
`tier/seccmp.py`, and strict `fnmatch_named.py` vs `client.so`, `engine.so`, and `GameUI.so`
(`symbols-r3/out/*.lnx.retail.map`). Objects: `/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/win13/`.

| Patch | Files | Decision | Linux evidence |
|---|---|---|---|
| `win-r2-tier2-camerautils-computeviewmatrix` | `tier2/camerautils.cpp` | **Landed** (`732b0c0fd`), unguarded as written | Replaces `*pWorldToCamera = invTransform;` with `pWorldToCamera->Init( invTransform );` in `ComputeViewMatrix( VMatrix *, const Camera_t & )` (`srv == nrm` 1/1 identical across `tier2_linux32_srv.mak` and `tier2_linux32.mak`). **Improves Linux across all 3 retail modules that link `camerautils.o` (`_Z17ComputeViewMatrixP7VMatrixRK8Camera_t` 737 B `named_diff` -> 759 B exact, +759 B, 0 losses)**: `GameUI.so` **3/4 -> 4/4 exact (100.0% named, 1,208 -> 1,967/1,967 B)**; `client.so` **0/4 -> 1/4 exact (0 -> 759/1,967 B)**; `engine.so` **0/4 -> 1/4 exact (0 -> 759/1,967 B)**. |

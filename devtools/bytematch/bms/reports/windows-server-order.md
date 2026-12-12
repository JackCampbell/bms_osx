# Server link order on retained Win32 objects

Moving the server's session handler ahead of the achievement code removed 5,828 fixed-offset code differences and 28,351 whole-file differences in two private links. Both used the same 796 project objects, ftol3.obj and libraries from integration 12. The change affects only the [Win32 server link](../win2/build2.py). Neither link used retail input.

| Build compared to depot 362894, build 26713286 | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Original [integration 12](windows-layout.md) | 8,685,754 | 5,832,858 | | | |
| Later [raw ledger](windows-raw.tsv) at `b3f2b81a5` | 8,686,869 | 5,832,590 | 1,701,021 | | |
| Retained objects with folder and library order at `e02e8eda0` | 8,534,762 | 5,769,307 | 1,650,201 | 206,549 | 897,994 |
| Same inputs with sessionmanager.obj after gamedll_replay.obj | 8,506,411 | 5,763,479 | 1,644,915 | 205,602 | 881,704 |

Only the last two rows isolate this change. The earlier raw ledger predates the SDK folder grouping in `aa1d2f5b2`. A control link with the original integration 12 input order reproduced the retained .text. Timestamps and the generated PDB identifier can affect whole-file counts.

## Why this order

In the retail survey five named session handler methods immediately precede the achievement save/restore handler. The constructor at VA `0x10033a50` has string evidence but differs in length. The SDK server manifest omits this BMS source. The old fallback put it between ServerNetworkProperty and shadowcontrol, with the constructor at `0x1027fce0`. The new link puts it at `0x100339b0`. The five methods and the achievement handler now start 192 bytes early. The latter previously started 512 bytes early.

I also tried MSVC /ORDER with the six decorated names from the local map. That left 5,762,975 code differences, 504 fewer than the chosen order. It put five methods before ftol3 and left the deleting destructor at the old end of the group. The whole-object move preserves the group, puts it after ftol3 and reduces relocation differences by another 6,707 bytes.

## Startup and procedure checks

I resolved every .CRT$XCU pointer to its name and object in each linker map. Only entries 5,398 and 5,399 (zero-based) changed among 5,452 entries. The new link initializes `g_ExpressionEvaluator` before `s_EmptyConVar`. In retail, adjacent pointers at .rdata offsets `0x5744` and `0x5748` lead to the evaluator-shaped initializer at `0x10032dd0` and the survey's empty ConVar initializer at `0x10032df0`. The evaluator constructor clears its tree pointer. The empty ConVar constructor passes an empty name and the default value "0". Neither needs the other. The server object itself has no .CRT section.

I streamed `llvm-pdbutil dump --symbols` for each private link and used winmatch's object filter. Both had 38,404 procedures totaling 5,600,163 bytes. I paired them by object, procedure name and size, in address order within duplicate keys. Linker names and object ownership supplied additional target pairs. Four RTTI symbols for CMemZeroOnNew changed owners from gamerules.obj to sessionmanager.obj. I paired those by decorated name.

All 53,150 changed direct branch fields I decoded led to corresponding targets. The HIGHLOW fields occupied the same relative positions in every paired procedure. I verified 125,752 absolute destinations against the address pairs and 2,700 by offset within the same procedure. Another 37,622 unpaired references kept their value and 17,166 unpaired references changed. The latter point to 12,639 distinct addresses, each with a single corresponding address in the other link. Of the 17,166 references, 17,149 moved by the same amount as both neighboring mapped symbols and 17 agreed only with the preceding symbol. The offsets support a layout change but do not establish data identity. No other procedure bytes differed. This checks the link change only. I did not run the game, rebuild sources, rerun the full matcher or assign a new score.

## The 120 historical conflicts

The [target probe](../win9/probe_server_targets.py) rechecks the retained integration 12 images against their hashes and decodes the 149 offsets saved by winmatch. The matcher records at most four per procedure. All 120 caller bodies still match after masking. At the actual destinations, the probe compares the rebuilt callee's length with the corresponding retail span using the current field masks.

| Observed destination | Absolute | Relative |
|---|---:|---:|
| Different masked bytes or field positions | 32 | 78 |
| Same masked span at another address | 0 | 23 |
| Same masked span at the recorded non-strict hit | 0 | 9 |
| Same masked span at the recorded strict hit | 0 | 7 |

The 110 differing fields belong to 93 callers. An alternative pairing explains at least some of these conflicts. In all 31 flagged registrations in ai_concommands.obj the retained retail command string disagrees. For example, the old pairing for `ai_hull` points to `ai_disable`. The next aligned initializer, 48 bytes later, matches the masked body, command and help strings in all 31 cases. Its callback and constructor also lead to the saved strict destinations. On each side the exit thunk uses the same object as the constructor. The seven-byte destructor and 21-byte exit registration spans match after masking. Neither has a strict target pair. The vtable and the helper called by the exit routine remain unverified. These alternatives earn no strict credit.

## Reproduction

At the repository root, use the following paths for the retained artifacts and run each command separately.

```sh
B=devtools/bytematch/bms
A=/Volumes/Expansion/mac-ports/blackmesa-work/windows/int12-out/FA
S="$A/Release/game_server"
RUN=/tmp/bms-build-slot.4TT41yoz/run
"$RUN" python3 -B "$B/win9/probe_server_targets.py" "$A/measure/server_bms.json" "$S/server.dll"
"$RUN" python3 -B -m unittest discover -s "$B/win9"
"$RUN" python3 -B -m unittest discover -s "$B/win"
```

For the link comparison, start with the `### link` line in `$S/_build.log`. I used VS2013 Update 5 under Wine and a private copy of prefix-int12 with its Jenkins src link pointing to a disposable directory.

1. Copy the listed project objects to the private game/server/Release. For each listed relative archive and ftol3.obj, copy the file from `$A/Release/<project>/<file>` to the matching private `<project>/Release/<file>`. The cache replaces slashes in project names with underscores.
2. Use the logged flags, including /OPT:REF and /OPT:NOICF. Replace the temporary /PDB argument with `/PDB:Release\server.pdb` and add /CGTHREADS:1. Keep ftol3 first. Reorder the Release objects with the snippet below. Put the original bare system library names first after the objects, then steam_api.lib, then the remaining archives sorted by lowercase basename.
3. Set `BMS_WINEPREFIX` to the private copy before importing [build](../win/build.py). Set `build.REPO` to the private src directory. Use the slot's run-win wrapper for each separate invocation of `build.run_in("game/server", "link", args, log)`. Stop the private Wine server with `build.wineserver_kill()` after each link. Save the DLL, PDB and map outside Release before the next invocation. Compare each DLL against the same retail file with [raw_pe](../win9/raw_pe.py).

The following uses the builder at `c674ba081` to compute the two orders from the same list of logged object arguments. It restores sessionmanager.cpp's former fallback sort position for the baseline.

```python
from pathlib import Path
import build2  # Add devtools/bytematch/bms/win2 to PYTHONPATH.

def object_order(original, baseline):
    key = "server_bms"
    module = build2.M.module(build2.resolve_module_name(key))
    sources = module["sources"] + build2.EXTRA_SOURCES[key]
    ordered = build2.game_link_sources("server", sources)
    names = {Path(arg.split("\\")[-1]).stem.lower(): arg for arg in original}
    result = [names[Path(s["path"]).stem.lower()]
              for s in sorted(ordered, key=lambda s: s["lang"] != "asm")
              if s["lang"] in ("c", "c++", "asm") and not s.get("missing")
              and s["path"] not in build2.SKIP_SOURCES]
    if baseline:
        result.remove(names["sessionmanager"])
        result.insert(result.index(names["shadowcontrol"]), names["sessionmanager"])
    assert sorted(result) == sorted(original) and len(result) == 796
    return result
```

My baseline SHA-256 was `7558ac819aa5023ac71768fabd838b1d8b6a0e8d9da18a20ebbdcfdab9538c28`. The trial was `7eef52511fe20208c2f58601863db2c6cf680820586f4a5fd9a46e107a3b15a9`.

## Server objects before the navigation mesh

The [Win32 builder](../win2/build2.py) now links 16 server objects between `simple_bot` and `nav_area`. The scoped link removes 16,994 raw code differences and 53,810 whole-file differences against depot 362894 build 26713286. All three links used the same 796 integration 12 project objects, ftol3 and libraries.

| Order | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Control at `c674ba081` | 8,506,411 | 5,763,479 | 1,644,915 | 205,602 | 881,704 |
| Move Func_Monitor before func_tank | 8,458,175 | 5,748,223 | 1,648,569 | 202,637 | 848,035 |
| Restore the 16-object sequence | 8,452,601 | 5,746,485 | 1,638,094 | 203,152 | 854,159 |

The SDK puts `Func_Monitor` between `func_lod` and `func_movelinear`. Retail puts it between `rotorwash` and `func_tank`. Moving it shifts `func_movelinear` from 1,248 bytes late to 80 bytes late. Two shared CFuncBrush procedures then come from `func_reflective_glass`. At `player` the gap drops from 1,184 bytes to 96. The full sequence adds 6,124 .reloc differences relative to the single move, but improves .text and .rdata. It also brings the .data virtual size up by 32 bytes to the retail 9,996,360. Section addresses, raw offsets, raw sizes and all 176 import slots stay fixed.

### Evidence and limits

The earlier named pairs put `npc_playercompanion` ahead of the four AI behavior objects and the BMS ally manager after them. In the new link these objects and the rest of the group through most of `func_tank` sit 224 bytes late. The last part of the group sits 128 bytes late. Of 740 PDB procedures in [0x10494ef0, 0x104c0ad0), 474 match only at the first displacement, 240 only at the second and 13 at both. The other 13 miss both. This diagnostic uses [winmatch](../win/winmatch.py) to compare each procedure at its rebuilt length after masking address fields. It gives no new match credit.

The linker retained all 5,452 startup entries. Comparing the decorated name and object in each slot shows 4,036 positions changed. Removing the 28 entries from `Func_Monitor`, `ai_allymanager`, `npc_playercompanion`, `rotorwash` and `script_intro` leaves identical sequences. The new group's 100 consecutive pointers at .rdata offset 0x4e68 appear in retail at 0x4e78 with every target 160 bytes higher. All 100 initializer bodies match there after masking address fields. All 54 references to printable strings of at least four characters agree.

The control and final PDBs contain the same 38,404 project procedures totaling 5,600,163 bytes. Pairing by name and size, with map symbols and object ownership to resolve duplicates, verifies all 55,438 changed direct branch targets. The HIGHLOW fields retain their relative positions. Of the absolute targets, 125,315 resolve through paired symbols, 3,011 keep their offset within the same procedure and 10,091 unmapped references keep their values. The 44,823 other references map 39,062 distinct addresses one to one. Of those references, 44,536 follow both neighboring symbol shifts and 287 follow the preceding symbol only. This leaves their data identity unverified. No other procedure bytes changed.

### Repeat the comparison

Use the private link procedure above with `/tmp/bms-build-slot.4TT41yoz/run-win` separately for each job. Keep the session manager in its corrected position throughout. Call `object_order(original, False)` with the builder at `c674ba081` for the control. For the intermediate trial remove `Func_Monitor.obj` and insert it immediately before `func_tank.obj`. For the final link use the current builder with the same arguments. The [order test](../win9/test_build9.py) checks both neighbors and all 16 objects. The client retains its prior order for all 653 inputs.

The raw .text SHA-256 was `8f79eaa776319481bb85699233428141df6f4a8326a1afa80acef0be9f38e1ee` for the control and `4a88015a3f3f8ce476b0c405acded98e10e7d55f675c5a5c27fb837dc894d6d8` for both the private trial and the builder link. Compare each section with `raw_pe.difference` and read the startup pointers as little-endian DWORDs in .rdata [0x2dc, 0x580c). Use `llvm-pdbutil dump --symbols` for procedure lengths and `winmatch.pe_fields` on each image independently. All 63 win9 and six win tests passed. No full build, game run, score or ledger update took place.

### Data references after reordering

I rechecked the 44,823 moved references against the two local PDBs. This compares the control and final links. Retail has no matching PDB in this test.

1. Run `llvm-pdbutil dump --modules --section-contribs` on both PDBs. Resolve each module number to its object path and add the image base and section RVA to each contribution offset. Group contributions by object and section.
2. For each reference, require the same offset in a contribution of the same size, data CRC, relocation CRC and flags. Pair by ordinal when the two complete contribution sequences agree. Otherwise require a unique occurrence of the descriptor in each group.
3. Compare each pair of contributions in memory, including zero-filled storage. Require identical HIGHLOW positions and compare all bytes outside those four-byte fields. This establishes the location and surrounding bytes. It leaves pointers stored inside the contributions unchecked.

This paired 44,807 references in `.data` and 12 in `.rdata` across 2,817 contributions. Four indexed operands encode a displacement just before the start of their contribution. Each function also references the base directly. The instruction bytes outside address fields and the offsets relative to those bases agree in both links.

| Function | Control base | Final base | Displacement from base |
|---|---|---|---|
| [GetBspFilename](../../../../game/server/nav_file.cpp) | 0x11101ac0 | 0x11101ae0 | −3 and −1 for the final three filename characters |
| [GetDebugOverlayLine](../../../../game/server/ndebugoverlay.cpp) | 0x10874000 | 0x10873ed0 | −4 for the previous array element |
| [CVoiceGameMgr::ClientCommand](../../../../game/shared/voice_gamemgr.cpp) | 0x108abe90 | 0x108abd60 | −4 for mask word i−1 |

The control and final import tables agree slot for slot. Comparing the DLL name and imported name or ordinal at each address against retail gives 14 matches out of 176. All imported names and multiplicities agree. The 162 misplaced slots comprise 76 in tier0, 74 in KERNEL32, six in vstdlib, four in USER32 and two in RPCRT4. These differences predate the object move. Neither the data checks nor the import comparison change the retail score.

## Server imports and early code at 799eec28a

The [Win32 builder](../win2/build2.py) now places all 176 imports at their retail addresses. Nine recompiled objects and two changes in object order remove 459,194 raw code differences and 340,333 whole-file differences against a fresh control. These counts use depot 362894, build 26713286. No retail files went into the build.

| Scoped link | Import slots matching retail | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|---:|
| Reproduced control | 14 | 8,452,601 | 5,746,485 | 1,638,094 | 203,152 | 854,159 |
| RPC in a private tier1 archive | 170 | 8,452,489 | 5,746,475 | 1,637,992 | 203,152 | 854,159 |
| Also rebuild eight startup and session objects | 170 | 8,430,025 | 5,623,904 | 1,488,397 | 202,092 | 853,435 |
| Also rebuild ai_baseactor and group the NPC objects | 174 | 8,099,379 | 5,287,718 | 1,484,127 | 202,614 | 842,628 |
| Also group the NextBot interfaces | 176 | 8,112,232 | 5,287,287 | 1,486,641 | 202,336 | 849,751 |
| Same order with the original PCH and 796 project inputs | 176 | 8,112,268 | 5,287,291 | 1,486,641 | 202,328 | 849,751 |

The middle three trials also linked the current PCH creator beside the retained one. The final row uses only the original creator. The order change for the last two slots removes 431 code differences and adds 12,853 whole-file differences on identical inputs. I kept it because both the import order and the first uses of those imports agree with retail. The final .text and .rdata virtual sizes each exceed retail by 160 bytes. Both cross a 512-byte file alignment boundary. Section RVAs still agree, but .rdata starts 512 bytes late on disk and .data and .reloc start 1,024 bytes late. The .data virtual size grew by 32 bytes.

### Library order and imports

As in the [engine link](windows-engine-order.md), the VC12 librarian combines tier1.lib and Rpcrt4.lib for this DLL only. The explicit RPC input stays in place. The private archive supplies both server RPC imports. This alone fixed 156 slots without losing any of the original 14. All 3,225 changed code bytes belong to 3,126 HIGHLOW operands that still address the same imports. The 5,452 startup entries, code symbol addresses and all 112 literal map intervals stayed fixed.

The last six slots belong to tier0. In retail the first code references to ConColorMsg, DevLog and the CThreadMutex constructor are at 0x103020a6, 0x10328b5c and 0x103adb1d. The corresponding objects are NextBotInterface, item_ammo_canister and gamesystem_tacticalawareness. The control reads them in the opposite order. Grouping the two assault objects, NPC debug system, tactical awareness and throw prop goal before npc_hecu_marine restores four slots. Putting the six NextBot interface objects after BotAIVision restores the last two. This recovers the relative order of those references. The objects themselves still start at different addresses from retail. All 653 client inputs keep their former order.

I checked the DLL and imported name or ordinal at every address. The control and final server each have 3,687 code references to imports, with identical counts by import. Retail has one fewer reference each to RandomInt and RandomFloat. Only 295 final references match at the same instruction offset, up from ten. Four earlier same-offset matches moved.

### Startup and actor code

The server-only define `BMS_WIN32_SERVER` selects these source changes. The .text$di length grows from 0x325c5 to 0x32665. The following code starts at 0x10033670. The changes below account for the 160-byte increase after alignment.

| Change | Aligned bytes |
|---|---:|
| Register the existing parallax cubemap rebuild command on Win32 | +48 |
| Register root and task factories separately in three behavior tree hosts | +96 |
| Inline the character system constructor and initialize the workshop flag before the map comparator | +112 |
| Clear the player handle explicitly, moving the animation event constructor out of the initializer | -80 |
| Pass a null default to one ConVar, which SetDefault converts to an empty string | -16 |

The retail [session constructor](../../../../game/shared/sessionmanager.cpp) loops over a single key. It selects ModelData for index zero and INVALID otherwise. VC12 emits 139 bytes for this version, up from 101. The extra 32 aligned bytes put the achievement handler at 0x10033bb0. In [ai_baseactor](../../../../game/server/ai_baseactor.cpp), the inline UTIL_Approach wrapper, the return-value VectorLerp overload and the order of velocity addition recover the 4,700-byte MaintainLookTargets at 0x100516f0. Double literals for the head turn rates and the same wrapper recover the 1,641-byte UpdateHeadControl at 0x10054d60.

In [0x10033a50, 0x100aaad0), raw differences fell from 469,876 to 14,621. Of 1,910 rebuilt project procedures starting there, 854 match literally and 1,055 more match at their own length with address fields masked on each side. A 325-byte lambda at 0x1005b490 still differs.

The final startup table has 5,456 entries, the same count as retail. I resolved each pointer through its local map. Excluding the 18 entries in the reordered objects, the three combined registrations replaced by six and the new command leaves 5,431 entries in identical order. The 100 entries starting at .rdata offset 0x4e78 now agree with retail in both pointer values and masked bodies. Overall, 1,059 startup pointers agree by position, up from 544. The number of literal intervals between consecutive distinct .text map starts rose from 112 to 956. Checking the original intervals at their original addresses finds 81 losses. Exact HIGHLOW sites and values rose from 272 to 13,024, with 29 losses.

### Target checks

The control and final PDBs have 38,404 and 38,408 project procedures. I paired 38,392 by name and length, using map names and object ownership to resolve duplicates. All 63,962 changed direct branch fields in these procedures lead to corresponding targets. HIGHLOW positions agree. Of the absolute references, 125,201 resolve through paired symbols, 3,011 retain a local offset and 33,352 unmapped references keep their value. No other procedure bytes changed.

The remaining 21,549 references pair 17,193 addresses one to one. The contribution check above verified 21,519 in .data and 25 in .rdata across 1,595 contributions. Four indexed operands have the same negative offsets described above. The fifth is the loop limit in [SeedRandSIMD](../../../../mathlib/randsse.cpp). Its displacement from s_SIMDRandContexts is 0x7370 in both links, the initial offset 0x370 plus 32 steps of 0x380. This checks locations and surrounding bytes. It does not validate every stored pointer.

I checked the 16 new or resized procedures separately at their corresponding retail starts. All 7,104 bytes match outside address fields. The session constructor and both actor methods keep the same ordered direct targets as the control. The 111 direct references across the 16 procedures give 55 distinct destination pairs. At 54 pairs the retail span matches the rebuilt callee at its PDB length after masking. The three calls to memmove need a separate check. Linear decoding marks an extra branch in retail at offset 0x26d inside a table. The 1,604-byte spans have identical HIGHLOW positions and agree everywhere outside those fields. These checks support the pairings without assigning new score credit.

### Repeat the scoped build

1. Follow the private procedure above at `799eec28a`. Use the same integration 12 FA inputs, ftol3, VC12 flags and library order. Run each Windows job separately through `/tmp/bms-build-slot.4TT41yoz/run-win`. The control reproduces the raw .text SHA-256 `4a88015a3f3f8ce476b0c405acded98e10e7d55f675c5a5c27fb837dc894d6d8`.
2. Run LIB from game/server with `/nologo /OUT:Release\tier1.lib ..\..\tier1\Release\tier1.lib Rpcrt4.lib`. Substitute the private tier1 archive at its original position. Use the current game_link_sources order. Keep the previous session and HL2 group placements.
3. Recompile sessionmanager, mapentities, charactersystem, bms_player_shared, npc_hecu_marine, npc_xen_grunt, npc_xontroller, npc_vehicle_abrams and ai_baseactor with the logged server Release flags, /Z7, /DBMS_WIN32_SERVER and no /MP. For the final scoped link I used a private copy of the old server_bms.pch with its matching long casts in public/tier1/refcount.h from `d6c9bb421^`. That PCH predates ThreadInterlockedLong_t. In a second private compile I used the current headers and a fresh PCH from stdafx.cpp. All 2,952 COFF function records in the nine objects agree by name, raw bytes and relocation records. A compile without the PCH also emitted a shared array helper early in sessionmanager. That changed the order and cost code matches.
4. Relink with the original stdafx.obj and the nine objects built with its PCH. My final raw .text SHA-256 was `1394eefea605f1bb2197a5c6d8dfb157945887affad018c2c2cabb51a0ca2fd3`. Compare with raw_pe.difference and extract procedures and contributions as above. Read startup pointers in .rdata from 0x2dc through the last DWORD before 0x581c. The 63 win9 and six win tests passed. No full build, game launch, map edit, score change or ledger update took place.

### Where the control lost fixed-offset matches

I checked the 81 control intervals whose bytes stopped matching at their original addresses. For each interval I took the symbol name and object from the first map entry at its start, required a unique destination in the final map and compared the entire original interval at that address. All 81 moved unchanged, covering 2,544 bytes. On the otherwise identical 174-slot and 176-slot trials, the one lost interval in hl_gamemovement.obj also moved unchanged. It spans 32 bytes.

All 29 previously exact HIGHLOW fields that lost their fixed-offset match remain at the same offsets within procedures paired by name, object path and size. In 26 cases the target addresses share a map symbol between builds. Two entity list references keep their numeric destinations. The last reference in CNavMesh::UpdateGeneration moved from 0x110fed14 to 0x110fed2c. It passes the contribution check above. These checks explain why the control lost matches at fixed positions. They do not restore those matches to the retail count.

The final scoped link keeps the six NextBot interfaces together. With otherwise identical inputs this recovers the last two import slots, four startup pointer values and 431 code bytes at the cost of 12,853 additional file differences. Replacing the extra PCH creator with the original one alone accounts for the final four additional code differences and 36 additional file differences.

## Win32 server physics, player tables and section alignment at e69936594

The scoped link reduces the number of differing bytes by 1,343,944 in .text and 1,704,556 across the file. It puts all four sections at their retail RVAs and file offsets with their retail raw sizes. The end offset of .reloc is 9,520,640 in both files. The depot file also has a 10,344-byte certificate table. The control reproduced the previous raw .text SHA-256, all 176 import slots, 5,287,291 differing code bytes and 8,112,268 differing file bytes.

| Link | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Reproduced control | 8,112,268 | 5,287,291 | 1,486,641 | 202,328 | 849,751 |
| Source changes and nav UI order | 6,561,293 | 3,943,231 | 1,479,017 | 202,226 | 774,733 |
| Also put GroundBot after BotAIVision | 6,407,712 | 3,943,347 | 1,477,988 | 202,039 | 773,627 |

The final step adds 116 differing code bytes and removes 153,581 differences across the file. The [server order](../win2/build2.py) puts GroundBotAI and GroundBotAILocomotion before the NextBot interfaces. The retained survey places BotAIVision code at 0x102ed2a0, GroundBotAILocomotion at 0x102ee2a0 and NextBotInterface at 0x10301d40. Retail also places the Black Mesa nav panel constructor at 0x10509e80 and its strings before AttributeTool. The link now reads bms_nav_ui before AttributeTool. The constructor still starts 304 bytes early.

The GroundBot change retains all 9,402 .rdata RTTI names and moves four NextBotTraversableTraceFilter symbols from NextBotLocomotionInterface to GroundBotAILocomotion. The `.rdata$r` group shrinks by eight bytes. The aligned export group starts 16 bytes earlier. That takes .rdata from 0x1dfe02 to 0x1dfdf2, below the 0x1dfe00 file boundary. The control exceeded the retail virtual sizes of .text and .rdata by 160 bytes each. The final virtual sizes differ from retail by −320 in .text, +144 in .rdata, +64 in .data and +28 in .reloc.

### Where the code matches

| Half-open VA range | Control differences | Final differences | Literal procedures | More matching after masking | Other procedures |
|---|---:|---:|---:|---:|---:|
| [0x10033a50, 0x100aaad0) | 14,621 | 9,687 | 1,042 | 867 | 1 |
| [0x100aaad0, 0x1012fb90) | 521,093 | 11,777 | 1,249 | 1,374 | 9 |
| [0x101ddd40, 0x102a5f90) | 787,597 | 52,295 | 1,694 | 2,509 | 13 |

These are project procedures starting in each range. The comparison uses their PDB lengths and masks address fields on both sides. The same lambda at 0x1005b490 remains the only miss in the first range. At 0x102a5f90 the retail CTriggerLook::Activate has a stack frame and takes 165 bytes. The local method takes 158. The next procedure starts 16 bytes early.

The changes under `BMS_WIN32_SERVER` reduce aligned code by 480 bytes.

| Change | Aligned bytes |
|---|---:|
| Call Vector::NormalizeInPlace in [RunShootWhileMove](../../../../game/server/ai_moveshoot.cpp) and evaluate the fallback there | −112 |
| Check distance separately in [SelectQuestionFriend](../../../../game/server/ai_playerally.cpp) | −16 |
| Reload [response systems](../../../../game/server/AI_ResponseSystem.cpp) when the Workshop subscription list changes between empty and nonempty | +112 |
| Set the three networked velocity components separately in [SetAbsVelocity](../../../../game/server/baseentity.cpp) | −48 |
| Reuse the entity clamps in [VPhysicsUpdate](../../../../game/shared/baseentity_shared.cpp) and compare the clamped origin first | −352 |
| Inherit the combat character's tracer method in [CBasePlayer](../../../../game/server/player.h) | −64 |

Two shared functions also move. Vector::NormalizeInPlace moves from ai_scriptconditions to 0x100aaad0 in ai_moveshoot. The vector destructor for Workshop details moves from SoundEmitterSystem to 0x100cb8e0 in AI_ResponseSystem. The entity change removes two local copies of the clamps, worth 336 aligned bytes. The remaining 16 come from VPhysicsUpdate.

### Exact sets and target checks

| Fixed-position match | Control | Final | Lost | Gained |
|---|---:|---:|---:|---:|
| Literal map intervals | 956 | 4,420 | 10 | 3,474 |
| HIGHLOW positions and values | 13,024 | 26,010 | 27 | 13,013 |
| Code references to imports | 295 | 1,289 | 2 | 996 |
| Import slots | 176 | 176 | 0 | 0 |
| Startup pointers | 1,059 | 1,059 | 0 | 0 |

All ten lost intervals, 192 bytes in total, match at their unique new addresses by first symbol and object. Nine moved 384 bytes earlier, in effects, filters, gamerules and GameStats. The 16-byte interval in te_muzzleflash moved 480 bytes earlier. The original actor range lost no intervals or exact HIGHLOW fields. Each lost HIGHLOW still occurs at the same relative offset in its paired procedure. Of those 27, 26 keep the numeric target and one points to the corresponding moved symbol. Both lost import references still point to the same slots. The 3,687 import references have identical counts by DLL and imported name or ordinal.

The 5,456 startup entries retain the same symbols and objects. Moving ten GroundBotAILocomotion registrations changes 352 positions by name and 343 pointer values. Removing those ten entries leaves the other 5,446 in identical order. The first 491 positions and all 508 starting at index 4,839 still agree with retail. Moving the remaining NextBot files as well in a separate trial without the nav UI move cost six exact startup pointers and recovered five. I left those files in place.

I paired 38,399 procedures between the control and final PDBs by name and length, resolving duplicates by map symbol and object. All 59,597 changed direct branch fields lead to corresponding destinations. HIGHLOW offsets agree in each pair. Of the absolute references, 125,280 agree by symbol, 3,011 by local offset and 35,332 unpaired references retain their values. No other bytes in the pairs changed.

The remaining 19,584 references point to 14,847 addresses with one-to-one destinations. The contribution check above accounts for 19,381 across 1,402 contributions. For the other 203 I read the COFF relocation symbol and signed addend at the instruction offset in both objects. Subtracting the addend from each linked address gives the same symbol and owner in both maps. These checks establish the location of each reference. They leave pointers inside the data unchecked.

The six new or resized procedures and the two relocated helpers match retail outside address fields. The 61 direct branch fields in those eight bodies lead to 51 distinct destination pairs. All 51 retail spans match the corresponding callee at its PDB length after masking. In particular, the new Workshop calls reach the vector destructor and ReloadAllResponseSystems. I also located the player vtables through RTTI. At offset 0x1e0, CBasePlayer, CBlackMesaPlayer and CBlackMesaBot now all point to CBaseCombatCharacter::MakeTracer at 0x10100480, as in retail. The control points to CBasePlayer::MakeTracer at 0x1012d860. CAI_BaseNPC retains its own override.

I compared the absolute operands of those eight procedures with the control as well. The separate NormalizeInPlace helper now supplies the three floating-point operands that RunShootWhileMove used inline. The response check adds a reference to `engine`. The other operands agree by shared map name or unchanged address.

### Repeat this link

1. Reproduce the 796-object link above at `e69936594` with the private RPC archive, the nine updates and only the original stdafx.obj. Use a private clone of the source tree, Release inputs and prefix. Run each compiler, linker and analysis job separately through the same run-win wrapper.
2. With the retained PCH and its matching refcount.h, recompile ai_moveshoot, ai_playerally, AI_ResponseSystem, baseentity and baseentity_shared. Use the same Release flags, /Z7 and /DBMS_WIN32_SERVER. Keep /MP off.
3. The old PCH includes the old player.h. Recompile baseplayer_shared, basemultiplayerplayer, player, bms_bot_temp and bms_player_shared without /Yu and /Fp. The last four objects reference the player override, including a reference in basemultiplayerplayer that the original linked map does not show. For player.cpp alone I marked the inline definition of CVProfile::IsEnabled in the private vprof.h `__declspec(noinline)`, then restored the header. Otherwise the standalone compile inlines the profiler check in PhysicsSimulate and loses two import references. The checked-in header needs no change.
4. Verify the ten objects separately using the current headers and a fresh stdafx PCH. The normal /Yu build produces 3,435 function records. All match the scoped inputs by decorated name, raw code and COFF relocations. The standalone compiles also emit copies of _hypot, _fabsf and the array constructor helper. None wins a new code slot. VC12 rejects linking fresh /Yu objects without their matching creator with LNK2011. The scoped link keeps just the original creator.
5. Apply the current game_link_sources order. Compare with raw_pe.difference, then read the map, PDB procedures, section contributions and startup pointers as above. The final raw .text SHA-256 is `24f684ebf2d08fff5003b82ae19a126cd3d7b237a03104e86f25674e88727e42`. The 653 client inputs retain their order. All 63 win9 and six win tests passed. I did not run a full build, launch the game, edit the ledgers or assign score credit.

### Remaining groups with consistent offsets

I compared the final link at `f7ef3ff55` with the integration 12 survey and the retail server. Each of the following groups contains at least 95,000 bytes of paired procedures. The signed offset is the rebuilt start minus the retail start. Both endpoints are rebuilt procedure starts.

| First start | Last start | Offset in bytes | Procedures | Paired bytes |
|---|---|---:|---:|---:|
| 0x101440f0 | 0x101626c0 | −16 | 620 | 116,666 |
| 0x101642e0 | 0x1017fb90 | −128 | 678 | 106,031 |
| 0x102a6030 | 0x102ccf00 | −16 | 932 | 148,738 |
| 0x10494e20 | 0x104b0ff0 | +16 | 474 | 110,392 |
| 0x104b17b0 | 0x104da4f0 | −80 | 569 | 158,885 |
| 0x104e61c0 | 0x10509c30 | −128 | 807 | 138,055 |

To reproduce, index the integration 12 `server_bms.json` rows with status `exact` by lowercase object basename, `uname` and size. In ascending PDB address order, keep procedures with one survey candidate and an absolute displacement below 2,048 bytes. Group consecutive retained pairs by signed offset. Unpaired functions may lie between the listed starts. For each candidate compare the two images at the PDB length with `winmatch.pe_fields` and `winmatch.compare`.

All 4,080 pairs agree after masking address fields, covering 778,767 bytes. This check leaves the actual target addresses unverified and adds no strict matches. The 932-procedure group follows CTriggerLook::Activate. The earlier 620-procedure group begins in buttons.obj after the last aligned pair at 0x101439b0.

## Win32 server buttons, tram screen and bot code at cd8afb162

The scoped link removes 267,175 differing code bytes and 238,711 differences across the file. The nine source files use `BMS_WIN32_SERVER`. The link keeps the order of all 796 project objects. All four sections keep their retail RVAs, raw offsets and raw sizes. The final virtual sizes differ from retail by −208 bytes in .text, +144 in .rdata, +64 in .data and +84 in .reloc.

| Link | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Reproduced control | 6,407,712 | 3,943,347 | 1,477,988 | 202,039 | 773,627 |
| Button, array, light, tram and PostInit changes | 6,313,351 | 3,827,522 | 1,477,812 | 202,004 | 795,302 |
| Also change the two bot methods | 6,169,034 | 3,676,203 | 1,477,855 | 202,007 | 802,258 |
| Also use UTIL_PointContents and a local panel result | 6,169,001 | 3,676,172 | 1,477,855 | 202,007 | 802,256 |

### How the offsets change

In [CBaseButton::Spawn](../../../../game/server/buttons.cpp) the Win32 server computes the travel distance first and adds the initial position to the scaled direction. VC12 emits 1,060 bytes instead of 1,054. The next method starts at 0x10144100, 16 bytes later. Two more edits correct instruction selection in the same range. [test_eye_contents](../../../../game/server/client.cpp) passes the returned eye position straight to UTIL_PointContents. [InternalSendPropArray](../../../../public/dt_send.cpp) sets the priority before the length proxy.

[CTramScreen](../../../../game/server/bms/env_tram_screen.cpp) calls CHandle::Get explicitly at five sites. In the control, three call operator-> and two use the conversion to `CBaseAnimating *`. Both helpers have the same 39-byte body. Only the tram calls operator-> out of line, so the link drops its 48-byte slot in fourwheelvehiclephysics. It retains the conversion there and emits Get in env_tram_screen, at 0x10364e20. The five calls now share one target as they do in retail at 0x1031cf10.

After the button and the removal of operator->, the code is 32 bytes earlier than the control. [CServerGameDLL::PostInit](../../../../game/server/gameinterface.cpp) recovers those 32 bytes. After PostInitAllSystems the listen server queries PANEL_GAMEDLL if enginevgui is available. Retail has the same dedicated-server check and tail branch to the [panel query](../../../../game/server/vgui_gamedll_int.cpp). The query adds a separate 32-byte slot later in the VGUI code. In [SetLightColor](../../../../game/server/newlights.cpp) the four channel setters replace an out-of-line Init call. The new 225-byte method occupies exactly the space of the two old methods together after alignment.

[IsAttentionFocusedOn](../../../../game/server/bms/BotAI.cpp) checks for both entities before comparing their indices. [GetMinRecognizeTime](../../../../game/server/bms/BotAIVision.cpp) includes difficulty zero in its switch. This keeps its one-second result and gives VC12 the four-entry table seen in retail. Each method adds 16 aligned bytes. Together with the 48-byte Get helper they move the former 0x104b17b0 group to 0x104b1800.

### Fixed addresses and targets

| Half-open VA range | Control differences | Final differences | Literal procedures | More matching after masking | Other procedures |
|---|---:|---:|---:|---:|---:|
| [0x10033a50, 0x100aaad0) | 9,687 | 9,197 | 1,057 | 852 | 1 |
| [0x100aaad0, 0x1012fb90) | 11,777 | 10,799 | 1,280 | 1,343 | 9 |
| [0x10143cd0, 0x10162720) | 118,053 | 5,458 | 264 | 368 | 0 |
| [0x101ddd40, 0x102a5f90) | 52,295 | 50,332 | 1,787 | 2,416 | 13 |
| [0x104b1800, 0x104da5b0) | 160,526 | 4,409 | 190 | 384 | 3 |

The counts include all project procedures starting in each range, at their rebuilt PDB lengths. The last three misses are CFuncTank::Spawn, StartControl and StopControl. The 620 and 569 survey pairs from the previous table now start at their retail addresses. All 1,189 still match with address fields masked.

| Fixed-position match | Control | Final | Lost | Gained |
|---|---:|---:|---:|---:|
| Literal map intervals | 4,420 | 5,072 | 30 | 682 |
| HIGHLOW positions and values | 26,010 | 29,285 | 25 | 3,300 |
| Code references to imports | 1,289 | 1,487 | 1 | 199 |
| Import slots | 176 | 176 | 0 | 0 |
| Startup pointers | 1,059 | 1,059 | 0 | 0 |

All 30 lost intervals, totaling 896 bytes, retain their bytes at the unique new address for their first symbol and object. Twenty-six moved 16 bytes later and four moved 80 bytes later. All 25 lost HIGHLOW fields, including the import reference, retain their values at the same procedure offsets. The 5,456 startup entries keep their names, owners and pointer values. The .reloc difference count increases by 28,629. Across .text, 356,501 bytes start matching and 89,326 stop matching.

I checked 38,395 unchanged project procedures by name and length, using map names and owners to resolve duplicates. All 49,636 changed direct branch fields lead to corresponding targets. The HIGHLOW fields keep their offsets. Of their destinations, 125,269 agree by paired symbol or import, 3,011 by local offset and 54,918 by unchanged numeric value. No other bytes changed in those procedures.

All ten changed or newly linked bodies match retail after masking. They include the two same-length edits in InternalSendPropArray and the tram method. The 46 direct branch fields lead to 32 distinct pairs of destinations, each of which matches at the callee's PDB length after masking. Of 52 absolute fields, 21 retain the retail value, six point to matching strings, four to matching RTTI names and five to corresponding local offsets in the difficulty switch. The other 16 refer to seven globals. For each global, every reference I found in independently paired integration 12 procedures supports the same retail destination. This checks the addresses used by the instructions. It leaves data contents outside those comparisons unchecked.

The other three survey groups also move. The 678 procedures now starting at 0x101642f0 are 112 bytes early, down from 128. The 807 starting at 0x104e6210 are 48 bytes early, down from 128. The 474 starting at 0x10494e70 move farther from retail, from 16 to 96 bytes late.

### The remaining trigger offset

CTriggerLook::Activate still starts at 0x102a5f90. After masking the eight address fields, the first 157 bytes of its body match retail offsets 4 through 160 inclusive. Both end with the same return instruction. The four extra prologue bytes and three extra epilogue bytes in retail account for the 158 versus 165 byte lengths. Changes to handle assignment, lookup, null checks and warning arguments did not reproduce that frame. I left the trigger source unchanged.

The 932 survey procedures from 0x102a6030 through 0x102ccf00 still match 16 bytes later in retail. The three-byte CWorld::YouForgotToImplementOrDeclareServerClass follows at 0x102ccf10. The next group starts with the CAchievementSystem deleting destructor in the rebuild at 0x102ccf20. At the expected retail address of 0x102ccf30 the next body instead matches BlackMesa_Relationship_Init at 0x1031b0c0 in bm_playeranimstate. All 6,326 bytes match there after masking, and all 460 calls go to 0x100fc330 on both sides. The adjacent animation methods in that object pair near 0x10481500 in retail. Moving the whole object would separate them from their retail neighbors.

### Checks on the three survey groups

I paired direct branch targets and absolute targets separately within each group. Each set maps one to one in both directions. The third column counts distinct destinations with matching masked spans at the rebuilt callee length. The absolute column counts distinct address pairs, including data addresses whose contents I did not compare.

| Survey group | Direct targets | Masked callee matches | Absolute targets |
|---|---:|---:|---:|
| 620 procedures | 395 | 392 | 2,702 |
| 569 procedures | 548 | 543 | 1,128 |
| 932 procedures | 648 | 644 | 2,014 |

In the two newly aligned groups, the remaining direct targets either have identical numeric addresses or lead to memcpy and memmove. For those two CRT functions, winmatch decodes an extra relative field on one side at offset 1,013 or 621. Both 1,604-byte spans agree outside their 50 HIGHLOW fields, which occur at identical offsets. In each function 47 point to matching offsets inside the function. In the trigger group four calls to CTriggerCamera::Enable and two absolute fields pointing to VoteControllerThink still lead to displaced bodies with different masked bytes.

No literal intervals or exact HIGHLOW fields were lost in [0x101ddd40, 0x102a5f90). The single lost fixed-position import reference is to DevWarning at 0x10169e7d in the control. The counts by imported name or ordinal agree between the two builds for all 3,687 references. Both builds still have one more RandomInt and one more RandomFloat reference than retail.

### Reproduction

1. Use the scoped 796-object link above with the original stdafx.obj, the private RPC library and the ten updated inputs. Use separate private copies of the source tree, Release inputs and Wine prefix. Run every job separately through the run-win wrapper with one compiler or linker at a time. The control reproduced raw .text SHA-256 `24f684ebf2d08fff5003b82ae19a126cd3d7b237a03104e86f25674e88727e42`.
2. Recompile buttons, client, gameinterface, newlights, vgui_gamedll_int, bms/BotAI, bms/BotAIVision and bms/env_tram_screen with the retained PCH and its matching refcount.h. Keep the server Release flags including /Z7, /DBMS_WIN32_SERVER and /DSERVER_USES_VGUI. Use /cgthreads1 without /MP. Compile public/dt_send.cpp without /Yu or /Fp. Relink with the control arguments and /CGTHREADS:1. The final raw .text SHA-256 is `884c5051f449e359804cfe62156291a27dfc632d90608e58f0be9eeb3ceedee7`.
3. Separately check the nine objects with current headers and a fresh stdafx PCH for the eight users. All 1,964 COFF function records agreed by decorated name, raw code and relocation records. Selecting the original branches with BMS_WIN32_SERVER undefined recovers the original source in all nine files.
4. Compare with raw_pe.difference, the map interval and startup checks above, and PDB lengths from llvm-pdbutil. All 63 win9 and six win tests passed. I did not run a full build or launch the game. I left the ledgers and scores unchanged.

## Win32 server BMS folders at 71652c257

The scoped link removes 73,371 code differences and 167,748 file differences. It retains all 796 project objects. The [builder](../win2/build2.py) changes only the 345 positions between world.obj and npc_playercompanion.obj. All 653 client inputs keep their previous order.

| Link | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Reproduced control | 6,169,001 | 3,676,172 | 1,477,855 | 202,007 | 802,256 |
| First BMS order with the relationship function moved | 6,333,555 | 3,778,315 | 1,423,662 | 201,596 | 768,773 |
| Split the shared helpers and motor, keep the director group after the co-op rules | 6,051,918 | 3,601,674 | 1,412,423 | 200,424 | 826,686 |
| Director group after entity_player_base with three source corrections | 6,001,253 | 3,602,801 | 1,402,499 | 201,278 | 783,965 |

The first trial shifted the later aligned code by 16 bytes. Its .rdata exceeded the raw size boundary by two bytes. The final link preserves the retail RVAs, raw offsets and raw sizes of all four sections. Virtual sizes differ from retail by −208 bytes in .text, +96 in .rdata, −32 in .data and +64 in .reloc. The final link costs 1,127 code matches relative to the intermediate link. It restores the director's retail neighbors and removes another 50,665 file differences.

### Evidence for the order

The [server project](../../../../game/server/server_bms.vpc) already compiles four empty translation units. The Win32 server now compiles BlackMesa_Relationship_Init in bm_ai_depositions, RegisterUserMessages in bms_usermessages, the trace and bone merge helpers in bms_shared_utils and CAI_MotorTracks in ai_motor_track. The other builds include the same definitions from their original translation units. This lets the animation code stay with the player, the ID lookups stay before the achievements, and the rotor wash code follow the assault behaviors.

| Procedure | Rebuilt start | Retail start |
|---|---|---|
| BlackMesa_Relationship_Init | 0x102ccf20 | 0x102ccf30 |
| CBlackMesaEventLog deleting destructor | 0x102ce7e0 | 0x102ce7f0 |
| GetAmmoDef | 0x102ce830 | 0x102ce840 |
| ClientActive | 0x102ceb60 | 0x102ceb70 |
| AmmoIDToAmmoName | 0x102d08e0 | 0x102d08f0 |
| RegisterUserMessages | 0x102d0d10 | 0x102d0d20 |
| CAI_MotorTracks constructor | 0x103cbae0 | 0x103cbe50 |
| CBlackMesaPlayerAnimState constructor | 0x10481550 | 0x104814d0 |

Of 242 project procedures in [0x102ccf20, 0x102d3640), 238 match 16 bytes later in retail after masking. The four misses are Init methods for EthicallyQuestionable, PhdPacifism, PostMortem and ProfilicPopper. The 6,326-byte relationship function still makes 460 calls to 0x100fc330.

Two consecutive 93-byte CCopyableUtlVector destructors have identical masked code. The survey pairs the S_VM_BodygroupOverride version with 0x102cf090. I followed each vtable's complete object locator to the RTTI type name. The rebuilt and retail pairs for SBodygroupOverride are 0x102cf080 and 0x102cf090. For S_VM_BodygroupOverride they are 0x102cf0e0 and 0x102cf0f0. I kept the survey as recorded for the aggregate counts.

For the wider comparison I used [0x102ccf20, 0x10494e70) for both rebuilt images and the retail destinations. I kept unique integration 12 exact candidates by lowercase object basename, uname and size, with the four moved groups indexed under their former owners. I required one control procedure for each key. All 8,387 final spans totaling 1,422,320 bytes agree with the recorded retail bodies after masking. In the control none of these pairs started within 2,048 bytes of retail. In the final link 8,307 do, totaling 1,416,687 bytes. Only 11 of the 8,387 start at the retail address. The group order remains an inference, especially for inputs without distinct procedure evidence. The [order test](../win9/test_build9.py) covers the boundaries and exceptions.

### Compiler and source checks

I tested both settings of VC12's optimize "y" pragma around CTriggerLook::Activate itself and reset optimization after the method. The Release command already uses /Oy-. Both probes emitted the original 158 bytes and identical relocation records. Retail saves EBP, establishes the frame and reserves a DWORD with push ecx. It also restores ESP and EBP before returning. The first 157 rebuilt bytes still match at retail offset four after masking. I kept the trigger unchanged.

Linking director before bm_mp_coop_gamerules selects the deleting destructor from director.obj. In the first trial the destructor wrote the base vtable after destroying the scenario. Retail omits that store. [IDirector](../../../../game/server/bms/coop/idirector.h) now uses NO_VTABLE on the Win32 server. VC12 emits the 27-byte destructor and 55-byte deleting destructor at 0x1030e910 and 0x1030ea10. They match retail at 0x1030ecf0 and 0x1030edf0. The standalone 34-byte IDirector deleting destructor drops out of the link.

The [entity factory](../../../../game/shared/bms/bms_basedetenator.cpp) tests the unsigned ID against the last valid value. This still rejects negative IDs. VC12 shares the early return with the invalid classname checks. The 405-byte overload at 0x1037a160 matches 0x1037a4b0. In [CBabyCrab::MaxYawSpeed](../../../../game/server/bms/npc_baby_headcrab.cpp) the explicit idle, range attack and turn cases return 120, as does the default. The walk and run cases still return 150. The 95-byte function at 0x103e3570 matches the retail switch at 0x103e38b0.

All four resized bodies and BlackMesa_Relationship_Init agree after masking. Their 473 direct fields give 13 distinct target pairs, all matching at the rebuilt callee length. Five absolute fields point to corresponding offsets in the switch and two keep their numeric values. The remaining four reference the director vtable and g_pDirector. Independently paired procedures agree on both destinations. Both vtables identify CBlackMesaDirector in RTTI.

### Gains and regressions

| Fixed-position match | Control | Final | Lost | Gained |
|---|---:|---:|---:|---:|
| Literal map intervals | 5,072 | 5,086 | 2 | 16 |
| HIGHLOW positions and values | 29,285 | 30,014 | 2 | 731 |
| Code references to imports | 1,487 | 1,488 | 0 | 1 |
| Import slots | 176 | 176 | 0 | 0 |
| Startup pointers | 1,059 | 2,847 | 4 | 1,792 |

Across .text, 126,059 bytes start matching and 52,688 stop matching. The initializer region [0x10001000, 0x10033a50) accounts for 52,632 fewer differences. The reordered region accounts for 20,498 fewer. All five previously aligned ranges keep every literal interval and exact HIGHLOW field. Raw differences in the first two ranges increase by 641 and 773. The button and PostInit ranges improve by four and 15. The range starting at 0x104b1800 loses 55 raw matches.

The two lost literal intervals retain all their bytes at new locations. OnPostureChanged moves from 0x102fb7e0 to 0x102e2ba0 (48 bytes). The game rules proxy's YouForgotToImplementOrDeclareServerClass moves from 0x103127d0 to 0x1035f9c0 (16 bytes). The HIGHLOW field at 0x100192f6 moves to 0x1001a366 with its value unchanged. The field at 0x105b4bb1 stays in place and still points to mp_waitingforplayers_time, which moved 64 bytes earlier.

All 5,456 startup entries retain their names and owners as a multiset. Of the 1,792 new pointer matches, 1,787 also match at the initializer's masked PDB length. The other five are at zero-based slots 2171, 2828, 2893, 3023 and 3288. Three of the four lost pointer matches at slots 2204, 2208 and 2211 had different masked bodies in the control. Those bm_params_weapons entries now match by pointer and masked body at slots 4610, 4614 and 4617. At 2236 the old pointer agreed but its call led to DataMapInit for CItem_SuitCharger. The retail callee at 0x10315df0 matches CEnv_GibShooter instead. The suit charger initializer is now at 2244 and its callee matches the retail suit charger at 0x103127e0.

I compared 38,400 unchanged project procedures by name and length, using decorated map names and owners to separate duplicates. All 34,667 changed direct branches resolve to corresponding symbols. No differences remain outside the branch and HIGHLOW fields. For absolute targets, 125,309 agree by symbol or import, 3,017 by local offset and 22,247 by unchanged value. The other 32,671 fields form 27,007 one-to-one address pairs. Of these fields, 32,028 retain offsets from both adjacent unique symbols, 546 from the preceding symbol only, and 80 point to unique symbols when qualified by owner. The remaining 17 refer to nine same-named s_pUnpack variables. I checked those against the names and field offsets of the referencing parameter and particle initializers in both PDBs. The interior address checks do not establish the contents of the data.

### Reproduction and remaining offsets

Use the preceding private 796-object procedure with the retained tier1 archive, original stdafx.obj and matching PCH. Run each job separately under the run-win wrapper with one compiler or linker. The control reproduced raw .text SHA-256 `884c5051f449e359804cfe62156291a27dfc632d90608e58f0be9eeb3ceedee7`. Recompile ai_motor_track, ai_rotorwash, director, director_scene_elimination, bm_mp_coop_gamerules, npc_baby_headcrab, bm_playeranimstate, bm_ai_depositions, bms_shareddefs, bms_shared_utils, bms_usermessages and bms_basedetenator. Apply game_link_sources and link with the retained arguments. The final raw .text SHA-256 is `eb94302601e4743b54cd2c67c8afb1cfa7e36be491a155efe98492a5554fa507`.

A separate compile with current headers and a fresh PCH matched all 1,225 COFF functions by name, raw code and relocations. With BMS_WIN32_SERVER undefined, expanding the moved definitions recovered the original source statements. All 63 win9 and six win tests passed. I did not run a full build or launch the game. The surveys, ledgers and scores are unchanged.

The 932 trigger pairs remain 16 bytes early. Retail places the 688 aligned bytes of logic_achievement at 0x102d3650. The rebuild still places them at 0x101c1090. Moving that object alone would disturb the aligned code before world. The 474 pairs starting at 0x10494e70 remain 96 bytes late. Around NPC_Fire the distance to the following method is 960 bytes in the rebuild and 1,088 in retail. Five subsequent methods start 32 bytes early before two one-byte virtual methods occupy separate aligned slots. All 569 pairs starting at 0x104b1800 remain aligned. All three groups still match at their paired starts after masking.

### Navigation and library offsets after the folder changes

I rechecked the final DLL with the integration 12 procedure pairing described above. These groups use the rebuilt addresses as endpoints. Every pair below agrees at the rebuilt length after masking address fields. Branch targets and data addresses still need independent checks.

| First start | Last start | Bytes early | Pairs | Paired bytes |
|---|---|---:|---:|---:|
| 0x104da6e0 | 0x104e5cc0 | 32 | 64 | 46,997 |
| 0x104e6210 | 0x10520e70 | 48 | 1,302 | 214,505 |
| 0x10520f60 | 0x1052bbe0 | 48 | 182 | 42,692 |
| 0x1052bc80 | 0x1052bd80 | 48 | 3 | 343 |
| 0x1052be60 | 0x1053a0b0 | 48 | 370 | 52,851 |

The last aligned pair before this region starts at 0x104da540. BumpFileHistory follows at 0x104da5b0 and occupies 292 bytes before alignment. The second displacement begins after the 448-byte CNavMesh::MarkJumpAreas at 0x104e6050. A separate pair at 0x1052bc10 fails the masked comparison at its survey address. The table excludes that pair and two intervening pairs with other offsets.

The final PE section headers give a virtual size of 933,996 for .reloc versus 933,932 in retail. Both have a raw size of 934,400.

## Win32 server navigation and panel order at fdfe89ff5

The private control reproduced raw .text SHA-256 `eb94302601e4743b54cd2c67c8afb1cfa7e36be491a155efe98492a5554fa507`. The first two edits put all 1,921 pairs in the preceding table at their retail addresses. Their 357,388 bytes agree after masking. Of those procedures, 809 match literally.

| Scoped link | Whole-file differences | Raw .text differences | Raw .reloc differences |
|---|---:|---:|---:|
| Reproduced control | 6,001,253 | 3,602,801 | 783,965 |
| History loop and jump test | 5,655,858 | 3,243,716 | 797,728 |
| Move the panel interface before the navigation panels | 5,637,333 | 3,231,363 | 791,700 |
| Keep the four interface functions in declaration order | 5,637,188 | 3,231,218 | 791,700 |
| Refresh NavUI and eight VGUI library members | 5,630,624 | 3,225,428 | 791,121 |

The last link removes 377,373 code differences and 370,629 whole-file differences. Of the .text bytes, 398,825 start matching and 21,452 stop matching. The .reloc count increases by 7,156. The four section RVAs, raw offsets and raw sizes still equal retail. The virtual sizes differ by −48 bytes in .text, +112 in .rdata, −32 in .data and +80 in .reloc.

### Why the offsets changed

In [BumpFileHistory](../../../../game/server/nav_file.cpp) the Win32 server caps the history at 99 and counts forward through the backups. The expression `MIN( 99, historyCount )` puts the constant first. The destination counts down from that limit. The old loop counted down using the source index. Both rename the same files in descending order. VC12 now keeps the destination in EDI, computes the source in EBX and counts the remaining iterations in ESI. The body at 0x104da5b0 grew from 292 to 323 bytes and matches retail after masking. The next procedure starts at 0x104da700.

In [MarkJumpAreas](../../../../game/server/nav_generate.cpp) the server reads the slope limit into the same local at each test. It still reads the second value only if the first comparison fails. VC12 now decodes the second value through EAX before storing it, as retail does. This adds four bytes to a 448-byte body. MarkJumpAreas starts at 0x104e6070 and MarkStairAreas starts at 0x104e6240. Twelve stack displacements still differ after masking. VC12 swaps the slots for the lower normal and the limit, and loads the tolerance first for the addition. The two values still come from the same getters in the same call order.

The [Win32 builder](../win2/build2.py) links vgui_gamedll_int before bms_nav_ui. The four interface functions occupy the 176 bytes between usermessages and the navigation panel constructor at 0x10509e80. Only vgui_gamedll_int.cpp switches to `/Gy-`. VC12 then emits the functions in [declaration order](../../../../game/server/vgui_gamedll_int.h). ShowGameDLLPanel, CanShowGameDLLPanel, VGui_Shutdown and VGui_Init match after masking at 0x10509dd0, 0x10509e30, 0x10509e50 and 0x10509e60. This recovers the order without establishing which compiler switch retail used. Eight of the 796 server positions change. All 653 client inputs keep their order.

The retained NavUI object still used IsDataChanged. Recompiling with the [current TextEntry header](../../../../public/vgui_controls/TextEntry.h) selects HasDataChanged at 0x1050b770 and puts the two check button methods at 0x1050b780 and 0x1050b790. All 130 procedures in [0x10509dd0, 0x1050d5c0) now match at their retail starts after masking. Their 339 direct fields lead to 104 matching destination pairs. The 568 absolute fields give 211 one-to-one pairs.

Across [0x104da5b0, 0x1053a150), 2,096 of 2,099 PDB procedures match in place after masking. Besides MarkJumpAreas, the two misses are cosf and SinCos. Their bodies match literally at 0x10520f80 and 0x10520f60 in retail. The two KeyValues constructors formerly at 0x1052bc10 and 0x1052bdf0 match after masking at the new starts of 0x1052bc40 and 0x1052be20. These comparisons use the current PDB lengths and leave the historical pairings unchanged.

### Target checks

For the 1,921 pairs, 5,499 of 5,659 direct fields lead to masked matches at the callee's PDB length. Another 125 reach memmove and 33 reach memcpy. Each 1,604-byte CRT body matches outside its 50 HIGHLOW fields. The general decoder treats some inline table bytes as branches, so I compared the raw bodies and relocation offsets separately. Both remaining calls reach MarkJumpAreas at the correct address.

The eight direct fields in the two resized functions lead to five matching callee pairs. Their 31 absolute fields use 13 address pairs. I checked the filename format, float constant and sign mask against retail. Other paired procedures support the security cookie, filesystem pointer and navigation vector addresses. Both slope initializers match after masking at 0x1002f0a0 and 0x1002f0d0. They reference the correct names and the same two ConVars as the jump test, including offsets 28 and 44 for the parent and float fields.

Of the 8,051 absolute fields in the 1,921 pairs, 372 keep their local offsets, 253 match import slots and 1,741 others retain their numeric values. I checked 347 code destinations at their PDB lengths, 1,073 strings, 204 floating constants and 146 type names or vtables by RTTI. For 1,874 more fields at least one other paired procedure agrees on a single destination. I found no independent confirmation for 2,028 fields.

The remaining 13 fields share rebuilt addresses that paired procedures associate with multiple retail destinations. Two concern CTEClientProjectile. The historical initializer pairing at 0x10016d00 names CTE_TauBeam in retail. At 0x100317b0 both images name CTEClientProjectile and agree with the references in ServerClassInit and GetServerClass. Eight fields involve the starts and ends of the choreography lookup tables. The two end addresses coincide with other objects in the rebuild. Retail separates those addresses.

The last three fields are float references that had different values before this change and still do. MatrixInverseGeneral uses about 0.00001 where retail uses 0.000001. ConVar::InternalSetVectorFromString loads the degrees-to-radians factor and 0.5 in the opposite order for the sine calculation. The masking checks alone do not establish identical data or behavior.

### Fixed matches and regressions

| Fixed-position match | Control | Refreshed | Lost | Gained |
|---|---:|---:|---:|---:|
| Literal map intervals | 5,086 | 6,150 | 2 | 1,066 |
| HIGHLOW positions and values | 30,014 | 32,906 | 3 | 2,895 |
| Code references to imports | 1,488 | 1,747 | 1 | 260 |
| Import slots | 176 | 176 | 0 | 0 |
| Startup pointers | 2,847 | 2,847 | 0 | 0 |

All 5,456 initializer names, owners and addresses remain in the same order. The five previously aligned ranges retain every literal interval, HIGHLOW match and import reference. In ascending address order their raw code differences fall by 704, 1,395, 344, 1,848 and 411.

Both lost literal intervals span 16 bytes. SporeTrail::GetServerClass moves intact from 0x104f9d10 to 0x104f9d40. The CAI_Hint name holder cleanup moves from 0x105b1180 to 0x105b1220. Its jump displacement changes to keep the destination at 0x10050ad0. The HIGHLOW fields at offset one in those two intervals keep their values, 0x11103f54 and 0x108351a0. The third lost HIGHLOW is the lost import reference. LangCountryEnumProc still calls GetLocaleInfoW through 0x105c4038. The operand moves from 0x105aa530 to 0x105aa5d0.

I compared 38,401 unchanged project procedures by name, size and owner. All 29,479 changed direct fields lead to corresponding symbols. No bytes differ outside direct and HIGHLOW fields. Of the absolute fields, 125,294 agree by symbol or import, 3,022 by local offset and 54,883 by unchanged value. The other 25 fields refer to 15 address pairs. Twenty-four keep their displacement from both adjacent named symbols and one from the preceding symbol only.

### Reproduction

Use the preceding private 796-object control with its matching stdafx object and PCH. Compile nav_file.cpp, nav_generate.cpp and vgui_gamedll_int.cpp with the updated server flags. Keep /Z7 and /cgthreads1, omit /MP and use the updated game_link_sources order. The scoped link with the retained VGUI library has raw .text SHA-256 `027b3a92a071c7678aaab9253cfc27e2a22b74c12cefb73665b3a2952b1ff905`.

I also regenerated the PCH with current headers and compiled those three files, gameinterface.cpp and NavUI/NavUI.cpp. Their COFF code and relocations agree with the same sources compiled using the retained PCH. Mixing fresh PCH clients with the original stdafx object fails LNK2011. The old VGUI archive also lacks three sizing methods referenced by the current NavUI object.

For the refreshed link, keep the matching retained PCH and stdafx pair and recompile NavUI/NavUI.cpp. As in the [engine refresh](windows-engine-order.md), update TextEntry, Button, Frame, Label, ComboBox, FileOpenDialog, TreeView and BuildModeDialog in a private vgui_controls.lib using the integration 12 FA arguments and member order. The four added sizing functions each occur literally once in retail. The refreshed raw .text SHA-256 is `f58989e1817f4b315cb339efb4eeaed1e707d9d802b84b1134200f80d8f4e218`. BuildGroup and the CRT copies of memmove and memcpy still start 16 bytes early.

I ran each Windows job separately through run-win. All 64 win9 and six win tests passed. I did not run a full build or launch the game. The surveys, ledgers and scores are unchanged.

### Which matches overlap and which libraries need a rebuild

The 130 panel starts and the 1,921 survey starts have no addresses in common. Together they account for 2,051 of the 2,096 masked matches in the wider region. Only 809 of the 1,921 survey bodies match literally. The other 1,112 still differ in address fields.

I read the floats pointed to by three HIGHLOW fields in the refreshed server, the [scoped engine](windows-engine-order.md) with raw code SHA-256 starting with `50ec5e62` and both retail DLLs. The engine agrees with both retail images on all three. The server link retains older values.

| Function and operand offset | Server link | Engine link and both retail DLLs |
|---|---:|---:|
| MatrixInverseGeneral +0xb1 | 0.00001 | 0.000001 |
| ConVar::InternalSetVectorFromString +0xac | 0.01745329 | 0.5 |
| ConVar::InternalSetVectorFromString +0xb4 | 0.5 | 0.01745329 |

Use the function starts 0x10526fc0 and 0x10531200 in both servers and 0x1026d0d0 and 0x10274bc0 in both engines. Read each 32-bit pointer, then read a little-endian float at the destination. The source already contains the [smaller threshold](../../../../mathlib/vmatrix.cpp) from `7908ed754` and the [MSVC half-angle order](../../../../tier1/convar.cpp) from `4cf7cced0`. Rebuild the server's vmatrix and convar members before evaluating new source changes.

## Win32 server control factories and math globals at f5d922483

The scoped server link removes 464,000 raw code differences and 465,613 whole-file differences. All four section RVAs, raw offsets and raw sizes still match retail. The virtual size differences are −32 bytes in .text, +96 in .rdata, −64 in .data and +100 in .reloc. The final raw .text SHA-256 is `2c67387dcea1016e478a5f5cc01269750f740de7723d9e00bf93496ae0637213`.

| Scoped link | Whole-file differences | Raw .text differences | Literal map intervals | Exact HIGHLOW fields |
|---|---:|---:|---:|---:|
| Reproduced control | 5,630,624 | 3,225,428 | 6,150 | 32,906 |
| Refresh vmatrix and convar | 5,630,617 | 3,225,421 | 6,150 | 32,908 |
| Move the factories and refresh default mathlib_base | 5,165,616 | 2,761,373 | 8,082 | 34,637 |
| Final inputs with the previous server order | 5,630,769 | 3,225,384 | 6,152 | 32,910 |
| Use StudioRender math and refresh the remaining panel objects | 5,165,011 | 2,761,428 | 8,084 | 34,637 |

The last two links use the same objects and libraries. Only the server object order changes. Moving vgui_controls.obj accounts for 463,956 fewer code differences and 465,758 fewer whole-file differences with those inputs.

### Which inputs explain the changes

Recompiling [vmatrix](../../../../mathlib/vmatrix.cpp) and [convar](../../../../tier1/convar.cpp) fixed all three operands above. The field at 0x10527071 points to 0x106046dc, where the four bytes match the retail float at 0x10603fec. Both images now use 0x105d7638 for 0.5 at 0x105312ac and 0x105eba64 for the degrees-to-radians factor at 0x105312b4. These two archive replacements alone corrected seven code bytes and lost none.

The current [mathlib_base](../../../../mathlib/mathlib_base.cpp) puts SinCos at 0x10520f60 and cosf at 0x10520f80. The entire 48-byte interval matches literally. The default archive puts the initialization flag 24 bytes after vec3_origin. Retail puts it two bytes before the vector, at 0x1110dc72. The [Win32 builder](../win2/build2.py) now selects the existing mathlib_studio archive for server_bms. The flag, vector, lastExponent and MMX flag start at 0x1110dc42, 0x1110dc44, 0x1110dc5c and 0x1110dc61. All four are 48 bytes below retail. The engine keeps its private interfaces archive. The server and client use the ordinary interfaces archive.

The server now links [vgui_controls.cpp](../../../../public/vgui_controls/vgui_controls.cpp) immediately after usermessages and before vgui_gamedll_int. Its factory references pull Button, EditablePanel, ImagePanel, Label and Panel out of the library first, in declaration order. Previously vgui_gamedll_int pulled in controls.obj and Panel.obj first. Eight of 796 server input positions change. All 653 client positions stay fixed.

The VGUI procedures still total 335,872 bytes. The extra 16 bytes come from how the linker groups shared virtual call thunks between procedures. Two Button thunks move out of Menu. Two ListPanel thunks move out of TextEntry, one to ComboBox and one to ListPanel. After alignment the space occupied by the thunks grows by 16 bytes each in Button, ComboBox and ListPanel and shrinks by 16 each in Menu and TextEntry. BuildGroup now starts at 0x105846c0 and the CRT code that follows the panels starts at 0x105909aa.

The final refresh removes the duplicate public descriptor for the private Panel layout base and fixes the order of SetSingleSelectMode and SetSingleSelectedItem at 0x1055fba0 and 0x1055fbb0. Compared with the default math trial, the combined refresh costs 55 raw code bytes and recovers 605 whole-file bytes. The final link has 2,851 more .reloc differences than the control.

### Fixed positions and targets

| Measure | Control | Final | Lost | Gained |
|---|---:|---:|---:|---:|
| Literal map intervals with both boundaries fixed | 6,150 | 8,084 | 3 | 1,937 |
| HIGHLOW positions and values | 32,906 | 34,637 | 41 | 1,772 |
| Import references | 1,747 | 1,968 | 0 | 221 |
| Import slots | 176 | 176 | 0 | 0 |
| Startup pointers | 2,847 | 2,913 | 0 | 66 |

The two links contain the same 5,456 initializer names and owners. The order or address changes at 79 positions. All 109 PDB procedures starting in [0x10032920, 0x10033670) match after masking. All five previously aligned ranges keep their procedures, literal matches, exact HIGHLOW fields and import references. In ascending address order the raw code differences drop by 545, 759, 200, 1,266 and 219. Across .text, 468,455 bytes start matching and 4,455 stop matching.

Image::SetFrame moves intact from 0x1058e800 to 0x1058e810. Its old 16 bytes still match retail inside the preceding interval. The other two lost intervals no longer match at their old offsets. The ai_debug_speech and DT_SporeTrail send table cleanups move forward 16 bytes to 0x105b1620 and 0x105c25b0. Their jumps still reach 0x10530410 and 0x1015da40. Their HIGHLOW operands move with them and retain 0x10837790 and 0x11103f68. The other 39 lost HIGHLOW fields stay in place. They still reference the same named exit handlers, which moved forward 16 bytes.

The 1,921 survey bodies and 130 panel bodies all match at their retail starts after masking. Of these, 906 and 25 respectively match literally. For the survey, 5,657 of 5,659 direct fields lead to matching callee bodies. Both exceptions reach MarkJumpAreas at 0x104e6070. Its 12 stack displacement differences remain. The 339 direct panel references reach 104 matching callee pairs.

All 2,363 procedures in [0x1053a170, 0x105909aa) and 633 in [0x105909aa, 0x105b05d0) match in place after masking. Of these, 1,080 and 285 match literally. All 5,609 direct fields in the first range lead to matching callees. The 5,945 nonlocal absolute fields give 1,657 one-to-one pairs. I could not independently confirm 2,904 of those fields. For the second range, 2,310 direct fields reach matching callees and the remaining 72 keep the same addresses.

The CRT routines memmove at 0x105919a0 and memcpy at 0x10593110 each span 1,604 bytes and contain 50 HIGHLOW sites. Each has four differing bytes in three operands. The references to `__favor` at +0x23 and +0x59 and `__isa_enabled` at +0x4b agree with the address pairs in `__isa_available_init` and memset.

I compared 38,407 project procedures by name and size across the two builds. The linker selects a different object for 15 shared procedures. All 19,501 changed direct fields reach corresponding symbols. The three corrected floats explain the only conflicts with the old named targets. Of 890 other changed absolute fields without a unique symbol pairing, 886 retain their offsets from both adjacent symbols and one from the preceding symbol. Two access the math initialization flag, which changed linkage. The remaining field in SeedRandSIMD points to 0x1112ba20, 48 bytes below its retail target. No bytes changed outside direct and absolute fields in these procedures.

All 323 PDB procedures starting in [0x105b0630, 0x105b1dc0) match after masking. The next mismatch is the exit handler for g_ModelSoundsCacheSaver at 0x105b1dc0. Retail writes the vtable pointer before the jump. The local handler omits that store. The scalar deleting destructor at 0x1010caf0 also lacks that store. It lies inside an earlier aligned range. I left both unchanged.

### Reproduction

Start from the preceding refreshed link and its matching PCH and stdafx object. Keep the integration 12 FA Release flags, /Z7 and /cgthreads1, omit /MP and retain the librarian member order. Rebuild vmatrix and mathlib_base in mathlib/studio with /DBMS_WIN_STUDIO_MATH. Rebuild convar in tier1. Combine tier1.lib with Rpcrt4.lib in the private server directory and retain the explicit RPC input.

Recompile bms_nav_ui, AttributeTool, MeshTool, NavMenu and SelectionTool with /DBMS_WIN32_SERVER. Keep the eight previous VGUI replacements and recompile the 31 linked members that still emitted the public virtual base descriptor.

`AnimatingImagePanel`, `AnimationController`, `BitmapImagePanel`, `CheckButton`, `CircularProgressBar`, `CvarToggleCheckButton`, `Divider`, `EditablePanel`, `ExpandButton`, `GraphPanel`, `ImagePanel`, `ListPanel`, `ListViewItem`, `ListViewPanel`, `Menu`, `MenuBar`, `MenuButton`, `MenuItem`, `MessageBox`, `Panel`, `PanelListPanel`, `ProgressBar`, `RadioButton`, `RichText`, `ScalableImagePanel`, `ScrollBar`, `ScrollBarSlider`, `Slider`, `ToggleButton`, `TreeViewListControl` and `URLLabel`.

Use game_link_sources for the 796 project inputs. The separate studio directory reproduced the trial's raw .text hash, 39,038 PDB procedure records and 102,982 map entries. The two trials differed in 22 .rdata bytes. Each Windows command ran separately through run-win. VC12 reported C4189 in RichText and LNK4221 for newbitbuf.obj. All 64 win9 and six win tests passed. I ran no full build or game. The surveys, scores and ledgers are unchanged.

## Win32 server exit handlers at 5d04cd5bd

The five destructor changes close the 32-byte virtual .text gap. The scoped link with the original object order has 2,749,397 raw code differences and 5,153,379 file differences. Its raw .text SHA-256 is `84a0e451df6b8cd898a94a2802df476c46da60188f0d104a6763acf243b5598b`. It keeps all 5,456 startup entries in place, including the 2,913 retail pointer matches.

VC12 writes the derived vtable in both the scalar deleting destructor and the exit handler when the class declares an empty destructor. The Win32 server now declares one in [CModelSoundsCacheSaver](../../../../game/server/baseentity.cpp), [CBlackMesaNPCDebugSystem](../../../../game/server/bms/bms_debug_npcs.cpp) and [CBlackMesaGibManager](../../../../game/server/bms/bms_gib_manager_server.h). [CSquadManagerSystem](../../../../game/server/bms/squadmanagersystem.cpp) and the [behavior tree save/restore operations](../../../../game/server/bms/behaviortreenode_saverestoreoperations.h) now use implicit destructors there. The other builds retain their original declarations and definitions.

| Class | Local scalar VA | Retail scalar VA | Exit VA in both images | Exit length change |
|---|---|---|---|---|
| Model sounds cache saver | 0x1010caf0 | 0x1010caf0 | 0x105b1dc0 | 10 to 20 |
| Behavior tree save/restore operations | None | None | 0x105b7a50 | 30 to 20 |
| Gib manager | 0x103643e0 | 0x10364630 | 0x105b9d00 | 10 to 20 |
| Squad manager | 0x1036b440 | 0x1036b6b0 | 0x105b9fd0 | 20 to 10 |
| NPC debug system | 0x103ad570 | 0x103ad7b0 | 0x105bb1b0 | 10 to 20 |

The table uses the final object order below. The four scalar bodies occupy the same 48-byte slots at both 33 and 39 bytes. The cache saver and NPC debug system each add one 16-byte slot at exit. The gib and squad changes cancel. The behavior tree handler still takes two slots.

I followed the complete object locators to the four RTTI class names and read each scalar address at vtable offset 0x34. Both cache saver vtables start at 0x105fa1b0. The global initializer at 0x100050c0 registers 0x105b1dc0 and writes the same vtable to the object that the handler destroys. The other three initializers are at 0x100181e0, 0x100189f0 and 0x1001bfb0. The behavior tree accessor at 0x102d9be0 matches retail at 0x102d9ef0 and registers 0x105b7a50 in both. All nine resized procedures match at their PDB lengths after masking. All 14 direct calls and jumps reach matching callee bodies.

### CharacterFile and the startup table

The [server link order](../win2/build2.py) now places [CharacterFile](../../../../public/CharacterFile.cpp) after bm_killstreak_announcer and before bm_nav_area. The move alone removes 65,401 raw code differences and 160,372 file differences with the same five rebuilt objects. The combined gain over 5d04cd5bd is 77,432 code bytes and 172,004 file bytes. All four section RVAs, raw sizes and raw offsets match retail. Virtual sizes differ by 0 in .text, +96 in .rdata, −64 in .data and +112 in .reloc.

| Scoped link | File differences | Raw .text differences | Literal map intervals | Exact HIGHLOW fields | Startup pointer matches |
|---|---:|---:|---:|---:|---:|
| Control | 5,165,011 | 2,761,428 | 8,084 | 34,637 | 2,913 |
| Cache saver | 5,164,154 | 2,760,117 | 8,088 | 34,773 | 2,913 |
| Also NPC debug system | 5,157,560 | 2,749,402 | 8,105 | 36,494 | 2,913 |
| All five, original order | 5,153,379 | 2,749,397 | 8,105 | 36,494 | 2,913 |
| All five, CharacterFile moved | 4,993,007 | 2,683,996 | 8,183 | 38,617 | 4,451 |

Only 86 of the 116 similar procedures after the cache saver come before client.obj. The first command initializer at 0x10005ef0 registers 0x105b2520 for buddha_command. Its handler jumps to 0x10530400. The old CharacterFile handlers jump to 0x10530410. All 30 client handlers precede the 13-element send property cleanup at 0x105b2700. In both images ServerClassInit for DT_CollisionProperty at 0x1014abc0 registers that cleanup through the operand at 0x1014ae40. Its 681-byte body matches after masking.

The 36 CharacterFile initializers now start at 0x1001aaa0 and their handlers at 0x105bab10. All 36 pointers at zero-based slots 2995 through 3030 match retail. For each initializer I checked the name, help and default strings, direct destinations and registered handler. Each handler receives the object that its own initializer constructed. The linker now takes the pooled string `mp_scientist_hev` from bm_mp_teamplay_gamerules.obj. No PDB procedure changed owner.

All 5,456 initializer names and owners survive. Removing the 36 CharacterFile entries leaves 5,420 in identical order. The move changes 2,540 slots by identity and 2,527 by pointer value. Of 1,542 new pointer matches, 1,513 also match at the masked PDB length. Four old pointer values stop matching. The old bodies at slots 1097, 1119 and 1606 already differed from retail after masking. Slot 1598 called DataMapInit for CPhysBoxMultiplayer at 0x1024cbd0. Retail calls ServerClassInit for DT_RopeKeyframe at 0x10263160. The local 785-byte rope routine matches retail there after masking.

### Exit order and losses

| Local PDB starts | Procedures | Retail placement | Direct fields reaching matching bodies |
|---|---:|---|---:|
| [0x105b0630, 0x105b4350) | 758 | Same | 788 |
| 0x105b4350 | 1 | 0x105b78f0 | 1 |
| [0x105b4360, 0x105b7900) | 728 | 16 bytes earlier | 743 |
| [0x105b7900, 0x105c3800) | 2,682 | Same | 2,716 |

All 4,169 procedures match at those placements after masking. The last range includes all 112 starts in [0x105c2780, 0x105c3320). The absolute fields give one-to-one address pairs within each row. This check alone cannot distinguish all the owners. For example, at 0x105b4350 both bodies jump to the name holder destructor. The registration in the local DataMapInit at 0x101c1090 names CLogicAchievement. Its retail counterpart at 0x102d3650 registers 0x105b78f0. Retail registers 0x105b4350 for CLogicMeasureMovement. I left logic_achievement.obj in place because moving its 688 code bytes alone would displace the aligned ranges before world.

Across raw .text, 81,575 bytes start matching and 4,143 stop matching. The link gains 101 literal intervals and loses two. Both losses were coincidences. The old handler at 0x105b4bf0 belonged to mp_mapcycle_empty_timeout_seconds. Retail registers that address for le_gr_distfactor. The former now starts at 0x105b49c0, still 16 bytes after its retail address. At 0x105bae10 the old registration named CTargetHelicopterCrash. Retail and the new link both register CAI_BaseHelicopter there and CTargetHelicopterCrash at 0x105bae20.

The link gains 3,986 exact HIGHLOW fields and loses six. Four operands retain their values in the same named handlers, 16 bytes later for 0x105badf1, 0x105bae11 and 0x105bb061 and 32 bytes later for 0x105c1041. The field at 0x105b4bf1 moves with the map cycle handler and its object moves down 4,328 bytes. The field at 0x1000831b belonged to the CPhysicsShake initializer, now at 0x10007c50. Retail initializes CFogController at the old location.

All five earlier aligned groups retain every literal procedure, literal interval, exact HIGHLOW field and matching import reference. The 1,921 navigation and 130 panel procedures still match at their retail starts after masking, with 906 and 25 literal matches. All 2,363 VGUI and 633 CRT procedures still match in place after masking, with 1,086 and 285 literal matches. All 176 import slots and 1,968 matching import references survive.

For the other 38,399 project procedures with unchanged name and size, all 7,527 changed direct fields lead to corresponding symbols. Of 11,228 changed absolute fields without a unique named target, 11,221 keep their offsets from both adjacent symbols and seven from the preceding symbol. I found no changed bytes outside direct and absolute fields in these procedures.

### Reproduction and remaining wind gap

Start with the preceding scoped link at 5d04cd5bd, raw .text SHA-256 `2c67387dcea1016e478a5f5cc01269750f740de7723d9e00bf93496ae0637213`. In a private copy, retain the PCH, stdafx object, archives and integration 12 FA Release flags. Compile baseentity.cpp and the four files under game/server/bms named behaviortreenode_saverestoreoperations.cpp, bms_debug_npcs.cpp, bms_gib_manager_server.cpp and squadmanagersystem.cpp. Use /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP. Run each compiler and linker invocation separately through run-win.

Link with /CGTHREADS:1 and the 796 inputs from game_link_sources. CharacterFile moves from zero-based position 93 to 572. The 653 client inputs retain their order. Recompiling all five together and linking through the builder reproduced the trial's raw .text SHA-256 `dc6e14f1d42ad78a34276899943a0bbd7871a76481d771af3ca01b942cd6e641`, all 39,038 PDB procedure records and all 102,982 map entries. The two links differed in 22 .rdata bytes. Compare with raw_pe.difference, use llvm-pdbutil dump --symbols for lengths and winmatch.pe_fields on each image, and read the startup DWORDs in .rdata [0x2dc, 0x581c). All 64 win9 and six win tests passed.

A separate object probe in [effects.cpp](../../../../game/server/effects.cpp) wrapped m_EnvWindShared in a noncopyable embedded network variable that forwards both NetworkStateChanged overloads to CEnvWind. Its 99-byte factory matches retail at 0x10162720 after masking and uses 16 more aligned bytes. The 41-byte and 45-byte callbacks match 0x10164300 and 0x10164330. They account for the other 96 bytes before CBubbling::Precache. I kept this probe out of the link because those 112 bytes would shift the already aligned code at 0x101ddd40 and later. No full build, game launch, survey, score or ledger change took place.

## Win32 server wind and achievement order at d904d6791

The private link recovers all 678 uniquely paired starts that were 112 bytes early. They span 0x10164360 through 0x1017fc10 and cover 106,031 procedure bytes. All 678 match retail after masking at their PDB lengths and 400 match literally. Of 1,817 direct calls and jumps, 1,745 have identical destinations and 1,815 reach matching bodies. Both exceptions still call CBaseEntity::Restore at 0x101184a0.

| Measure | d904d6791 | Scoped link |
|---|---:|---:|
| Raw .text differences | 2,683,996 | 2,106,558 |
| File differences | 4,993,007 | 3,995,551 |
| Literal map intervals | 8,183 | 11,857 |
| Exact HIGHLOW fields | 38,617 | 54,702 |
| Matching import references | 1,968 | 2,339 |
| Matching startup pointers | 4,451 | 5,441 |

The raw .text SHA-256 is `d655b59eba08fb99ae09593e4c12893175857b971b1362d2d66d35e6fbc4fc96`. All four section RVAs, raw offsets and raw sizes match retail. Virtual sizes match in .text at 6,039,544 bytes and .data at 9,996,360 bytes. The .rdata and .reloc sections exceed retail by 128 and 88 virtual bytes.

### Where the offsets cancel

The table tracks the change in the next aligned start relative to d904d6791. The [server order](../win2/build2.py) moves logic_achievement.obj from zero-based position 209 to 368, between bms_achievements and attackcomponent_base. The 688 bytes it vacates cover exactly the missing wind, movement, spawn and light code before 0x101ddd40.

| Change in link order | Aligned bytes | Cumulative shift |
|---|---:|---:|
| Wind factory and both callbacks | +112 | +112 |
| DecayPunchAngle | +16 | +128 |
| LadderMove | +96 | +224 |
| IsSpawnPointValid | +80 | +304 |
| Remove logic_achievement at 0x101c1090 | −688 | −384 |
| Both InputSetColor methods | +160 | −224 |
| SetUpBBoxCone | +224 | 0 |
| Insert logic_achievement at 0x102d3640 | +688 | +688 |
| Omit the IDirectorScenario scalar deleting destructor | −48 | +640 |
| CAI_RotorWash::DidPush | +96 | +736 |
| CBabyCrab::SelectSchedule calls its base | −736 | 0 |

The [wind wrapper](../../../../game/server/effects.cpp) forwards both change notifications without copying the embedded event queues. The 99-byte factory and the 41-byte and 45-byte callbacks match at 0x10162720, 0x10164300 and 0x10164330 after masking. Both factory vtable operands match literally. The callbacks reach CBaseEdict::StateChanged and GetChangeAccessor at their retail addresses. Four shared RTTI symbols move from env_wind_shared.obj to effects.obj.

[Movement](../../../../game/shared/gamemovement.cpp) initializes the damped punch velocity with the same three component products. LadderMove inlines the default collision assignment on ladder entry and jump. Its 2,300 bytes match after masking, including the positions of all 16 direct transfers. Each reaches the retail address and a matching body. The [spawn check](../../../../game/shared/gamerules.cpp) adds the origin to the same scaled bounding box corners. VC12 now evaluates the box first. The PVS and occupancy checks retain all ten direct destinations. Retail has an extra cookie check.

The two [light color inputs](../../../../game/server/newlights.cpp) call Set on the network color. Both 108-byte bodies match after masking and call CBaseEdict::StateChanged. The cone calculation zeros roll, normalizes the forward direction twice and crosses world up with that direction. It scales the two transverse vectors once for the same nine bounds checks. The half-angle test keeps the 88 and 92 degree endpoints. An unordered angle now takes the radius calculation branch as in retail.

[IDirectorScenario](../../../../game/server/bms/coop/idirector.h) uses the same NO_VTABLE declaration as IDirector. The abstract class has an empty destructor. Omitting its standalone vtable keeps .rdata within the retail raw size. The 149-byte survival destructor matches retail at 0x1030fd80 after masking. [Rotor wash](../../../../game/server/bms/ai_rotorwash.cpp) calls VectorNormalize directly on the horizontal direction. The [baby headcrab](../../../../game/server/bms/npc_baby_headcrab.cpp) delegates the duplicate schedule selection to its base. The five-byte jump and the 751-byte base method match retail at 0x103e58a0 and 0x103e58b0 after masking.

Four resized bodies occupy the retail number of aligned slots but still differ after masking. Local and retail lengths are 999 and 995 for DecayPunchAngle, 685 and 681 for IsSpawnPointValid, 1,890 and 1,896 for SetUpBBoxCone, and 948 and 953 for DidPush. The trigger region still runs 16 bytes early. DataMapInit for CLogicAchievement matches at retail 0x102d3650 and registers 0x105b78f0 in both images.

### Startup and preservation checks

All 5,456 initializer names and owners survive. The two logic_achievement entries move from slots 1006 and 1007 to 2051 and 2052. The other 5,454 retain their order. All 990 new pointer matches also match at their masked PDB lengths. No previous match drops out. The 15 remaining pointer differences occupy zero-based slots 3279 through 3283, 3294 through 3297, 3324 through 3326 and 3337 through 3339. All 4,169 exit procedures in [0x105b0630, 0x105c3800) now match in place after masking. All 4,248 direct transfers reach matching bodies.

The 4,216 starts in [0x101ddd40, 0x102a5f90) retain their identities and the same 13 masked mismatches. All 1,921 navigation, 130 panel, 2,363 VGUI and 633 CRT procedures still match at their retail starts after masking. Their literal procedure counts rise to 1,093, 35, 1,260 and 317. No prior literal procedure, literal map interval, exact HIGHLOW field or matching import reference drops out of these groups.

### Losses and targets

Across raw .text, 613,057 bytes start matching and 35,619 stop matching. The link gains 3,703 literal map intervals and loses 29. Eight retain identical bytes at their new starts. CEnvSplash::GetDataDescMap moves forward 16 bytes, CBaseNPCMaker::ChildPreSpawn moves back 384, and the CRoundStart factory Destroy method and five ragdoll manager methods move forward 640. Twenty exit handlers move back 16 bytes and their objects move forward 40. The remaining interval at 0x104885b0 still returns the same named server class, whose address moves forward 72 bytes.

The link gains 16,134 exact HIGHLOW fields and loses 49. The shifts below follow each operand in its named procedure.

| Formerly matching fields | Count | Field shift | Target shift |
|---|---:|---:|---:|
| Exit handlers | 23 | −16 | +40 |
| Initializers | 18 | −48 | +40 |
| Ragdoll manager | 4 | +640 | 0 |
| npc_xentacle and npc_xentree at 0x100292b6 and 0x10029326 | 2 | 0 | −24 |
| CEnvSplash at 0x10163391 | 1 | +16 | 0 |
| GetServerClass at 0x104885b1 | 1 | 0 | +72 |

For all 23 handlers I checked the registration, initializer strings and object operand in both the new link and retail. Each handler receives the object its initializer constructed. All 176 IAT entries match and all 3,687 references retain their import counts by name. The only lost matching import reference calls Msg through the same slot at 0x103686b6 instead of 0x10368436.

For 38,397 project procedures with unchanged names and lengths, all 28,910 changed direct fields lead to corresponding symbols. Of 33,034 changed absolute fields without unique named targets, 32,995 retain their offsets from both adjacent symbols, 38 from the preceding symbol and one from the following symbol. The address pairs are one-to-one. No other bytes changed in those procedures.

### Reproduction

Use a private copy of the d904d6791 link with raw .text SHA-256 `dc6e14f1d42ad78a34276899943a0bbd7871a76481d771af3ca01b942cd6e641`. Retain its archives, server PCH and stdafx.obj. Use integration 12 FA Release flags with /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP. Compile shared/gamemovement.cpp without /Yu or /Fp so VC12 reads the updated baseentity.h. Compile server/effects.cpp, server/newlights.cpp, server/bms/ai_rotorwash.cpp, server/bms/coop/director_scenario_survival.cpp, server/bms/npc_baby_headcrab.cpp and shared/gamerules.cpp with the retained PCH. All source changes use BMS_WIN32_SERVER.

Link the 796 project inputs in game_link_sources order with /CGTHREADS:1. The builder and the private trial produced the same raw .text hash. Read the 39,039 procedure records with llvm-pdbutil dump --symbols. Compare each image with winmatch.pe_fields, the adjacent map starts and the startup DWORDs in .rdata [0x2dc, 0x581c). Run each Windows command separately through run-win.

A separate fresh PCH compile reproduced the bytes and relocations of all 1,904 functions common to the seven objects. The standalone movement compile also emitted _hypot. Trying to link fresh stdafx.obj with the retained objects failed with LNK2011 because NavUI.obj references the original PCH. The verified link uses the original pair. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no survey, score or ledger.

### Rechecking the scoped link

The PDB lists 690 procedures from 0x10164360 through 0x1017fc10. All 690 moved forward 112 bytes and match after masking. Of those, 411 match literally. The 678 above count only procedures with one retail survey candidate for the object basename, undecorated name and size.

The retained link has 758 objects with CodeView LF_PRECOMP signature `0x1bff2443`, including NavUI.obj. The original stdafx.obj defines that signature in LF_ENDPRECOMP. The fresh stdafx.obj defines `0x410b8973`. Replacing only the creator and seven objects leaves the other consumers tied to the original signature. Keep the original creator with the retained objects for this comparison. To verify a fresh PCH link, rebuild all its consumers with that PCH. The two compiles agree on code and relocation records for the 1,904 common functions. The fresh link remains unverified.

## Win32 server registration and trigger order at 69d96b1ee

All 5,456 startup pointers now match retail. All 5,456 corresponding procedures match at their PDB lengths after masking address fields. The 932 survey procedures after CTriggerLook::Activate start at their retail addresses and match after masking. The private link has 175,706 fewer differing code bytes.

| Measure | 69d96b1ee | Scoped link |
|---|---:|---:|
| Raw .text differences | 2,106,558 | 1,930,852 |
| File differences | 3,995,551 | 3,829,595 |
| Literal map intervals | 11,857 | 12,944 |
| Exact HIGHLOW fields | 54,702 | 56,556 |
| Matching import references | 2,339 | 2,441 |
| Matching startup pointers | 5,441 | 5,456 |

The raw .text SHA-256 is `05807059f1dc90df62b5ab3cfd5a87a14c528b7b69d82dacc6aa3c2faea0335a`. All four section RVAs, raw sizes and file offsets match retail. The virtual sizes of .text and .data remain 6,039,544 and 9,996,360 bytes. The virtual sizes of .rdata and .reloc exceed retail by 128 and 96 bytes.

### Static registration order

[Osprey](../../../../game/server/bms/npc_osprey.cpp) and [LAV](../../../../game/server/bms/npc_vehicle_lav.cpp) already had the retail order in source at 69d96b1ee. Recompiling both replaced older objects. The [ceiling sentry](../../../../game/server/bms/npc_sentry_ceiling.cpp) now uses the Scout placement for its AI definitions on Win32. [Abrams](../../../../game/server/bms/npc_vehicle_abrams.cpp) now links its factory after the AI definitions on Win32. Its data map stays first.

The table lists the zero-based slots and initializer addresses in startup order. The last two columns give the addresses of the class schedule and squad slot objects. Those columns list the rebuild first and retail second.

| NPC | Slots | Initializers in order | Class schedule | Squad slot |
|---|---|---|---|---|
| Osprey | 3279 through 3283 | 0x1001d790, 0x1001d7c0, 0x1001d7e0, 0x1001d7d0, 0x1001d7f0 | 0x110d2960 / 0x110d2938 | 0x110d29ac / 0x110d2984 |
| Ceiling sentry | 3294 through 3297 | 0x1001d840, 0x1001d870, 0x1001d880, 0x1001d890 | 0x110d2ed0 / 0x110d2eb0 | 0x110d2f1c / 0x110d2efc |
| Abrams | 3324 through 3326 | 0x1001dbb0, 0x1001dbe0, 0x1001dc10 | 0x110d38d0 / 0x110d38a8 | 0x110d391c / 0x110d38f4 |
| LAV | 3337 through 3339 | 0x1001def0, 0x1001df20, 0x1001df50 | 0x110d3d40 / 0x110d3d20 | 0x110d3d8c / 0x110d3d6c |

Each row starts with the schedule and squad initializers and ends with the factory. Each schedule initializer calls CAI_LocalIdSpace::CAI_LocalIdSpace at 0x100abb60 on the schedule, task and condition members at offsets 4, 28 and 52. The squad initializer calls it once. The [class definition](../../../../game/server/ai_namespaces.h) accounts for the four-byte name pointer before the first member.

I identified the NPCs through RTTI in each image. In all four primary vtables, slot 600 points to GetClassScheduleIdSpace and slot 538 points to SquadSlotName. Their operands identify the objects above independently of startup order. The eight methods match after masking. Each factory object also points to the vtable for the corresponding CEntityFactory specialization.

The two intervening Osprey calls initialize CNPC_Osprey and CGruntList in that order, despite their descending addresses. The sentry has one intervening data map. The Abrams and LAV map initializers stay at slots 3323 and 3336. I checked the embedded class names and compared each DataMapInit body at the PDB length after masking.

| Map | Rebuilt call target | Retail call target |
|---|---|---|
| CNPC_Osprey | 0x103bf730 | 0x103bf680 |
| CGruntList | 0x103bf6a0 | 0x103bf5f0 |
| CNPC_Sentry_Ceiling | 0x103c31e0 | 0x103c3130 |
| CNPC_Abrams | 0x103c6410 | 0x103c6440 |
| CNPC_Lav | 0x103c8e50 | 0x103c8e70 |

All four factory initializers pass the retail entity names. The registration-only link recovered all 15 pointers without changing the code difference count. In that link EntityFactoryDictionary was still at 0x102b3000. The trigger change moves it to retail 0x102b3010.

Two other slots had matching pointers but different bodies. At slot 2755 the [map loader](../../../../game/server/bms/bms_auto_map_loader.cpp) now clears the active flag, empties the map list and initializes the index and time in the constructor body. VC12 emits the retail store order at 0x10018140. At slot 3288 the ceiling sentry passes an explicit empty help string for sk_sentry_light_color, as Scout does. The [ConVar implementation](../../../../tier1/convar.cpp) also stores an empty string when the caller omits it. The initializer at 0x1001d940 calls the retail overload at 0x10530030.

### Trigger through Blast Rain

[Activate](../../../../game/server/triggers.cpp) constructs a handle for the lookup result or an invalid handle for a missing entity. It stores that handle and tests it before issuing the same warning. VC12 now emits the retail stack frame and a 165-byte method at 0x102a5f90. Retail writes the handle directly into the member. The local method uses the stack temporary and different registers for the lookup, so it still differs after masking.

The next 940 PDB procedures move forward 16 bytes. Of these, 938 match after masking. Only CTriggerCamera::Enable at 0x102a81c0 and CVoteController::VoteControllerThink at 0x102c8710 differ. The 932 unique survey pairs account for 148,738 bytes and 525 literal matches. All 2,337 direct transfers in these pairs reach the retail address. The bodies at those destinations match after masking for 2,329 transfers. Four call CTriggerCamera::Enable, three call CBasePlayer::ShowCrosshair and one calls CBaseEntity::RemoveFlag.

Another 270 procedures move forward 16 bytes starting with BlackMesa_Relationship_Init at 0x102ccf30. Of these, 207 match literally and 266 match after masking. The four exceptions are the achievement Init methods for EthicallyQuestionable, PhdPacifism, PostMortem and ProfilicPopper. All 1,022 direct transfers in the 266 matching procedures reach matching bodies, including 1,010 at identical addresses.

The [Blast Rain controller](../../../../game/server/bms/attackcomponent_blastrain.h) keeps its virtual destructor. Defaulting it in the class lets VC12 omit the vtable store in the scalar deleting destructor. The body shrinks from 34 to 28 bytes and matches retail at 0x102d3ef0 after masking. The next procedure stays at 0x102d3f10. The two changes leave the rest of the procedure starts in place.

All eight address fields in Activate have the retail offsets. The direct calls to CBaseTrigger::Activate, CGlobalEntityList::FindEntityByName and CBaseEntity::GetDebugName reach matching bodies at the same addresses. The destructor calls operator delete at 0x101cdf90 in both images.

### Gains and losses

In .text, 175,762 bytes start matching and 56 stop matching. The .reloc section accounts for 10,566 more differing bytes. Across the file, 165,956 fewer bytes differ. The link gains 1,089 literal map intervals and loses two. Both methods retain the same bytes 16 bytes later. CPropVehicleDriveable::GetDataDescMap moves from 0x102bb950 to 0x102bb960 and CVoteControllerSystem::LevelInitPreEntity moves from 0x102c6490 to 0x102c64a0. Of 20 formerly literal procedures that move, 19 still match literally at the new address. GetDataDescMap still returns 0x107ed9dc. Its operand moves from 0x102bb951 to 0x102bb961, the sole loss against 1,855 new exact HIGHLOW fields.

The 176 IAT entries match retail. All 3,687 import references retain their counts by name or ordinal. The link gains 102 matching references and loses none. All startup names and owners survive, with only the 15 slot changes above. All 4,169 exit procedures match after masking and all 4,248 direct transfers in them reach matching bodies.

Of 38,409 project procedures, three changed length and the map loader initializer changed store order. I checked those four separately. In the other 38,405 procedures, all 6,139 changed direct transfer fields still point to the corresponding symbols. Twenty changed absolute fields point inside objects. Eight retain their offsets within the Osprey and sentry schedule objects. Twelve retain offsets 4 and 12 within six trigger data maps. No other instruction bytes changed in those procedures.

The earlier aligned groups lose no masked procedure, literal interval, exact HIGHLOW field or matching import reference. All 690 wind procedures still match after masking, with 423 literal matches. The 4,216 procedures before Activate in [0x101ddd40, 0x102a5f90) retain the same 13 masked mismatches. All 1,921 navigation, 130 panel, 2,363 VGUI and 633 CRT procedures still match after masking. Their literal counts are 1,105, 36, 1,260 and 317.

### Reproduction

Start with a private copy of the retained 69d96b1ee inputs for the link with raw .text SHA-256 `d655b59eba08fb99ae09593e4c12893175857b971b1362d2d66d35e6fbc4fc96`. Use the seven verified wind and movement objects, the original archives, server_bms.pch and stdafx.obj. The creator and all 758 PCH consumers use CodeView signature `0x1bff2443`.

Use the integration 12 FA Release server flags, /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7, /Yucbase.h and /cgthreads1 without /MP. Recompile triggers.cpp and the following bms sources in game/server.

* npc_osprey.cpp, npc_sentry_ceiling.cpp, npc_vehicle_abrams.cpp and npc_vehicle_lav.cpp
* bms_auto_map_loader.cpp and attackcomponent_blastrain.cpp
* npc_nihilanth.cpp, npc_nihilanth_pylon.cpp, npc_nihi_Ballz.cpp, npc_nihi_Shield.cpp, npc_nihi_animbeam.cpp and npc_nihi_teles.cpp

Link the retained 796 project inputs in the same order with /CGTHREADS:1. Run each Windows command separately through run-win. Read the 39,039 PDB procedures with llvm-pdbutil dump --symbols. Compare the adjacent map intervals and HIGHLOW fields, then read the startup DWORDs at .rdata offsets [0x2dc, 0x581c). Use winmatch.pe_fields at each PDB length for the masked comparisons. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no survey, score or ledger.

## Win32 server NPC behavior order at 7da64b39a

All 536 unique survey pairs from CAI_ForceLeapBehavior::GetSchedulingErrorName through CAI_BehaviorHost<CAI_BlendedNPC>::FValidateHintType now start at their retail addresses. All 85 pairs from ForceSelectedGo through SpeakMapmakerInterruptConcept also match after masking. Across [0x103d3130, 0x103fd4b0), 720 unique pairs cover 153,393 bytes. All 720 match after masking and 298 match literally.

| Measure | 7da64b39a | Private link |
|---|---:|---:|
| Raw .text differences | 1,930,852 | 1,773,899 |
| File differences | 3,829,595 | 3,665,107 |
| Literal map intervals | 12,944 | 13,265 |
| Exact HIGHLOW fields | 56,556 | 57,738 |
| Matching import references | 2,441 | 2,479 |

The raw .text SHA-256 is `e182d731a59e15aff559d682675084a68ad78bd87f277636c8ef31fe4cc8c2d1`. The four sections retain their retail RVAs, file offsets and raw sizes. The .text and .data virtual sizes still match retail at 6,039,544 and 9,996,360 bytes. The .rdata and .reloc virtual sizes exceed retail by 112 and 76 bytes.

### Where the 96 bytes came from

I first rebuilt Alien Controller, Alien Grunt, Bullsquid and Gargantua from unchanged source. All 2,246 normalized COFF functions matched the retained objects. The link order stayed fixed.

* [Taunt](../../../../game/server/bms/ai_behavior_taunt.cpp) now defines GetName out of line on Win32. Retail places this six-byte getter at 0x103a7940 between GatherConditions and GetNearestHintNode. The same vtable slot returned "Taunt" through 0x103f7670 in the old Gargantua object. The new getter at 0x103a79f0 still runs 176 bytes late, but its 16-byte allocation now belongs to the right object.
* [Alien Controller](../../../../game/server/bms/npc_alien_controller.cpp) now checks the return from the base OverrideMove. Retail branches to a SOUND_DANGER call at the end of the method on failure. The rebuild places that branch first. Both call CSoundEnt::InsertSound at 0x10287650 with radius 128 and the movement interval. The [base implementation](../../../../game/server/bms/ai_baseaviator.h) always returns true. The live path keeps the two obstacle checks. The method grows from 468 to 535 bytes, adding 64 bytes after alignment.
* ShouldAvoidPosition repeats the distance expression for DevMsg and returns explicitly on the second comparison. Its 417 bytes at 0x103d10b0 match retail at 0x103d10e0 after masking. The old body used 407 bytes. The extra 16 bytes bring the total shift to 96.

### Method order and compensation

The following names for three local helpers reproduce VC12's sort order. They are inferred from the bodies and callers. The source retains the previous names outside BMS_WIN32_SERVER.

| Helper | Old start | New and retail start | PDB bytes |
|---|---|---|---:|
| [Bullsquid](../../../../game/server/bms/npc_bullsquid.cpp) FireSpit as Spit | 0x103f41b0 | 0x103f6800 | 373 |
| [Gargantua](../../../../game/server/bms/npc_gargantua.cpp) SetFlameLife as ChangeFlameLife | 0x103f9270 | 0x103f72a0 | 88 |
| [Gonarch](../../../../game/server/bms/npc_gonarch.cpp) CanAttack as CanDoAttack | 0x103fcb80 | 0x103fcbc0 | 43 |

All three match after masking. The behavior host methods kept their relative order. Moving the 384-byte Spit allocation past SpeakMapmakerInterruptConcept puts ForceSelectedGo at 0x103f4210 and SquadSlotName at 0x103f6980. All 24 direct transfers in Bullsquid's HandleAnimEvent reach the retail addresses, including Spit. Inside Spit, eight transfers reach the same addresses and the ninth reaches the matching Create body at 0x1037a340 versus retail 0x1037a410.

ChangeFlameLife now follows CanFlinch. Both calls in Gargantua's HandleAnimEvent reach 0x103f72a0. All 45 direct destinations agree with retail. Moving GetName out of Gargantua removes 16 bytes here. MeleeAttack selects an integer scale before conversion, uses the equivalent hull accessors and passes the damage object directly to Break. It shrinks from 1,211 to 1,181 bytes, saving 32 aligned bytes. Its static initialization instructions still differ. All 19 direct destinations agree.

Gonarch's timer check now follows CanBecomeRagdoll, which retains its literal match at 0x103fcbb0. ChargeLookAhead adds the forward displacement to the origin with the operands reversed. VC12 uses 476 bytes instead of 514. The eight direct destinations and the referenced constants agree, though the body still differs from retail. This removes the last 48 aligned bytes. ChargeSteer stays at 0x103fd690.

### Procedure and reference checks

Of all 746 PDB procedures in the wider range, 737 match after masking and 304 match literally. The nine exceptions are Alien Grunt's RangeAttack and Spawn, Alien Grunt Melee's RunTask, Barnacle's PullEnemyTorwardsMouth, Bullsquid's HandleAnimEvent, InnateWeaponLOSCondition and Spawn, Gargantua's MeleeAttack and Gonarch's ChargeDamage.

The first 536 pairs cover 122,861 bytes and include 198 literal matches. Of 2,492 direct transfers, 2,455 reach identical addresses and 2,474 reach matching bodies. The 18 unmatched bodies account for six transfers to RemoveFlag, four each to CalculateMeleeDamageForce and PullEnemyTorwardsMouth, two to CalculateExplosiveDamageForce and one each to RangeAttack and CreateWeaponTracedBoneMergeEntity. Only the last of these has different destinations, 0x104836d0 versus retail 0x10483690. The next 85 pairs cover 5,755 bytes and include 63 literal matches. All 115 transfers reach matching bodies at identical addresses.

I checked the four resized methods separately. In the remaining 38,405 project procedures, all 6,191 changed direct transfer fields still reach the corresponding symbols. Ten changed absolute fields required a second check. Six point inside the same direction strings in CNavArea::Dump, three reference the corresponding local parser capability tables and one points 48 bytes into g_SIMD_ComponentMask. Their offsets and target bytes agree. No other instruction changes remained in those procedures.

### Losses and retained matches

In .text, 163,355 bytes start matching and 6,402 stop matching. The link gains 323 literal intervals and loses two. The identical 32-byte intervals for the Eli and Human Scientist factory Destroy methods move from 0x103b94f0 and 0x103b9510 to 0x103b9500 and 0x103b9520. Their survey destinations are 0x103b94b0 and 0x103b94d0. All 35 procedures that lose a masked match at an old address retain the same masked body after moving. None had a unique survey match at its old address.

The link gains 1,185 exact HIGHLOW fields and loses three. The table tracks the original instructions to their new sites.

| Old site | New site | Referent |
|---|---|---|
| 0x103aedff | 0x103aee0f | CAI_HazardousEnvironmentCombatUnitBase data map at 0x107ffbac |
| 0x103e1c31 | 0x103e1c91 | ACT_HEADCRAB_CRAWL_FROM_CANISTER_LEFT moves from 0x106ed744 to 0x106ed74c |
| 0x103e855e | 0x103e85be | Offset 1,552 in the Barnacle data description at target 0x10803730 |

All 176 IAT entries agree with retail. The 3,687 references retain their counts by import and gain 38 matching sites without a loss. All 5,456 startup pointers and masked initializer bodies match. All 4,169 exit bodies and the targets of all 4,248 direct transfers in them match after masking. The 932 trigger pairs retain 525 literal matches and 932 masked matches. All 2,337 direct destinations there agree with retail. The earlier aligned groups lose no masked procedure, literal map interval, exact HIGHLOW field or matching import reference.

### Reproduction

Copy the retained 7da64b39a inputs for raw .text SHA-256 `05807059f1dc90df62b5ab3cfd5a87a14c528b7b69d82dacc6aa3c2faea0335a` into a private directory. Keep the original libraries, server_bms.pch and stdafx.obj. The creator and 758 consumers share signature `0x1bff2443`. With the integration 12 FA Release flags, /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7, /Yucbase.h and /cgthreads1, compile ai_behavior_taunt.cpp, npc_alien_controller.cpp, npc_bullsquid.cpp, npc_gargantua.cpp and npc_gonarch.cpp in game/server/bms. Omit /MP. Link the same 796 inputs with /CGTHREADS:1.

Compare the 39,039 procedures from llvm-pdbutil dump --symbols with winmatch.pe_fields at their PDB lengths. Pair the retained survey by unique object basename, procedure name and size. Check adjacent map intervals and HIGHLOW fields independently. The guarded link reproduced the trial's .text, .data, .reloc and PDB procedure list. All 64 win9 and six win tests passed. I checked that omitting the Win32 branches leaves the previous source outside blank lines. I ran no full build or game and changed no survey, score or ledger.

## Win32 server bot and locomotion order at 7e04ef92f

All 434 unique pairs in the retained range [0x102f0780, 0x1030e0d0) now start at their retail addresses. They cover 116,868 bytes. All match after masking and 277 match literally. The preceding 151 pairs in [0x102ec5b0, 0x102ef950) also match after masking, including 120 literal matches in 10,135 bytes.

| Measure | 7e04ef92f | Private link |
|---|---:|---:|
| Raw .text differences | 1,773,899 | 1,476,342 |
| File differences | 3,665,107 | 3,214,298 |
| Literal map intervals | 13,265 | 14,783 |
| Exact HIGHLOW fields | 57,738 | 64,020 |
| Matching import references | 2,479 | 2,916 |

The raw .text SHA-256 is `66595a91a8f4b7bd089aa3ffe7a712e89258a712273242f4edc376350bf4af05`. All four sections retain their retail RVAs, raw sizes and file offsets. The .text and .data virtual sizes match retail at 6,039,544 and 9,996,360 bytes. The .rdata virtual size is 16 bytes smaller than retail and .reloc is 16 bytes larger.

### Where the 480 and 416 bytes came from

I rebuilt 12 unchanged sources before changing method order. Eleven reproduced all 1,001 normalized COFF functions. Compiling bms_bot_temp.cpp with the PCH reproduced 228 of 230 and omitted the vector constructor iterator and _hypot. The retained player objects use the newer player declarations outside the PCH. I kept that exception for bms_bot_temp.cpp and bms_player_shared.cpp. The link order stayed fixed.

* The [psychokinesis controller](../../../../game/server/bms/attackcomponent_psychokinesis.cpp) now uses a defaulted destructor. Its deleting destructor matches at 0x102d5dd0 and saves 16 aligned bytes. OnBeginState initializes the output pointers, subtracts the vertical offset from a copy of the mass center and normalizes the displacement directly. It grows from 1,677 to 1,782 bytes, adding 112 after alignment. Its instructions still differ. The net change is 96 bytes. I left the behavior tree's child reference counting alone.
* Thirteen [player methods](../../../../game/server/bms/bms_player_accessors.inl) now follow the first derived player vtable in bms_bot_temp.obj. All 13 match after masking. Ten occupy 288 bytes starting at 0x102dc000. Three occupy 64 bytes starting at 0x102dc2d0. Moving CNavArea::IsInCombat from bm_nav_area.obj to [the bot attack code](../../../../game/server/bms/ai_bot_attack.cpp) adds the last 32 bytes. Its 30-byte body matches at 0x102dcf20.
* [CBotMainAction](../../../../game/server/bms/ai_bot_main_action.inl) now compiles in ai_bot_behavior.obj. Its six methods match at 0x102e5830 through 0x102e5a40. Inline GetName definitions put TacticalMonitor at 0x102e5820, Attack at 0x102e74e0, ScenarioMonitor at 0x102e8420 and MainAction at 0x102e9380. All four bodies and strings agree with retail.
* [ResolveBotAICollisions](../../../../game/server/bms/GroundBotAILocomotion.cpp) uses a single return. The same checks guard the neighbor loop in the same order. VC12 accumulates into the caller's result and emits 684 bytes at 0x102efb30, down from 748. Retail uses 679 bytes. Saving 64 leaves the 416 bytes required by Run at 0x102f0920 and the rest of the group.

### Where the shift ends

The melee and zombie timers now share the existing GetSequenceTimeRemaining calculation on CBotAI. The 100-byte method matches at 0x102dd7f0. Both OnStart at 0x102e3bf0 and OnStartMeleeAttack at 0x1030e340 call that address in both images. Removing the duplicate at the end of the zombie object saves 112 aligned bytes.

SetSurvivalWaveIndex moves its 80-byte allocation to director_scenario_survival.obj. The 72-byte body matches at 0x10310810. The three [director interfaces](../../../../game/server/bms/coop/idirector.h) now use NO_VTABLE like IDirectorScenario. This removes the unused base vtable writes and three standalone deleting destructors. ParseSpawner returns null immediately after deleting a failed spawner. Together the scene, spawn object and spawner changes save 208 bytes. All 106 unique pairs in the original [0x1030e140, 0x10311660) match after masking and 59 match literally.

The remaining 96 bytes disappear before the prop code. The Doppler pitch calculation saves 48 aligned bytes. The track train uses the spawn flag directly, takes the minimum with the same tie behavior and reads back the networked speed. It adds 16. Evaluating the four round time inputs once with std::max saves 64. VC12 now uses x87 for the pitch ratio as retail does. The scale is an exact 100 in a double operand where retail uses a float. The switch from SSE can change rounding relative to the previous build.

Normalizing the independent forward direction first in ArePlayersInSpawnPointPVS adds 32 bytes until the old IsInCombat site. The shift is zero across the recent NPC group. Farther on, Gonarch normalizes the negated force in place, Ichthyosaur assigns the networked next attack time directly and MyThink normalizes its two local directions in place. The shockwave still normalizes twice. These methods add 48, 80 and 224 aligned bytes respectively. Moving the 13 player definitions out of bms_player_shared.obj removes those 352 bytes. These changes reproduce the allocation totals. The individual bodies still differ from retail.

### References and losses

All 1,079 direct transfers in the 434 pairs reach retail addresses. Of those, 1,073 reach matching bodies. The six exceptions are ApplyAccumulatedApproach, ResolveBotAICollisions, ResolveCollision, CBaseCombatCharacter::OnTakeDamage_Alive, CalculateExplosiveDamageForce and CalculateMeleeDamageForce. All 87 destinations in the preceding 151 pairs agree. IsIgnored and CalculateExplosiveDamageForce still differ.

I compared 38,387 same-name, same-size project procedures and the two original timers against the shared implementation. All 12,434 changed direct transfer fields still reach the corresponding symbols. Thirteen changed absolute fields needed a second check. Six point inside navigation direction strings, three reference local parser capability tables, three point inside the PLAYER_BASE string and one points 48 bytes into g_SIMD_ComponentMask. The offsets and bytes agree. No unexplained instruction changes remained. In the 17 resized procedures the direct target changes were four fewer GetState calls, three inlined Normalized calls and a StateChanged call in place of SetNextAttack.

In .text, 318,746 bytes start matching and 21,189 stop matching. The link gains 1,520 literal map intervals and loses two. Twelve procedures lose a masked match at their old address and retain their masked bodies after moving. Five had a unique survey match at the old address.

| Procedure | Old and retail address | New address | Lost literal interval |
|---|---|---|---:|
| Apache RPG factory Create | 0x1036b820 | 0x1036b840 | |
| Apache RPG factory Destroy | 0x1036b870 | 0x1036b890 | 32 bytes |
| CBlackMesaPlayer::GetLadderEntity | 0x104803a0 | 0x10480420 | |
| CBlackMesaPlayer::GetLadderMove | 0x104803d0 | 0x10480450 | 16 bytes |
| CBlackMesaPlayer::GetLadderSurface | 0x104803e0 | 0x10480460 | |

Both intervals retain their bytes at the new addresses. The link gains 6,322 exact HIGHLOW fields and loses 40. All 40 still reference the same addresses. The Gargantua flame and material countdown data maps account for five sites that move 48 bytes later. The Nihilanth data map accounts for 31 sites and SelectCombatSchedule_Phase3 for four references to 1.0f at 0x105d7644. Those 35 sites move 352 bytes later.

All 176 imports match retail. All 3,687 references retain their counts by import, with 437 new matching sites and no losses. All 5,456 startup pointers and masked bodies match. All 4,169 exit bodies match after masking and all 4,248 direct transfers reach matching bodies. The 932 trigger pairs retain 525 literal matches and all 2,337 direct destinations agree. All 720 recent NPC pairs still match after masking. Literal matches rise from 298 to 301.

### Reproduction

Start from a private copy of the retained link with raw .text SHA-256 `e182d731a59e15aff559d682675084a68ad78bd87f277636c8ef31fe4cc8c2d1`. Keep the original libraries, server_bms.pch and stdafx.obj. The creator and 758 consumers share signature `0x1bff2443`. Use the integration 12 FA Release flags with /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP. Use /Yucbase.h except for the two player sources identified above, which omit /Yu and /Fp.

Recompile these sources in game/server/bms unless otherwise indicated. The private link also retains the unchanged rebuild of behaviortreenode_cooldown.cpp.

* attackcomponent_psychokinesis.cpp, bms_bot_temp.cpp, bm_nav_area.cpp, BotAI.cpp, GroundBotAILocomotion.cpp and bot_zombie.cpp
* ai_bot_attack.cpp, ai_bot_attack_melee.cpp, ai_bot_behavior.cpp, ai_bot_scenario_monitor.cpp, ai_bot_seek_and_destroy.cpp and ai_bot_tactical_monitor.cpp
* coop/director_resource.cpp, coop/director_scenario_survival.cpp, coop/director_scene_elimination.cpp, coop/director_spawn_object.cpp and coop/director_spawners.cpp
* env_doppler_emitter.cpp, func_bm_tracktrain.cpp, mp_round_time.cpp, npc_gonarch.cpp, npc_ichthyosaur.cpp and npc_nihi_Ballz.cpp
* game/shared/bms/bm_mp_teamplay_gamerules.cpp and game/shared/bms/bms_player_shared.cpp

Link the same 796 inputs in order with /CGTHREADS:1. Run each Windows command separately through run-win. Read the 39,035 procedures with llvm-pdbutil dump --symbols. Pair the original survey by unique object basename, name and size. Check the final name and size at the retail address with winmatch.pe_fields, allowing for the changes in object ownership. Check the map intervals and HIGHLOW fields separately.

The guarded build reproduces the trial's .text, .data, .reloc and PDB procedure list. I checked the source with the Win32 branches disabled against the previous revision, ignoring comments and whitespace. All 64 win9 and six win tests passed. I ran no full build or game and changed no survey, score or ledger.

## Win32 server player and companion order at b52b75092

The three ladder methods are back at their retail addresses. GetLadderEntity at 0x104803a0 matches for 43 bytes after masking. GetLadderMove at 0x104803d0 matches all seven bytes literally. GetLadderSurface at 0x104803e0 matches for 90 bytes after masking. Both calls in GetLadderSurface reach the retail addresses and matching bodies of FuncLadder_GetSurfaceprops and CBasePlayer::GetLadderSurface.

### Object checks and link order

I started from a private copy of the previous link. The 796 server objects stayed in the same order. Recompiling ten unchanged sources reproduced all 3,328 COFF functions by name, bytes and relocation records after normalization. The checks covered npc_xort, npc_xortEB, bm_params_weapons, bms_pickup_controller, bms_player, bm_playeranimstate, bms_shared_utils, func_tank, bms_bot_temp and bms_player_shared. The last two used the non-PCH player flags. I kept the 13 player definitions in bms_bot_temp.obj. Neither a stale player object nor an extra copy of those methods explained the shift.

### The 128 bytes before the ladder

* The [Xontroller](../../../../game/server/bms/npc_xontroller.cpp) computes the scaled obstacle radius before adding the velocity step to the origin. OverrideMove grows from 754 to 784 bytes. This adds 16 aligned bytes and puts the Xort methods after the handle conversion at their retail addresses. OverrideMove itself still differs.
* [XortEB](../../../../game/server/bms/npc_xortEB.cpp) now calls FindFearNode from the input handler as it does in Activate. The two old bodies used the same criteria, radius and random hint lookup. Dropping the duplicate saves 192 aligned bytes. The 184-byte lookup matches at 0x10464bb0. The input handler at 0x10467130 calls that address in both images.
* [ValidateParams](../../../../game/shared/bms/bm_params_weapons.cpp) uses std::max with the lower bound first. It operates on the individual fields and keeps the original floating-point expression. It grows from 370 to 429 bytes, adding 48 after alignment. Its four direct calls match retail. The body still differs. The player code starts 128 bytes earlier.

A trial used DEG2RAD on half the angle. VC12 then stopped emitting the original scale constant at 0x107263ec. The resulting .rdata shift cost 2,824 exact HIGHLOW sites. I discarded that trial.

### The 96 bytes before navigation

The [gesture code](../../../../game/shared/bms/bm_playeranimstate.cpp) copies the current cycle before assigning the previous cycle. Both writes to the current cycle use a shared setter. The debug display reads the cycle, weight and sequence before the model lookup. ComputeGestureSequence saves 48 aligned bytes, DebugShowAnimStateForPlayer adds 16 and SetGestureCycle adds 96. The three bodies match after masking at 0x10481ce0 (334 bytes), 0x104824f0 (556 bytes) and 0x10483250 (92 bytes).

The [bone merge helpers](../../../../game/shared/bms/bms_shared_utils.inc) return early if the follow target is absent and use the existing IsPlayer check before the release cast. Each saves 16 aligned bytes. These changes bring the net reduction to 96 bytes.

[CFuncTank::NPC_Fire](../../../../game/server/hl2/func_tank.cpp) calls VectorNormalize directly. The same normalization now inlines. The body grows from 960 to 1,081 bytes and matches at 0x104b1050, including all seven direct destinations. This adds 128 aligned bytes. Calling the empty base hooks in [the first derived class](../../../../game/server/bms/func_50cal.cpp) makes VC12 emit OnStartControlled at 0x10321040 and OnStopControlled at 0x10321080. Both match literally. Their old allocations after OnControls disappear. The net change is zero at 0x104b1800. The earlier 32 bytes from the two hooks end in [CFuncTOW::UpdateOnRemove](../../../../game/server/bms/func_tow.cpp), which resolves the same handle once before removal.

### Verification and losses

| Measure | b52b75092 | Private link |
|---|---:|---:|
| Raw .text differences | 1,476,342 | 1,212,710 |
| File differences | 3,214,298 | 2,933,342 |
| Literal map intervals | 14,783 | 15,316 |
| Exact HIGHLOW fields in .text | 64,020 | 65,837 |
| Matching import references | 2,916 | 3,048 |

The raw .text SHA-256 is `2f84e2053a007562133cfbf0f3abf0c69d570e1bf7787404a833b7542f44c95e`. All section RVAs, raw sizes and file offsets still match retail. The .text and .data virtual sizes remain 6,039,544 and 9,996,360 bytes. The .rdata virtual size remains 16 bytes below retail. The .reloc virtual size falls by eight bytes to 933,940, eight above retail.

The table identifies each new group by its first and last procedure addresses in the baseline DLL. For the older bot and director groups I used the original 7e04ef92f pair lists to preserve the boundary methods and changes in object ownership. A matching target body can still sit at another address.

| Retained group | Masked at retail address | Literal | Direct transfers | Same target address | Matching target body |
|---|---:|---:|---:|---:|---:|
| Triggers | 932/932 | 525 | 2,337 | 2,337 | 2,329 |
| Earlier bots | 151/151 | 120 | 87 | 87 | 85 |
| Locomotion | 434/434 | 277 | 1,079 | 1,079 | 1,073 |
| Director | 106/106 | 59 | 205 | 203 | 203 |
| Earlier NPCs | 720/720 | 301 | 2,983 | 2,926 | 2,959 |
| Xort through FindFearNode, 0x1045bcd0 through 0x10464ba0 | 93/93 | 37 | 592 | 576 | 587 |
| FindHealNode through GetName, 0x10464d20 through 0x104703e0 | 181/181 | 84 | 617 | 594 | 613 |
| Player, 0x1047a5f0 through 0x10481ce0 | 121/121 | 49 | 387 | 381 | 384 |
| Animation, 0x104827c0 through 0x104832e0 | 15/15 | 9 | 29 | 29 | 29 |
| Companion and AI, 0x104920b0 through 0x104b1040 | 554/554 | 206 | 2,162 | 2,114 | 2,150 |
| Navigation, starting at 0x104b1800 | 569/569 | 231 | 2,417 | 2,416 | 2,409 |

The player pairs cover 24,751 bytes. Five of the six displaced destinations reach matching bodies of FindInitialObserverTarget and FirePlayerProxyOutput. GetCharacterModelData differs at 0x10475e60 versus 0x10475e70. CBasePlayer::Spawn and the CBlackMesaPlayer constructor differ at matching addresses.

The 554 pairs cover 121,307 bytes. All 48 displaced calls or jumps reach matching bodies. The 12 remaining target mismatches occur at retail addresses. They reach StopAiming and RemoveFlag three times each, CalculateMeleeDamageForce and StartControl twice each, and ShowCrosshair and Restore once each.

All 5,456 startup pointers and masked bodies match. All 4,169 exit bodies match after masking and all 4,248 direct transfers reach matching bodies. All 176 imports and the counts of all 3,687 references agree with the baseline. The link gains 132 matching import sites without losing any.

I checked 38,396 same-name, same-size project procedures and compared the removed fear lookup to the shared method. All 5,729 changed direct transfer fields reach the corresponding symbols. No instruction changes remained unexplained. Of the eight resized methods, only two change direct targets. NPC_Fire replaces the call to NormalizeInPlace with inline code. ComputeGestureSequence reaches GetChangeAccessor through SetGestureCycle for the clamp. All 21 direct transfers in the new helper and the two animation methods reach retail addresses and matching bodies.

In .text, 267,367 bytes start matching and 3,735 stop matching. The link gains 537 literal intervals and loses four. All four retain their 16 bytes at the new addresses. Of 22 masked matches lost at old addresses, all 22 retain their masked bodies after moving. Only IronSightsEnabled had a unique survey match at its old address.

| Lost literal interval | Old address | New address |
|---|---|---|
| CWeapon_357::IronSightsEnabled | 0x10485db0 | 0x10485d50 |
| CWeapon_357::SkipAnimations | 0x10485dc0 | 0x10485d60 |
| CWeaponAssassinGlock factory GetEntitySize | 0x10488570 | 0x10488510 |
| CWeaponAssassinGlock::YouForgotToImplementOrDeclareServerClass | 0x104886f0 | 0x10488690 |

The link gains 1,819 exact code HIGHLOW fields and loses two. The field at 0x10485ae2 moves to 0x10485a82 and still points at g_BlackMesaFireBullets at 0x110f9454. The field at 0x1049d36a moves to 0x1049d30a and still points at the CAI_ActBusyGoal data description at 0x10810d10.

Outside .text all 272,819 relocation sites stay fixed. The 2,844 changed pointers still reach the same PDB procedures or map symbols. There are 103 new exact pointer values and 20 losses. All 20 are vtable references to GetMinRestTime, which moves from 0x104907e0 to 0x10490780. The retail body at the old address loads an integer at offset 0x83c. GetMinRestTime loads a float at offset 0x844 in both builds. The two newly differing .data bytes are the low bytes of the InputDisableWeaponPickup and InputSetTargetDir pointers. Both still name the same functions. Both retail fields contain zero.

### Reproduction

Use the preceding private link with raw .text SHA-256 `66595a91a8f4b7bd089aa3ffe7a712e89258a712273242f4edc376350bf4af05`. Keep the libraries, original stdafx.obj and server_bms.pch. The creator and all 758 PCH consumers still use signature `0x1bff2443`. Keep the non-PCH player objects. Recompile the following eight sources with the integration 12 FA Release flags, /Yucbase.h, /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP.

* game/server/bms/func_50cal.cpp, func_tow.cpp, npc_xontroller.cpp and npc_xortEB.cpp
* game/server/hl2/func_tank.cpp
* game/shared/bms/bm_params_weapons.cpp, bm_playeranimstate.cpp and bms_shared_utils.cpp

Run each Windows command separately through run-win. Link with /CGTHREADS:1. Read the 39,035 procedures with llvm-pdbutil dump --symbols and use the preceding unique object, name and size survey procedure with winmatch.pe_fields. Compare map intervals, HIGHLOW fields and imported references independently. A second link used the original bms_player, bms_bot_temp and bms_player_shared objects after the unchanged rebuild checks. Only the eight listed objects differed from the baseline. Both links produced identical .text, .data, .reloc, map symbols and PDB procedure lists. The 22 differing .rdata bytes were in timestamps and the PDB identifier.

The source comparison with the Win32 server branches disabled found no changes after dropping comments and whitespace. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no maps, scores or ledgers.

### Combined link with the multiplayer loader

The preceding trial started before the [shared DMX fix](linux-scout-server-relocations.md#shared-multiplayer-settings). I linked the eight objects above with the corrected `bm_params_manager.obj` from `eaf64decf`. The other 787 project objects agreed byte for byte across the two input directories. Both comparisons below keep the multiplayer fix.

| Measure | Before ladder changes | Combined |
|---|---:|---:|
| Raw .text differences | 1,479,300 | 1,215,658 |
| File differences | 3,302,118 | 3,021,714 |
| Literal map intervals | 14,392 | 14,924 |
| Exact HIGHLOW fields in .text | 61,200 | 63,020 |

All four lost intervals retained their bytes 96 bytes earlier. Both lost HIGHLOW operands still point to the same targets. All 5,456 startup pointers, their masked bodies, 4,169 masked exit bodies and 176 import slots match retail. The player and companion groups retain 121 and 554 masked matches. Their literal counts are 48 and 206. The three ladder helpers remain at the addresses listed above.

Compared with the isolated ladder link, the combined build has all 39,035 PDB procedures at the same addresses with unchanged names, owners and lengths. All 6,543 changed code bytes fall inside relocation fields. The suffix table at `0x1080c76c` contains a null pointer and the address of `_multiplayer`. The virtual sizes of .text, .rdata and .data now match retail. The .reloc section is 16 bytes larger.

The combined raw .text SHA-256 is `cef43e026d1da938c26561dfa9190a1a273caa49b16f31ff84317ac5556e9de1`. This was an incremental link with the same precompiled header and libraries. I did not run the game.

## Win32 server item and AI offsets at 13479a137

All 266 item and entity pairs that ran 32 bytes late and all 152 AI pairs that ran 176 bytes late now match at their retail addresses after masking. The same link aligns another 123 pairs in the pickup and prop code and 57 in the AI code. The 598 newly aligned pairs cover 76,011 bytes. No previously aligned unique pair dropped out.

| Measure | Combined control | Private link |
|---|---:|---:|
| Raw .text differences | 1,215,658 | 1,138,868 |
| File differences | 3,021,714 | 2,925,698 |
| Literal map intervals | 14,924 | 15,226 |
| Exact HIGHLOW fields in .text | 63,020 | 63,519 |
| Matching import references | 3,048 | 3,096 |

The raw .text SHA-256 is `12a95a0ccf5476561828cef8f093c3fd4188a77b42f9f89a33d1f0a5e66628f0`. All section RVAs, raw sizes and file offsets match retail. The .text, .rdata and .data virtual sizes still match. The .reloc virtual size fell by eight bytes to 933,940, eight above retail.

### Where the offsets change

The [factory](../../../../game/server/bms/func_tow.cpp) now calls the existing _CreateEntityTemplate specialization at 0x10323800. The helper and its retail counterpart call the same allocator and constructor. Keeping it out of line adds 32 aligned bytes. UpdateOnRemove makes a qualified call to OnStopControlled for the same cleanup before calling its base. This saves 64 aligned bytes. The Win32 implementation of OnStopControlled removes the dot and clears its handle.

[Touch](../../../../game/server/bms/item_tow_missile.cpp) leaves the loop after the first accepted input. Both paths now destroy the local vector at the same point. Only the unhandled path calls the base method. VC12 emits one copy of the cleanup code and saves another 48 aligned bytes. The 258-byte body starts at the retail address 0x1032b840. Retail calls the vector destructor on one path and inlines it on the other.

[MarionettistThink](../../../../game/server/bms/misc_marionettist.cpp) handles an invalid key separately from a stale handle and normalizes a copy of the difference vector. Both failure paths still remove the entry and continue. The body grows from 1,594 to 1,673 bytes. Its 13 direct transfers reach the same addresses in the same order as retail, including the three calls to Unlink. The offset returns to zero before RotateLeft at 0x103330b0.

VC12 now emits nine [base class methods](../../../../game/server/bms/ai_basesentry.h) with the first derived class in npc_sentry_ceiling.obj. This moves 144 aligned bytes past the AI group. Eight methods now start 16 bytes late and ShootSound starts 64 bytes early. Eight bodies have the same literal bytes as their survey counterparts. GetMotorSpeed loads 1250.0f in both images.

The [fear behavior](../../../../game/server/bms/ai_behavior_fear.h) inherits two empty virtual methods. This removes another 32 aligned bytes. The vtable slots at 0x106c9620 and 0x106c9644 point to CAI_BehaviorBase::EndScheduleSelection at 0x100828e0 and Precache at 0x10085d50. The corresponding retail slots 72 bytes later use those same addresses. Precache remains public. The Taunt getter now matches after masking at 0x103a7940.

[ComputeLinearVelocity](../../../../game/server/bms/npc_alien_controller.cpp) negates a normalized copy of the push vector. The body grows from 866 to 909 bytes and keeps its direct destinations. This restores the remaining 32 aligned bytes before the earlier NPC matches. Both uses of Vector::Normalized call VectorNormalize on a copy.

### Reference checks

The first column gives the first and last procedure starts in the combined control. Each row counts only unique survey pairs with the indicated displacement. The target body check allows a matching callee at another address.

| Control range | Bytes late | Masked at retail address | Literal | Direct transfers | Same address | Matching target body |
|---|---:|---:|---:|---:|---:|---:|
| 0x10325530 through 0x1032b750 | 32 | 266/266 | 149 | 458 | 457 | 456 |
| 0x1032b9a0 through 0x103319f0 | 80 | 123/123 | 61 | 303 | 296 | 285 |
| 0x103a5e60 through 0x103adb20 | 176 | 152/152 | 50 | 523 | 522 | 521 |
| 0x103adc30 through 0x103af610 | 176 | 57/57 | 32 | 66 | 63 | 66 |

The first row has two differing target bodies, RemoveFlag and EquipLongJump. Only EquipLongJump also differs in address. The third row has two differing bodies at retail addresses, RemoveFlag and PhysicsPush. Its one displaced call reaches a matching SetStartAttachment. In the second row, 15 of the 18 differing bodies are calls to GetWeaponInfo. The others reach GetBoneMergePosition, InitRagdoll and Insert.

All 5,456 startup pointers and masked bodies match. All 4,169 masked exit bodies match and their 4,248 direct transfers reach matching bodies. All 176 imports match. The counts of the 3,687 references by import are unchanged. The link gains 48 matching import sites and loses none.

The previous pair lists retain all 932 trigger, 151 bot, 434 locomotion, 106 director, 720 NPC, 93 Xort, 181 subsequent NPC, 121 player, 15 animation, 554 companion and 569 navigation matches. All three ladder methods remain at their retail addresses. The link keeps the null pointer and the address of `_multiplayer` at 0x1080c76c.

### Losses and remaining differences

In .text, 83,259 bytes start matching and 6,469 stop matching. The link gains 303 literal intervals and loses one. GetItemID moves from 0x1032cf70 to 0x1032cf20 with all 16 bytes intact. The link gains 500 exact HIGHLOW fields and loses one. The TranslateSchedule operand at 0x103b8345 moves to 0x103b8295 and still points to 0x1061d02c. All 34 procedures that lost a masked match at their old addresses retain their masked bodies. None had a unique survey match at its old address.

Across 38,398 same-name, same-size project procedures, all 4,966 changed direct transfer fields still reach the corresponding symbols. The comparison found no unexplained instruction changes. Of the five resized methods, Create and UpdateOnRemove match after masking at their respective retail counterparts, 0x10323950 and 0x10324250. They still start 16 and 96 bytes early. The factory helper, Touch, MarionettistThink and ComputeLinearVelocity still differ after masking.

Outside .text, moving the 1250.0f constant from 0x106c6c0c to 0x106de558 shifts 773 relocation sites four bytes earlier and 647 four bytes later. I compared all 272,818 fields in order. Of the 2,307 changed values, 2,269 still reach the corresponding PDB procedures and 36 still reach the corresponding map symbols. The other two are the inherited fear methods.

The vtable slots at 0x106e313c and 0x106e3c04 lose exact values for BackBridge_OnCalcBaseMove. The preceding slots gain exact values for BackBridge_GetFlinchActivity. Neither pair of values identifies matching retail bodies. In .data the low bytes of the DisableCanisterDrops and InputRemoveRoundTime pointers stop matching. Both still name the same procedures.

### Reproduction

I relinked the combined control and reproduced its raw .text SHA-256 `cef43e026d1da938c26561dfa9190a1a273caa49b16f31ff84317ac5556e9de1`. I kept the corrected bm_params_manager.obj, all 796 object positions, ftol3.obj, the libraries, stdafx.obj and server_bms.pch. The PCH creator and all 758 consumers use signature `0x1bff2443`.

Recompile these nine sources in game/server/bms with the integration 12 FA Release flags, /Yucbase.h, /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP.

* func_tow.cpp, item_tow_missile.cpp and misc_marionettist.cpp
* ai_basesentry.cpp, npc_sentry_ceiling.cpp and npc_sentry_ground.cpp
* ai_behavior_fear.cpp, npc_human_scientist.cpp and npc_alien_controller.cpp

Run each Windows command separately through run-win. Link with /CGTHREADS:1. Read the 39,034 procedures with llvm-pdbutil dump --symbols. Pair the control with the existing survey by unique object basename, name and size. Compare the new name and size at the retail address and check the body with winmatch.pe_fields. Check map intervals, HIGHLOW fields and imports separately.

Recompiling the same nine sources from 13479a137 reproduced all 2,546 normalized COFF functions and relocation records. Disabling BMS_WIN32_SERVER left the original code in all eight changed source and header files. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no survey, score, map or ledger.

## Win32 server offsets between the Xen props and ragdolls at 2336db85b

All 126 pairs that ran 144 bytes late, 103 that ran 80 bytes early and 196 that ran 80 bytes late now match at their retail addresses after masking. The same link aligns 327 more pairs in this part of .text. The 752 pairs cover 104,737 bytes. All 21,702 unique pairs that matched at their retail addresses in the control still match, including the previous 598.

| Measure | Control | Private link |
|---|---:|---:|
| Raw .text differences | 1,138,868 | 1,027,711 |
| File differences | 2,925,698 | 2,727,685 |
| Literal map intervals | 15,226 | 15,682 |
| Exact HIGHLOW fields in .text | 63,519 | 64,430 |
| Matching import references | 3,096 | 3,192 |

The raw .text SHA-256 is `706925bf44fac45e5f259010a0045a17d978be492df42634fc87135b4db65960`. All section RVAs, raw sizes and file offsets match retail. The .text, .rdata and .data virtual sizes match. The .reloc virtual size fell from 933,940 to 933,916 bytes, 16 below retail.

### Source changes

[Think](../../../../game/server/bms/prop_xen_barrel.cpp) checks the barrel state before calling SetState. The existing explosion case performs the same sequence change, cycle reset and sequence reset as GoToExplode. VC12 drops the separate helper and saves 80 aligned bytes.

The [grunt pod](../../../../game/server/bms/prop_xen_grunt_pod.cpp) checks the search result at the bottom of the loop. A null result skips the physics work and ends the search. The outer loop walks the same span of names as the original range loop. The two methods save 64 more aligned bytes. Both now match after masking at 0x103490c0 and 0x103494b0. All 13 direct transfers land at the retail addresses.

[FireWeaponBullet](../../../../game/shared/bms/te_bullet.cpp) uses the trace loop already in the caller and passes the local copy of the starting position to the water trace. The server still calls FinishBulletShot after the loop, including both early exits. VC12 replaces the 1,362-byte caller and the 481-byte ProcessTraceList with one 2,098-byte body. This adds 240 aligned bytes. A trial that inlined GetMaterialParameters moved the 0.65f constant out of npc_osprey.obj and lost seven literal intervals. The final link keeps that helper out of line.

[DecayPunchAngle](../../../../game/shared/bms/bms_gamemovement.cpp) passes the three scaled components to Init. Both Init and the original multiply assignment call Set once on the networked angle. DidAirBoostJump returns early on the three failed checks and uses m_vecForward directly. The first method grows by 16 aligned bytes and the second shrinks by 32.

[ArePlayersInSpawnPointPVS](../../../../game/shared/bms/bm_mp_gamerules.cpp) normalizes a copy of the forward vector, adding 16 aligned bytes. SetupPreservedEntList uses a signed index and reads each name once. Its 248 bytes now match after masking at 0x1035f250. All seven direct calls reach the retail addresses. The list starts at 0x107fb468, 16 bytes before the retail list. All 50 names and the empty terminator agree in order. The signed loop preserves the control addresses of the strings and send tables. The method saves 176 aligned bytes.

[PruneGibList](../../../../game/shared/bms/bms_gib_manager_shared.cpp) indexes the list array directly. Its 280-byte body starts at 0x10364d00 and differs after masking only in the order of the base and index registers for a load at 0x10364ddb. The method adds 16 aligned bytes. VC12 emits the existing CUtlVector cleanup for the [ragdoll manager](../../../../game/shared/bms/bms_ragdoll_manager.cpp) out of line. Its 51 bytes occupy 64 aligned bytes. UpdateList still starts at 0x103687f0.

### Survey and target checks

The ranges give procedure starts in the control. The offset is the control address minus the retail address. A target body can match at a different address.

| Control range | Offset in bytes | Masked at retail address | Literal | Direct transfers | Same address | Matching target body |
|---|---:|---:|---:|---:|---:|---:|
| 0x10347670 through 0x103490f0 | +80 | 39/39 | 24 | 114 | 114 | 114 |
| 0x103492e0 through 0x10349480 | +128 | 3/3 | 0 | 11 | 11 | 9 |
| 0x10349620 through 0x1034eb00 | +144 | 126/126 | 62 | 429 | 428 | 428 |
| 0x10351440 through 0x10355f60 | -96 | 124/124 | 57 | 275 | 275 | 272 |
| 0x103566a0 through 0x1035c070 | -80 | 103/103 | 60 | 278 | 278 | 278 |
| 0x1035c3d0 through 0x1035f1d0 | -96 | 97/97 | 66 | 138 | 138 | 138 |
| 0x1035f3a0 through 0x10364cd0 | +80 | 196/196 | 115 | 308 | 308 | 306 |
| 0x10364e60 through 0x10368220 | +64 | 64/64 | 46 | 207 | 207 | 206 |

Of 1,760 direct transfers, only one differs in address. It reaches a matching CUtlRBTree::RemoveAll at 0x10350e10 instead of 0x1034fde0. Five calls to RemoveFlag reach a different body at the retail address. The four other differing bodies are ShouldPenetrate, CalculateMeleeDamageForce, StartAutoMapLoading and LoadStatsFromDisk.

The prior item, pickup and AI lists retain all 266, 123, 152 and 57 matches. The earlier lists retain all 932 trigger, 151 bot, 434 locomotion, 106 director, 720 NPC, 93 Xort, 181 subsequent NPC, 121 player, 15 animation, 554 companion and 569 navigation matches. The three ladder methods still match at their retail addresses.

All 5,456 startup pointers and masked bodies match. All 4,169 exit bodies match after masking. Their 4,248 direct transfers reach matching bodies, 4,242 at the same address. All 176 imports match. The 3,687 references retain their counts by import and gain 96 matching sites without losing any. The DMX suffix table at 0x1080c76c still holds zero followed by the address of `_multiplayer`.

### Losses and remaining differences

In .text, 111,775 bytes start matching and 618 stop matching. The link adds 456 literal intervals without losing any. It gains 912 exact HIGHLOW fields and loses one. The `DataMapInit<CTriggerLift>` operand moves from 0x10353d66 to 0x10353dc6 and still points to 0x108bdffc. Fourteen procedures lose a masked match at their former addresses. Each retains its masked body at its unique survey address.

Across 38,392 project procedures with unchanged names and lengths, all 1,883 changed direct transfer fields reach the corresponding symbols. The audit found no unexplained instruction changes or absolute references. The two grunt pod methods and SetupPreservedEntList match after masking. The survey totals exclude these three resized methods. The other seven resized bodies still differ. The compiler inlines the tree destructor into FireWeaponBullet, which now calls RemoveAll and free directly. UpdateList calls Purge at 0x10368590, which calls free.

Outside .text all 272,818 HIGHLOW sites stay in place. Of 806 changed values, 794 still reach the corresponding PDB procedures and 12 reach the corresponding map symbols. No exact pointer value drops out. Individual pointer bytes in .rdata gain 45 matches and lose 40. The .data difference count stays fixed.

### Reproduction

I relinked the control and reproduced its .text SHA-256 `12a95a0ccf5476561828cef8f093c3fd4188a77b42f9f89a33d1f0a5e66628f0`. Recompiling the seven original sources at 2336db85b reproduced all 1,276 normalized COFF functions and their relocation records.

Keep the 796 object positions, ftol3.obj, libraries, corrected bm_params_manager.obj and server_bms.pch. The PCH creator and all 758 consumers use signature 0x1bff2443. Compile these files with the integration 12 FA Release flags, /Yucbase.h, /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Z7 and /cgthreads1 without /MP.

* In game/server/bms compile prop_xen_barrel.cpp and prop_xen_grunt_pod.cpp.
* In game/shared/bms compile te_bullet.cpp, bms_gamemovement.cpp, bm_mp_gamerules.cpp, bms_gib_manager_shared.cpp and bms_ragdoll_manager.cpp.

Run each Windows command separately through run-win. Link with /CGTHREADS:1. Read the 39,033 procedures with llvm-pdbutil dump --symbols. Pair the control with unique exact survey rows by object basename, name and size. Verify the new name, size and masked body at each retail address with winmatch.pe_fields. Check the direct targets, literal map intervals, relocations and imports separately.

With BMS_WIN32_SERVER disabled, the client and server branches retain the original source statements in all seven files. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no survey, score, map or ledger.

## Win32 server navigation and Xen offsets at 2dd4975d9

The incremental link puts 543 more unique survey pairs at their retail addresses. It retains all 22,454 previous pairs, including the 752 from the preceding pass. The 52 Gonarch, 36 Nihilanth, 64 Xen grunt and 107 navigation pairs all match after masking.

| Measure | 2dd4975d9 | New link |
|---|---:|---:|
| Raw .text differences | 1,027,711 | 882,885 |
| File differences | 2,727,685 | 2,648,504 |
| Literal map intervals | 15,682 | 15,995 |
| Exact .text HIGHLOW fields | 64,430 | 65,389 |
| Exact import reference sites | 3,192 | 3,299 |
| Unique masked pairs at retail addresses | 22,454 | 22,997 |

The raw .text SHA-256 is `5e58f600b59d384fdf7f0c384c4349ba653e2614d1601b119fb20e95bf5fbed4`. All four sections match retail in RVA, file offset, raw size and virtual size. The .reloc virtual size grew by 16 bytes to 933,932. The DMX suffix table at 0x1080c76c still holds zero followed by the address of `_multiplayer`.

### Where the offsets change

[SuppressSound](../../../../game/shared/bms/bm_killstreak_announcer.cpp) returns the result of the announcement range check as soon as the time limit applies. VC12 emits a single unsigned comparison for each range and saves 16 aligned bytes. In [bm_nav_area](../../../../game/server/bms/bm_nav_area.cpp), the local attribute clearer sorts after the toggler as CGameAttributeUnsetter. The two ForAllSelectedAreas instantiations start at 0x1037db60 and 0x1037dc20. [ToggleFollow](../../../../game/server/bms/ai_basecolleague.cpp) shares the stop-following response after the same short-circuit speech checks. It adds 16 bytes and Use retains its address.

The [behavior tree loader](../../../../game/server/bms/ai_behaviortreehost.h) now sorts after LoadMainBehaviorTreeScript as LoadTreeFromFile. VC12 moves 112 aligned bytes in each of the HECU, Xen grunt and Xontroller objects. The factory names and the strings in the saved trees stay the same.

[Gonarch](../../../../game/server/bms/npc_gonarch.cpp) computes the full forward displacement before adding the origin. ChargeLookAhead adds 32 aligned bytes. GatherConditions normalizes the cliff offset in place and the horizontal distance vector on a copy. It adds 96 more bytes. The [beam](../../../../game/server/bms/npc_nihi_animbeam.cpp) requests just the forward vector from AngleVectors. The right and up vectors had no readers. MyThink saves 384 aligned bytes.

[Nihilanth](../../../../game/server/bms/npc_nihilanth.cpp) normalizes both predicted directions in place in LaunchMortars. Both searches for teleport destinations normalize a copy of the displacement after measuring its length. These methods add 208, 48 and 64 aligned bytes. [GatherAvoidanceConditions](../../../../game/server/bms/npc_xen_grunt.cpp) normalizes a copy of the horizontal forward vector and adds the last 48 bytes before the Xen grunt loader.

[Xentacle](../../../../game/server/bms/npc_xentacle.cpp) tests the combined combat and player sound mask once. IsSoundType returns true when any supplied bit matches. UpdateIdealPosition normalizes and scales the local displacement in place. These two methods save 16 aligned bytes in total. [Xontroller](../../../../game/server/bms/npc_xontroller.cpp) adds the angular impulse to a copy of the local angular velocity. The visibility check uses the normalized direction directly in the forward trace and offsets the local end point for the return trace. The avoidance notification normalizes the difference in place.

The first Xontroller link left 55 previously aligned procedures 32 bytes early. In the final link ExecuteAvoidanceInDirection adds 16 aligned bytes, the visibility check saves 80 and NotifyAboutTelekinesisObject saves 32. This restores all 55 addresses and the original position of GatherConditions.

### Retail addresses and direct targets

The offset is the control address minus the retail address. The 543 procedures span 123,260 bytes. Of their 2,514 direct transfers, 2,423 use the retail destination address and 2,487 reach a matching masked body.

| Control range | Offset in bytes | Masked at retail address | Literal | Direct transfers | Same address | Matching target body |
|---|---:|---:|---:|---:|---:|---:|
| 0x1037dbe0 | +128 | 1 | 0 | 3 | 3 | 3 |
| 0x1037dca0 through 0x103825a0 | +16 | 107 | 58 | 268 | 267 | 268 |
| 0x103af620 through 0x103af8b0 | +112 | 14 | 8 | 14 | 13 | 14 |
| 0x103fd690 through 0x103fef30 | -32 | 12 | 4 | 90 | 90 | 90 |
| 0x104003c0 through 0x104056f0 | -128 | 52 | 19 | 588 | 565 | 583 |
| 0x10407e50 through 0x1040b7a0 | -128 | 17 | 9 | 166 | 159 | 166 |
| 0x1042a340 | +256 | 1 | 0 | 2 | 2 | 2 |
| 0x1042d2a0 through 0x10430d60 | +256 | 36 | 16 | 404 | 372 | 387 |
| 0x1043f150 through 0x10445f70 | -64 | 150 | 63 | 448 | 437 | 448 |
| 0x10446030 through 0x10446260 | +48 | 13 | 8 | 12 | 12 | 12 |
| 0x10447770 through 0x1044db00 | -112 | 64 | 24 | 220 | 218 | 215 |
| 0x1044e0e0 through 0x10454040 | -96 | 63 | 37 | 279 | 268 | 279 |
| 0x104541a0 through 0x10454430 | +16 | 11 | 6 | 16 | 14 | 16 |
| 0x10457080 through 0x104572c0 | -32 | 2 | 0 | 4 | 3 | 4 |

Five transfers in the first Gonarch group reach differing bodies in LaunchBallSpit, LaunchBallSpitWave, LaunchMortar, ChargeDamage and CalculateExplosiveDamageForce. The five survey pairs between LoadedSchedules and OnRestore remain 16 bytes late.

The Nihilanth group has 11 calls to LaunchEnergyBall and two to CPropNihilanthShield::MahThink with differing bodies. LaunchMortars, LaunchSummon, SetupStateData and OnPhaseEnd account for one each. RemoveExpiredTimes matches after masking at 0x104372f0 against retail 0x1043f0e0.

The Xen grunt group has two calls to LocalNavigatorCheckForObstacles and one each to RemoveFlag, SetChildNode and GatherAvoidanceConditions with differing bodies. The Xen grunt and Xontroller LoadTreeFromFile helpers match after masking at 0x10447770 and 0x10457030. Both still call SetChildNode at 0x102d9450 where retail calls 0x102d9420.

LoadMainBehaviorTreeScript matches at 0x104476f0 and 0x10456fb0 for the same two hosts. The HECU loader and helper remain 96 bytes early at 0x103b06b0 and 0x103b0730. SuppressSound matches at 0x1037dad0. The other 13 resized procedures still differ.

All 5,456 startup pointers and masked bodies match. All 4,169 exit bodies match after masking. Their 4,248 direct transfers reach matching bodies, 4,242 at the same address. All 176 imports match, and the 3,687 references retain their counts by import. The item, pickup and AI groups retain all 266, 123, 152 and 57 matches. All three ladder methods still match.

### Losses and target checks

In .text, 153,151 bytes start matching and 8,325 stop matching. The link adds 313 literal map intervals without losing any. Twenty-one procedures lose a masked match at their old address. All retain their masked bodies at the new address. None had a unique survey match at the old address.

The link gains 976 exact .text HIGHLOW fields and loses 17. Ten fields in CalculateRandomPointsInSphereFractal16 and CalculateRandomPointsInSphereFractal3 move forward 128 bytes. Four string references in the CNihiBallz vector data operations move back 256 bytes. The Nihilanth pylon data description reference moves forward 64 bytes. In GatherAvoidanceConditions, RandomFloat and the 0.5 constant move from 0x10446702 and 0x10446708 to 0x104466ff and 0x10446705. All 17 still point to the same values. Import references gain 113 matching sites and lose six, five fractal calls and the grunt RandomFloat call. Each procedure retains its import sequence.

Across 38,389 project procedures of unchanged length, all 5,898 changed direct transfer fields reach the corresponding symbols. The audit found no unexplained instruction or absolute operand changes. In the resized methods, three calls to Vector::Normalized become inline normalizations and one inline normalization becomes a call. Both vector forms use VectorNormalize. In Xentacle StartTask the sound branches share one EvaluateNoisePosition call. VC12 inlines one handle lookup and one GetAbsOrigin call, with a direct call to CalcAbsolutePosition.

All 272,818 HIGHLOW sites outside .text remain in place. Of 942 changed values, 927 reach the corresponding PDB procedures and 15 reach the corresponding map symbols. Four vtable pointers lose an exact match. They still select OnTakeDamage_Alive at slot 0x106f7478, OnEditCreateNotify at 0x10740e98, SaveCustomData at 0x10744c50 and LoadCustomData at 0x10744c54.

The .rdata section gains 33 matching bytes and loses 65. The .data difference count stays at 186,557. The .reloc section gains 3,776 matching bytes and loses 69,389. Its 65,613 additional differences account for most of the gap between the .text improvement of 144,826 bytes and the file improvement of 79,181.

Only 98 of the 2,042 relocation blocks changed contents between the two builds. Another 932 blocks moved forward 16 bytes with their contents intact. To measure the effect of that shift, pair blocks by page RVA, compare each block including its header and count any unmatched tail bytes. Against retail this gives 160,958 differing bytes in the control and 152,784 in the new link. The number of HIGHLOW sites at retail addresses rose from 400,628 to 405,834 across the DLL. These counts check locations only. The raw file comparison still counts every differing byte at its original offset.

### Reproduction

Start with the 2dd4975d9 incremental link. Keep the same 796 object positions, corrected bm_params_manager.obj, ftol3.obj, libraries, stdafx.obj and server_bms.pch. The PCH creator and all 758 consumers use signature 0x1bff2443.

Use the integration 12 FA Release compiler flags with /DBMS_WIN32_SERVER, /DSERVER_USES_VGUI, /Yucbase.h, /Z7 and /cgthreads1 without /MP. Run each Windows command through run-win in a private Wine prefix. Recompile the following sources.

* In game/shared/bms compile bm_killstreak_announcer.cpp.
* In game/server/bms compile bm_nav_area.cpp, ai_basecolleague.cpp, npc_hecu_marine.cpp, npc_gonarch.cpp, npc_nihi_animbeam.cpp, npc_nihilanth.cpp, npc_xen_grunt.cpp, npc_xentacle.cpp and npc_xontroller.cpp.

Link with /CGTHREADS:1. Extract the 39,033 procedures with llvm-pdbutil dump --symbols. Join each control procedure to a unique exact survey row by object basename, name and length. Check the new procedure at the reported retail address with winmatch.pe_fields. Compare all direct transfers, map intervals, HIGHLOW fields and imports separately. The survey counts exclude the renamed methods.

Disabling BMS_WIN32_SERVER preserves the original client and server statements in all ten changed files. All 64 win9 tests and six win tests passed. I ran no full build or game and changed no surveys, maps, scores or ledgers.

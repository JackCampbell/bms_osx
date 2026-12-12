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

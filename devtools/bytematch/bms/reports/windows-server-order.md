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

The following uses the current builder to compute the two orders from the same list of logged object arguments. It restores sessionmanager.cpp's former fallback sort position for the baseline.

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

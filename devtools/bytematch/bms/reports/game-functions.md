# Black Mesa runtime function matches

Retail build 26713286, Win32 and Linux Scout i386. This snapshot uses retained builds from several revisions. It measures functions from the rebuilt projects. It cannot count retail functions missing from those projects.

| Platform | Matched / named | Match rate | Named bytes in matching functions | Unnamed | Matched / all observed |
|---|---:|---:|---:|---:|---:|
| Windows | 71,864 / 72,687 | 98.87% | 95.36% | 19,209 | 78.20% |
| Linux | 88,355 / 89,107 | 99.16% | 93.85% | 1,684 | 97.32% |

[Per-module counts](game-functions.tsv) include a core subtotal for engine, client and the game server. The runtime total includes that subtotal once. Windows has 823 named differences, including 239 target conflicts. Linux has 752 named differences. The server and client account for 659 of those differences on Windows and 612 on Linux.

## Scope and limits

The playable build plans select the game and Source runtime, including single-player and listen-server code. They exclude Hammer, asset compilers, test programs, dedicated server variants and administration tools. Linux uses the module's own objects. Windows uses the project source basenames from VPC, build overrides and the BlackMesaUI source list. This drops 29,049 Windows records, including linked copies of shared Source libraries and third-party archives. Neither total scores static libraries separately. Inlined code remains part of its caller.

Each platform's matcher compares the rebuilt function with its named retail counterpart after masking relocations and address fields. A known target conflict fails the match. Linux also checks literals. Some targets have no retail name and remain undecided. An identical pattern elsewhere earns no credit. Linux counts symbol aliases and Windows counts PDB procedures. The percentages describe each platform's sample and do not prove behavioral equivalence.

The named rate excludes unnamed rows. The last column counts all observed rows in its denominator, including unnamed ones. The byte rate weights each named row by its entire rebuilt function size. A single differing instruction can remove a large function from that numerator.

* Windows has named results for 26 of 31 projects. SourceVR, Speex and Video Services have unnamed rows only. GameUI2 and SoundSystem lack retained per-function results for this filter.
* Linux has named results for 29 of 30 projects. Video Services lacks a retail name map.

## Inputs and reproduction

The Windows inputs use the engine from f83dffde1, client from 594bc313a, server from 606eb00d3, BlackMesaUI from 77a2d3fa9 and the retained Vorbis decoder build. Remaining Windows inputs use integration 12, except the three unmapped modules from integration 9. Linux uses the linux29 fresh objects and debug companions from 2512b1e5f, with the server from d092adb26. The Linux run used the default name maps, target and literal checks, and disabled the optional pattern search.

For new measurements, start with the built Windows projects and the Linux build variant. Use fresh result directories to avoid reusing results for missing projects. Run from the source root with the platform matcher dependencies installed.

```sh
D=devtools/bytematch/bms
python3 "$D/win9/measure9.py" --game-only --out "$WIN_RESULTS"
NO_BUILD=1 JOBS=1 "$D/linux/tree_report.sh" "$VARIANT" --game-only
python3 "$D/game_functions.py" --windows "$WIN_RESULTS" --linux "${OUT:-obj_bms}/$VARIANT/res"
```

Either platform can run alone. The scorer reads individual JSON files and ignores files outside the playable project lists. A dash marks missing data or a percentage without a denominator. Historical full-build reports remain separate.

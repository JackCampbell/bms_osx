# bms-client lane tools

Target: `bms/bin/client.so` of build 26713286 (stripped, no `_srv` twin). Names come from the
symbols lane's `symbols/out/26713286/client.lnx.map` (confidence per name).

| script | use |
|---|---|
| `snapbuild.sh <variant> [makefile] [-- obj.o ...]` | build `game/client` from an APFS clone (edits can continue); `PATCHES=` applies request patches to the clone only; `-std=gnu++11` (`STD=`) and per-object `-include cbase.h` (`PCH=1`, `pch_targets.py`) as in COMMON's build flow; with `-- obj.o ...` only those objects are (re)built |
| `fnmatch_client.py --retail-map client.lnx.map <client.so> <objdir>` | relocation-masked matching (copy of `linux/fnmatch_named.py`): exact counts overall and per confidence tier, plus name-independent hits and where they land |
| `client_tus.py --out tus.json --tsv tus.tsv <objdir>` | retail TU skeleton: `.init_array` entries 1..748 (link order) aligned with the objects' static initializers by string/datatable fingerprints, then by instruction shape |
| `gen_client_vpc.py [--stubs]` | writes `game/client/client_bms.vpc` from the TU map (SDK files retail contains, Crowbar stubs `bms/init_<index>_<item>.cpp`) |
| `vtalign.py <class> <objdir>` | aligns a retail vtable (layouts lane extraction) with ours by slot code; shows inserted, removed and changed slots |
| `fieldcmp.py <class>` | retail RecvTable/datamap offsets of a class next to the SDK MP clang layout |
| `found_names.tsv` | retail addresses named by unique code identity with our objects, where the client map differs or has no name |
| `rdis.py <addr>...` / `rdis.py --fields <addr> [reg]` | annotated retail disassembly (map names, strings) / field offsets a function touches |
| `ctorcmp.py <retail addr> <obj.o> <symbol>` | aligns `[this + disp]` accesses of a retail function with ours and prints offset shifts (constructors work best) |
| `layoutcheck.py [--var V] [--header H] [--size N] <class>` | compiles `offsetof`/`sizeof` probes with the client compile line from `obj_logs/build_game_client_<V>.log` and lists every datatable/datamap offset that differs from retail |

Typical loop (needs the server lane's shared patch, see `../requests/`):

```sh
P=/Volumes/Storage/sco/bms-survey/client-scratch/patches
PCH=0 devtools/bytematch/bms/client/snapbuild.sh r6 client_linux32_bms.mak
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/client/fnmatch_client.py \
  --retail-map /Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map \
  /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so game/client/obj_r6
```

`client_linux32_bms.mak` comes from `GAME=bms FORCE=1 ../linux/gen_makefiles.sh` (leak VPC, real
precompiled headers, so build with `PCH=0`) with `../requests/server-vpc-bms-game.patch` and
`../requests/bms-client-vpc_scripts.patch` applied and the `modules.tsv` client row pointing at
`client_linux32_bms.mak`; then `NO_BUILD=1 ../linux/tree_report.sh <v> client` reports on
`game/client/obj_<v>_client_bms` (copy of `obj_<v>`). Local overlays used for the r2 numbers:
`bms-client-shared-ragdollsep`, `bms-client-shared-breakable-server-only`,
`bms-client-shared-achievementmgr-quota`, `headers-appsystem-tier1`, `bms-client-image_env`,
`bms-client-networkvar-noconstruct`, `server-r2-networkvar-set` (all in `../requests/`). Large outputs (result JSON, retail
disassembly, TU maps) are in `/Volumes/Storage/sco/bms-survey/client-scratch/`.

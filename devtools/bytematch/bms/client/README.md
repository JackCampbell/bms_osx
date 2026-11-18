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

Typical loop (needs the server lane's shared patch, see `../requests/`):

```sh
P=/Volumes/Storage/sco/bms-survey/client-scratch/patches
PATCHES="$P/server_shared.patch ../requests/bms-client-shared-ragdollsep.patch" \
  devtools/bytematch/bms/client/snapbuild.sh l2 client_linux32_bms.mak
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/client/fnmatch_client.py \
  --retail-map /Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map \
  /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so game/client/obj_l2
```

`client_linux32_bms.mak` comes from `vpc_linux /linux32 /f /nop4 /bms +client` with
`../requests/bms-client-vpc_scripts.patch` applied. Large outputs (result JSON, retail
disassembly, TU maps) are in `/Volumes/Storage/sco/bms-survey/client-scratch/`.

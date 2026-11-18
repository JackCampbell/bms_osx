# Black Mesa class layouts (lane `bms-layouts`)

Recovers vtable slot order, base layout and sizeof for every class in Black Mesa's
Linux build 26713286 (depot 362892) and diffs them against the 2018 leak, Source SDK
2013 MP `0d8dceea` and our tree. Report: `/Volumes/Storage/sco/bms-survey/lane-layouts.md`.

## Outputs here

| file | content |
|---|---|
| `delta.md`, `delta.csv` | prioritised header delta list for our tree (class, file, change, evidence, upstream tree that already matches) |
| `summary.json` | per-context match counts for each tree |
| `reference.json.gz` | retail vtables (owner-free slot signatures per `offset_to_top` table) and sizeof evidence for every class some tree declares; input of `check_layouts.py` |

Large data lives in `/Volumes/Storage/sco/bms-survey/layouts-scratch/`: `retail/<module>.json`
(every vtable and typeinfo), `retail/<module>.sizes.json`, `source/<tree>.json` (clang layouts),
`diff.json`. The i386 scout sysroot and the SDK MP export are under
`/Volumes/Expansion/mac-ports/blackmesa-work/layouts/`.

## Pipeline

```sh
cd devtools/bytematch/bms/layouts
python3 retail.py                    # vtables/typeinfo of all first-party .so (../../vtables/extract_elf.py)
$VENV/python sizes.py                # sizeof evidence (needs capstone)
python3 srclayouts.py --tree leak    # also: --tree sdkmp, --tree ours; --context NAME to redo one context
python3 diff.py                      # diff.json, delta.md/csv, summary.json, reference.json.gz
python3 check_layouts.py             # check our tree (or --tree DIR) against reference.json.gz
```

`check_layouts.py --only CLASS ... -v` prints slot-level differences; `--context server`
limits it to one module context; exit status 1 on any mismatch or failed probe.

## How

- **Retail**: `_srv` modules keep `_ZTV` symbols with sizes; stripped modules are scanned
  for typeinfo (`__cxxabiv1` vptr relocations) and `offset_to_top, &typeinfo` pairs. The scan
  reproduces the symbol result exactly on `server_srv.so`. Stripped slots are named from the
  symbol lane's `<module>.lnx.map`, keeping only the methods in `paths.MAP_METHODS` and names
  whose class is the vtable's class or a base, then by propagation through base/derived tables
  and same-shaped classes in other modules (`retail_sigs.py`).
- **sizeof**: `CEntityFactory<T>::GetEntitySize()`, client `_C_*_CreateObject` factories,
  and `operator new(N)` whose object gets a constructor call or offset-0 vptr store.
- **Source**: one clang probe TU per (module context, declaring file), target
  `i386-unknown-linux-gnu`, scout GCC 4.8 libstdc++ headers, defines and include paths from the
  module's VPC evaluated for LINUX32 (`HL2MP` dropped: Black Mesa's game modules are HL2-only).
  The probe derives a class with an out-of-line key function, so the IR vtable gives mangled
  slot names comparable with retail; `-fdump-record-layouts` gives sizeof and members.
  Datamap member offsets from the datatables lane are compared by name.

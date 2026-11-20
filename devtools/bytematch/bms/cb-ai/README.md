# bms-cb-ai lane tools

Crowbar AI server files (`files.txt`, from `briefs/crowbar-server-ai.txt`) against retail
`bms/bin/server_srv.so`. Report: `/Volumes/Storage/sco/bms-survey/lane-cb-ai.md`.

```sh
devtools/bytematch/bms/cb-ai/overlay.sh          # uncommitted overlay: requests/server-r2-*.patch + requests/cb-ai-*.patch
P=devtools/bytematch/.venv-bms/bin/python CB=devtools/bytematch/bms/cb-ai/cb.py
$P $CB build [tu-substr ...]     # compile in the lane's scout container (created on demand) -> game/server/obj_cbai/
$P $CB stop                      # remove that container (no idle containers: run it after each compile session)
$P $CB match [--json F] [...]    # per-TU exact functions/bytes against the manifest's retail functions
$P $CB todo <tu-substr> [-a]     # retail functions of a TU with our status
$P $CB rmiss <tu-substr ...>     # annotated retail disassembly of every non-exact function
$P $CB tdiff <tu> /regex/        # symbolized side-by-side diff (tier lane's tdiff.py)
$P $CB variants <tu> <fn-regex> a.cpp b.cpp ...   # compile candidate copies of a TU in parallel
$P $CB vmatch <tu> obj.o ...     # score variant objects against the TU; lists every function whose status moved
$P devtools/bytematch/bms/cb-ai/scan.py [tu ...]   # non-exact functions whose calls/vcall offsets/constant args differ
devtools/bytematch/bms/cb-ai/inl.sh SRC.cpp [NAME] # one TU with -fdump-ipa-inline-details -> obj_cbai/inl/NAME.{o,inline}
devtools/bytematch/bms/cb-ai/inl.sh -s DUMP CALLEE # GCC's decision for each edge into CALLEE
devtools/bytematch/bms/cb-ai/overlay.sh -r       # remove the overlay before committing
```

| file | use |
|---|---|
| `genbeh.py <tu>` | skeleton .h/.cpp for a `CAI_*Behavior` TU: declarations, enum values and schedule texts from the retail `InitCustomSchedules`, datadesc/ConVars from the datatables lane, stubs for logic methods |
| `vt.py CLASS` | retail vtable slots and bases (layouts lane data) |
| `rodata.py ADDR [f/d/i/s]` | constants in retail `.rodata` |
| `classify.py` | constants returned by plain retail `Classify()` bodies (Class_T evidence) |
| `calls.py <tu|obj.o> <mangled> [--diff]` | call/vcall/string skeleton of one function, ours vs retail, aligned (finds structural differences when the instruction diff is misaligned); `--diff` prints only the calls one side has |
| `enumval.py HEADER FIRST [value/name ...]` | values of a sequential enum (schedules, conditions, Class_T, ...) |
| `compile_cmd.txt` | the server lane's compile command (recipe r3) with `-std=gnu++11` |

Scratch (disassembly dumps, match JSON): `/Volumes/Expansion/mac-ports/blackmesa-work/cb-ai/`.

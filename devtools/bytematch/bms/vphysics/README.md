# bms-vphysics lane tools

Target: `bin/vphysics_srv.so` of Black Mesa Linux build 26713286 (full `.symtab`). ivp is vendored
in-tree under `ivp/` (no submodule). Report: `/Volumes/Storage/sco/bms-survey/lane-vphysics.md`.

Build and measure (regenerates the six makefiles with the tree's `vpc_linux`, builds recipe r3 in
the scout image, matches by symbol name):

    devtools/bytematch/bms/vphysics/build.sh <variant> [--no-vpc] [--only proj:mak ...]
    devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/vphysics/coverage.py <retail.so> obj_logs/res/<v>_ivp.json obj_logs/res/<v>_vphysics.json

`build.sh` passes `BASE_CXXFLAGS=-std=gnu++0x` (see `../requests/vphysics-gnu-dialect.patch`);
set `MAKEVARS_EXTRA=` to build with the tree's `-std=c++11`.

| Tool | Purpose |
|---|---|
| `build.sh` | vpc_linux + build_batch + fnmatch_named for ivp (5 libs) and vphysics |
| `tu1.sh` | recompile one TU from a build log into a kept object (A/B checks) |
| `cmp.py` | per-function gains/losses and fully matching TUs between two result files |
| `misses.py` | per-object misses by class and bytes; `-v` lists functions |
| `coverage.py` | retail-side coverage: distinct retail functions/bytes matched |
| `vt.py` | dump retail vtables |
| `gotrefs.py` | retail functions that reach local symbols through the GOT (external vtables, globals) |
| `whichobj.py` | guess which of our objects a retail address belongs to |
| `retail_core.py`, `corefuncs.py`, `corelines.py` | retail vs. our CORE (`Error("IVP Failed at %s %d\n")`) sites and lines |
| `core_line_directives.py` | inserts the `#line` directives that give CORE sites retail's line numbers (idempotent) |
| `hoist_pragmas.py` | moves `#pragma implementation` blocks above the first `#include` (idempotent) |

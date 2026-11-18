# materialsystem lane (`bms-matsys`)

Target: `bin/materialsystem_srv.so` of Black Mesa Linux build 26713286 (named functions).
Report: `/Volumes/Storage/sco/bms-survey/lane-matsys.md`.

## Reproducing a build

1. `./setup_sdl2.sh` once: puts the scout image's SDL2 headers plus an i386
   `_real_SDL_config.h` into `thirdparty/SDL2` (untracked; headers only). Without it
   `cmaterialsystem.cpp` and `cmatrendercontext.cpp` don't compile.
2. `./apply_requests.sh`: applies the header requests this lane depends on (owned by other
   lanes): bms-libs' `libs-iappsystem.patch` + `libs-tier1-appsystem.patch` (CS:GO IAppSystem),
   bms-tier's telemetry (23142700) and tier1 container (322a22b4) headers, then
   `matsys-headers.patch` and `matsys-bitmap.patch`.
3. Generate the `_srv` makefiles (retail `materialsystem_srv.so` is the VPC `/dedicated`
   configuration: `-DDEDICATED`, `_DLL_EXT=_srv.so`, no `USE_SDL`), in the scout image from the
   tree root with `devtools/bytematch/bms/linux/fake_cpuinfo` mounted on `/proc/cpuinfo`:
   `./devtools/bin/vpc_linux /linux32 /dedicated /f /nop4 +materialsystem +shaderlib /mksln matsys_srv`
   (bms-build's `gen_makefiles.sh` does the same for every module).
4. `./full.sh <tag> [baseline.json]`: rebuilds materialsystem plus the two shaderlib TUs linked into
   it (ShaderDLL, shaderlib_cvar) as variant `s` and writes `obj_logs/res/<tag>.json` and the
   per-object table (`tu_summary.py`).

## Tools

| script | purpose |
|---|---|
| `full.sh` / `client.sh` | whole-module metric for materialsystem_srv.so / client materialsystem.so (name map) |
| `tu.sh <tu> [...]` | rebuild single TUs in the scout image and match them (per-object deltas vs `obj_logs/res/matsys_last.json`) |
| `tu_summary.py` | per-object exact/bytes table from an `fnmatch_named.py` JSON, with regressions vs a baseline |
| `fd.sh <obj> <regex>` / `fdiff.py` | ours-vs-retail disassembly of every matching symbol, differing regions only |
| `rdis.py` | annotated retail disassembly (calls, PLT, GOT data/strings) by symbol regex |
| `stubs.py` | classify trivial retail functions (empty, return constant) to write stub bodies |
| `copyshape.py` | member types of a struct from a retail implicit copy (int vs float vs byte per offset) |
| `vtalign.py` | retail vtable vs a layouts-lane source dump |
| `srcvt.py` | vtables emitted by one of our TUs (clang i386 IR) aligned against retail |
| `srclayout.py` | clang record layout of classes as one of our TUs sees them |
| `insert_stubs.py` | insert method declarations into a class in retail vtable order (multi-base classes) |

`srcvt.py`, `srclayout.py` and `vtalign.py` read the layouts lane's data in
`/Volumes/Storage/sco/bms-survey/layouts-scratch/` and its i386 scout sysroot.

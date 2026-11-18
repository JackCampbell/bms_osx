# bms-server lane tools

Server game framework (`game/server`, `game/shared`) against `bms/bin/server_srv.so`
(Linux build 26713286). Report: `/Volumes/Storage/sco/bms-survey/lane-server.md`.

## Build and measure

```sh
# project file (retail link order from the manifest-server lane), stubs, relocated/seeded TUs
python3 devtools/bytematch/bms/server/gen_server_vpc.py --relocate --stubs --seed
# makefile (needs requests/server-vpc-bms-game.patch applied to vpc_scripts/)
docker run --rm --platform linux/amd64 -v "$PWD":/workspace/src \
  -v "$PWD/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 \
  bash -c 'cd /workspace/src && ./devtools/bin/vpc_linux /linux32 /f /nop4 /bms +server /mksln bms_game'
# full build from an APFS clone (edits can continue meanwhile); run under nohup
nohup devtools/bytematch/bms/server/snapbuild.sh <variant> server_linux32_bms.mak &
devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/linux/fnmatch_named.py --no-search \
  --json obj_logs/res/<variant>.json <server_srv.so> game/server/obj_<variant>
python3 devtools/bytematch/bms/server/cmpres.py OLD.json NEW.json [--list]
```

## Layout work

| tool | use |
|---|---|
| `vtcmp.py CLASS ...` | retail vs our vtable slots (side by side, `--all` for every slot) and datadesc/sendtable member offsets; probes our tree with the layouts lane's clang setup in the `server_bms.vpc` context |
| `ddcmp.py our.cpp CLASS` | datadesc / send table entry order vs the datatables lane's retail-order C++ |
| `rdis.py REGEX` | annotated retail disassembly (call targets, PLT imports, GOT/GOTOFF strings) |
| `dispscan.py --name REGEX LO HI` | retail instructions using member displacements in a range (find who touches an offset) |
| `mf.py where/tu/tus` | query the manifest-server lane's TU manifest |

## Round 2 (bms-server-r2)

| tool | use |
|---|---|
| `overlay.sh` | apply this lane's outstanding request patches (`../requests/server-r2-*.patch`); the numbers in bms-server-r2 commit messages are measured with them |
| `layoutcheck.py [check_layouts args]` | layouts lane checker on the server context with `server_bms.vpc` defines (`--only CLASS ...`, `-j N`) |
| `retu.sh BASE NEW tu.cpp ...` | recompile TUs from this checkout into `game/server/obj_NEW/` and compare with the same objects of `obj_BASE/` measured alone (COMDAT attribution differs between whole-directory and subset runs); compile lines come from `CMDLOG` (default `obj_logs/server_cmds.log`: the `echo "---- x.cpp ----"; ...` lines of a complete full-build log) |
| `leaktry.py [--keep] [--base V] file.cpp ...` | three-way merge the 2018 leak's changes (SDK MP 2669e104 -> leak) into a file and its same-stem header, measure the TU with `retu.sh`, revert unless `--keep` and no losses |
| `reqscan.py [--all] [--dump DIR]` | request patches on every bms-* branch that touch game/server or game/shared, deduplicated, with APPLIED / CLEAN / CONFLICT against the working tree |
| `fnsplice.py OURS OTHER CLASS FUNC ...` | replace whole CLASS::FUNC definitions with another tree's text (e.g. Kisak 9cec48a), then measure with `retu.sh` |
| `activities.py` | rebuild the shared activity list (enum, `REGISTER_SHARED_ACTIVITY`, `ADD_ACTIVITY_TO_SR`) from retail's `ActivityList_RegisterSharedActivities` |

`snapbuild.sh` now runs bms-build's `build_batch.sh` (project flags from `plan.py`, `-std=gnu++11`
unless `STD=` is set); `image_env.sh` needs `../requests/server-r2-image-env-set-e.patch` until
bms-build takes it.

Inputs from other lanes: `../layouts/` (reference.json.gz, srclayouts.py, check_layouts.py),
datatables `server_srv.json` + `cpp/server_srv/`, manifest-server `server.manifest.json`.
The scripts fall back to those lanes' worktrees until the coordinator merges them.

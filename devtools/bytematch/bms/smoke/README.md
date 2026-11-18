# Black Mesa dedicated-server smoke test

Boots the retail Linux i386 dedicated server headless in the Steam Runtime
scout container and reports PASS or FAIL. `srcds_linux` loads
`dedicated_srv.so`, which loads `engine_srv.so` and `bms/bin/server_srv.so`.
Rebuilt modules can replace any of them.

    ./smoke.sh                                  # retail baseline
    ./smoke.sh --override DIR                   # DIR holds rebuilt *.so files
    ./smoke.sh --override DIR --out RUNDIR --keep-core

Exit status is 0 on PASS, 1 on FAIL. A run takes about 1.5 minutes.

## What a run does

`steps/default.steps`: boot `credits` (no map models, so only the game's global
precache), 300 frames, `changelevel background04` (static props, physics
props, node graph), 300 frames, add a bot, `ent_create` `npc_headcrab`,
`npc_houndeye`, `npc_bullsquid`, `weapon_glock` and `item_battery` as the bot,
600 frames, check them in `report_entities`, `map credits`, 300 frames, `quit`.
`save`/`load` are not compiled into the dedicated engine (`Unknown command`).

PASS needs every `expect` step, exit code 0, and none of: a core file,
`Host_Error`, `failed to dlopen`, plugin load failure. Counts of `NULL file
handle`, missing models and unknown commands go to `result.json` for comparison
against a baseline.

Run outputs (default `/Volumes/Storage/sco/bms-survey/smoke-scratch/runs/<time>/`):
`smoke.log` (timestamped console), `result.json`, `console.log` (`-condebug`),
`overrides.txt` (swapped files and md5), `backtrace.txt` (gdb on the core:
crashing thread, registers, all threads, shared libraries), `command.txt`.

## Overrides

Every regular file in `--override DIR` replaces the retail file of the same
name: `server.so`, `server_srv.so` and `client.so` go to `bms/bin/`,
`srcds_linux` to the root, other `*.so` to `bin/`. Names that are not retail
files are noted in `overrides.txt`. `make-broken.py` makes deliberately broken
copies (null store at a function entry, renamed import, truncated file).

## Requirements and paths (environment overrides)

- `BMS_RETAIL`: Linux binaries depot 362892, buildid 26713286.
- `BMS_CONTENT`: content depot 362891 subset, fetched with
  `scripts/dd.sh -depot 362891 -filelist content.filelist` (about 1 GB
  download, 2.9 GB on disk; 17 of the 146 VPK archives).
- `SMOKE_IMAGE`: `registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0`
  (has i386 glibc/libstdc++, gdb 8.0.1, gcc-4.8).
- `SMOKE_CACHE`: build dir for `smokeplugin.so` and `qemushim.so`, rebuilt
  automatically from `plugin/` with the scout toolchain against Source SDK
  2013 `0d8dceea` headers and `tier1.a` (`SMOKE_SDK_REPO`, `SMOKE_SDK_REV`).

Steam pieces are user-provided redistributables, used as shipped in depot
362892 and never rebuilt. `bin/libsteam_api.so` is required, because every
`_srv` module has it as `DT_NEEDED`. `bin/steamclient.so` is optional. The
harness links it into `~/.steam/sdk32/` and the stage root by default, and
`--no-steamclient` removes it; both pass. The container has no network unless
`--network` is given. Without network, `SteamAPI_Init` fails with "create pipe
failed" and the game server runs in LAN mode with `-insecure`. Without
`steamclient.so` it prints "Unable to initialize Steam! ... LAN mode only" and
carries on. With network, steamclient logs the server on to Steam anonymously.

## Harness details

- `inner.sh` runs in the container: builds a symlink stage in `/stage`, runs
  srcds under `script` (srcds only writes its console to a tty), then runs
  gdb on any core. qemu-user (OrbStack's i386 emulation) cannot ptrace, so
  backtraces come from the guest core that qemu writes. A core written by
  qemu itself (emulator fault, e.g. SIGBUS on a truncated mapping) has no
  guest registers; `inner.sh` says so.
- `plugin/smokeplugin.cpp`: server plugin with `smoke_bot_add`,
  `smoke_as_bot <cmd>` (runs `cmd` as the bot through
  `IServerPluginHelpers::ClientCommand`, so `ent_create` has a command
  client) and `smoke_frames <n> <tag>` (counts `GameFrame` calls). The
  retail loader dlopens plugin `addons/x` as `GAMEaddons/x.so` relative to
  the cwd, so `inner.sh` installs it at `/stage/GAMEaddons/`.
- `plugin/qemushim.c` (`LD_PRELOAD`): under qemu-user, `quit` segfaults in
  `CTextConsoleUnix::ShutDown` when glibc unwinds the cancelled stdin thread
  through qemu's signal frame. The shim drops `pthread_cancel`/`pthread_join`
  calls made from `dedicated_srv.so`; `--no-shim` turns it off.
- Content survey. A model listed in a VPK index whose archive is not
  downloaded is fatal (`CMDLCache::GetStudioHdr` calls `Error`). A model that
  is absent falls back to `models/error.mdl`. `--drop-vpks "bms_models
  hl2_models" --loose DIR` (DIR holding `models/error.mdl`, from
  `vpkdir.py extract`) unmounts those VPKs so the log lists every model a
  map and the game precache ask for; `bspmodels.py` and `vpkdir.py` map
  models and maps to archive indices.

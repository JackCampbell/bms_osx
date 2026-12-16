# Build Black Mesa on macOS

See [Black Mesa on Apple Silicon](../README.md) for Steam content, the arm64 build, installation, and background tests.

From the source root, use a separate output directory and Waf lock for each architecture.

```sh
out=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-build
export PYTHONDONTWRITEBYTECODE=1
for target_arch in arm64 x86_64; do
    export WAFLOCK=".lock-waf-bms-$target_arch"
    python3 waf configure --bms-arch="$target_arch" --out="$out/darwin-$target_arch"
    python3 waf build -k -j4 > "$out/darwin-$target_arch-build.log" 2>&1
    python3 devtools/bytematch/bms/macos/build/status.py "$out/darwin-$target_arch"
done
```

Waf writes objects, archives and executables under the selected output directory. The `game` subdirectory contains the runtime binaries. Each project's task logs record the compiler command and diagnostics, and `status.py` writes `first-errors.tsv` with the first diagnostic and its source owner.

The arm64 target uses macOS 11.0. The x86_64 target uses macOS 10.15 and can compile with Homebrew's arm64 headers on an Apple Silicon host. Use `--bms-brew-opt` and `--bms-steam-api` with Intel or universal libraries to link the Intel modules. `--bms-vendor-lib-dir` adds a link path for compatible native Crypto++, protobuf 2.6 and OpenVR libraries. `--bms-ui-resources` selects the directory containing the extracted `BlackMesaUI.qrc` and its GLSL files.

`projects.json` starts with the release graph from integration 12. To regenerate it, run the Linux `gen_makefiles.sh` with `GAME=hl2mp` and then `GAME=bms` in an exported source tree. Pass that directory to `import_vpc.py`. The importer preserves each project's source order, deduplicates repeated VPC file entries and maps Linux link inputs to native targets and libraries. Darwin additions are listed in the importer beside the project that uses them. The generator reads the Linux makefiles without editing them.

## Stage the game

```sh
build=devtools/bytematch/bms/macos/build
"$build/stage.sh" "$out/darwin-arm64" "$out/staged-arm64"
"$out/staged-arm64/game/bms.sh" -game bms -console
```

The stage copies arm64 `bms_osx`, `srcds_osx`, `bin/*.dylib` and `bms/bin/*.dylib`, vendors Qt frameworks, plugins and QML into `bin/thirdparty/qt5`, copies other non-system dylibs into `bin/`, writes `qt.conf` next to the executable, and copies the retail `bms.sh` unchanged. Install names are rewritten to `@rpath` / `@executable_path`. Each Mach-O is ad-hoc signed with `codesign --force --sign -`. There is no `--deep --strict` verification and no notarization. Use `--content`, `--qt` and `--arch` to select different inputs. Stage into a new directory when changing builds.

Retail `bms.sh` already picks `bms_osx` on Darwin, prepends `DYLD_LIBRARY_PATH` to `bin/`, raises `ulimit -n 2048`, and restarts on exit 42. `qt.conf` supplies the Qt plugin and QML paths that the Darwin branch of that script does not export. Set `GAMEEXE=srcds_osx` to run the dedicated launcher.

The default Steam library is the local Steamworks redistributable from the `steamworks-sys` 0.9.0 cache. Its arm64 and x86_64 slices export all 24 Steam symbols the retail Black Mesa modules import, including `SteamInternal_GameServer_Init`.

## Install into a Steam Black Mesa folder

Copy these items from the staged `game/` directory into the Steam Black Mesa folder, the directory that already contains `bms/gameinfo.txt`, `hl2/` and `platform/`:

- `bms_osx`, `srcds_osx`, `bms.sh`, `qt.conf`
- `bin/` (dylibs plus `thirdparty/qt5`)
- `bms/bin/` (client, server and other game modules)

Leave the retail VPKs and `bms/`, `hl2/` and `platform/` content in place. Launch with `./bms.sh -game bms`. Steam can use the same script as the game's launch option. That is optional and not configured here.

Background tests inject the no-focus shim from this process and then exec `bms_osx`, because SIP strips `DYLD_*` across `/bin/bash` shebang boundaries. Use `"$build/launch_bms.sh"` with Steam app 480. Never `open` a bundle and never pass `cl_cloud_settings`.

## Intel and universal stages

Build the Intel dependencies in a private prefix. The dependency script pins the
source archives and installs under `$lane/deps`. Keep the scratch directory on
a fast volume. With Xcode 26, the script updates Qt's macOS build spec to link
OpenGL without the retired AGL framework. The round 8 prefix is
`/Volumes/Expansion/mac-ports/blackmesa-work/bms-r8-x86_64/deps`; reuse it.

```sh
build=devtools/bytematch/bms/macos/build
deps=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r8-x86_64/deps
"$build/build_intel_deps.sh" "$lane" "$scratch" core     # only when $deps is missing
"$build/build_intel_deps.sh" "$lane" "$scratch" qt
export WAFLOCK=.lock-waf-bms-x86_64
python3 waf configure --bms-arch=x86_64 --bms-brew-opt="$deps" --out="$out/darwin-x86_64"
python3 waf build -j4
```

Both targets build the Metal renderer (`shaderapimetal`, `libtometal`). On x86_64
those two modules need macOS 11, and the launcher uses OpenGL on 10.15 with a logged
reason. tometal picks the paths of Intel and AMD GPUs from the device at run time
(`tometal/DESIGN.md`, Other GPUs); `-mtl_emulate_nonapple` takes them on Apple silicon.

Stage each architecture with `stage.py`, then combine the two stages. `--deps`
vendors the Intel prefix's libraries (searched before Homebrew) and its Qt.

```sh
python3 "$build/stage.py" "$out/darwin-arm64" "$out/stage-arm64"
python3 "$build/stage.py" "$out/darwin-x86_64" "$out/stage-x86_64" --arch x86_64 --deps "$deps"
python3 "$build/stage_universal.py" "$out/stage-arm64/game" "$out/stage-x86_64/game" "$out/universal"
```

`stage_universal.py` clones the arm64 stage and `lipo`s every Mach-O file both
stages have, the vendored Qt and dependencies included, so one `bin/` serves
both slices. Files only one stage has keep their slice (a few Homebrew-only
libraries on arm64). It fails when a slice needs a library
that the stage lacks in that architecture. `bms_mac.sh` starts the arm64 slice
on Apple silicon even when Steam or the shell runs under Rosetta.

For muted background tests of the Intel slice, run `../playtest/launch.sh` with
`BMS_ARCH=x86_64`, `BMS_STEAMSTUB=1`, and a universal no-focus shim and Steam
stub (`BMS_NOFOCUS`, `BMS_STEAMSTUB_DIR`). The script refuses a shim or stub
without the slice it runs. [`../intel/`](../intel/README.md) has the scenario
runner and the kit for testing on an Intel Mac.

## Optional Black Mesa.app

```sh
build=devtools/bytematch/bms/macos/build
"$build/stage.sh" "$out/darwin-arm64" "$out/staged-arm64" --app
# or:
python3 "$build/bundle.py" \
    --arm-game "$out/staged-arm64/game" \
    --out "$lane/app"
```

`--app` writes `Black Mesa.app` next to the staged game. It is opt-in and untested beyond building. The wrapper `Black Mesa` is the bundle executable, restarts on exit 42, and does not set `DYLD_*`. Ad-hoc signing uses `codesign --force --sign -` only. Do not pass `--deep --strict`. Put the app next to `bms/gameinfo.txt`, or pass `-contentdir` / `BMS_CONTENT`.

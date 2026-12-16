# Build Black Mesa on macOS

See [Black Mesa on Apple Silicon](../README.md) for the Homebrew packages, installation and the dedicated server.

The top-level `wscript` loads `bms_darwin.py` from this folder when configuring with `--bms-arch` (or with `--build-games=bms` on macOS) and builds the projects in `projects.json` through this folder's `wscript`. From the source root, use a separate output directory and Waf lock for each architecture:

```sh
export PYTHONDONTWRITEBYTECODE=1
for target_arch in arm64 x86_64; do
    export WAFLOCK=".lock-waf-bms-$target_arch"
    python3 waf configure --bms-arch="$target_arch" --out="$out/darwin-$target_arch"
    python3 waf build -j4
done
```

Waf writes objects, archives and executables under the selected output directory. The `game` subdirectory contains the runtime binaries.

The arm64 target uses macOS 11.0. The x86_64 target uses macOS 10.15 and can compile with Homebrew's arm64 headers on an Apple Silicon host. Use `--bms-brew-opt` and `--bms-steam-api` with Intel or universal libraries to link the Intel modules. `--bms-vendor-lib-dir` adds a link path for compatible native Crypto++, protobuf 2.6 and OpenVR libraries.

`projects.json` is the build graph: per project its sources in link order, defines, include paths, libraries and frameworks, for the game (`<name>`) and the dedicated server (`<name>_srv`). It started as the release VPC graph of the Linux build; macOS sources and frameworks are added to it directly.

## Stage the game

```sh
build=devtools/bytematch/bms/macos/build
"$build/stage.sh" "$out/darwin-arm64" "$out/staged-arm64" --content "$content" --retail-bin "$retail_bin"
"$out/staged-arm64/game/bms.sh" -game bms -console
```

`--content` is a Black Mesa content root (`bms/`, `hl2/`, `platform/`) and `--retail-bin` the Linux root with `bms.sh`; both can be one complete Linux Steam install. The stage links that content, copies arm64 `bms_osx`, `srcds_osx`, `bin/*.dylib` and `bms/bin/*.dylib`, vendors Qt frameworks, plugins and QML into `bin/thirdparty/qt5`, copies other non-system dylibs into `bin/`, writes `qt.conf` next to the executable, and copies the retail `bms.sh`. Install names are rewritten to `@rpath` / `@executable_path`. Each Mach-O is ad-hoc signed with `codesign --force --sign -`. There is no `--deep --strict` verification and no notarization. Use `--qt` and `--arch` to select different inputs. Stage into a new directory when changing builds.

Retail `bms.sh` already picks `bms_osx` on Darwin, prepends `DYLD_LIBRARY_PATH` to `bin/`, raises `ulimit -n 2048`, and restarts on exit 42. `qt.conf` supplies the Qt plugin and QML paths that the Darwin branch of that script does not export. Set `GAMEEXE=srcds_osx` to run the dedicated launcher.

The default Steam library is the Steamworks redistributable that configure downloads from the `steamworks-sys` 0.9.0 crate and checks against its SHA-256. Its arm64 and x86_64 slices export all 24 Steam symbols the retail Black Mesa modules import, including `SteamInternal_GameServer_Init`.

## Intel and universal stages

Build the Intel dependencies in a private prefix. `build_intel_deps.sh` pins the source archives and installs under `<prefix>/deps`. Keep the scratch directory on a fast volume. With Xcode 26, the script updates Qt's macOS build spec to link OpenGL without the retired AGL framework.

```sh
"$build/build_intel_deps.sh" "$prefix" "$scratch" core
"$build/build_intel_deps.sh" "$prefix" "$scratch" qt
deps="$prefix/deps"
export WAFLOCK=.lock-waf-bms-x86_64
python3 waf configure --bms-arch=x86_64 --bms-brew-opt="$deps" --out="$out/darwin-x86_64"
python3 waf build -j4
```

Both targets build the Metal renderer (`shaderapimetal`, `libtometal`). On x86_64 those two modules need macOS 11, and the launcher uses OpenGL on 10.15 with a logged reason. tometal picks the paths of Intel and AMD GPUs from the device at run time (`tometal/DESIGN.md`, Other GPUs); `-mtl_emulate_nonapple` takes them on Apple silicon.

Stage each architecture, then combine the two stages. `--deps` vendors the Intel prefix's libraries (searched before Homebrew) and its Qt.

```sh
inputs=(--content "$content" --retail-bin "$retail_bin")
python3 "$build/stage.py" "$out/darwin-arm64" "$out/stage-arm64" "${inputs[@]}"
python3 "$build/stage.py" "$out/darwin-x86_64" "$out/stage-x86_64" "${inputs[@]}" --arch x86_64 --deps "$deps"
python3 "$build/stage_universal.py" "$out/stage-arm64/game" "$out/stage-x86_64/game" "$out/universal"
```

`stage_universal.py` clones the arm64 stage and `lipo`s every Mach-O file both stages have, the vendored Qt and dependencies included, so one `bin/` serves both slices. Files only one stage has keep their slice (a few Homebrew-only libraries on arm64). It fails when a slice needs a library that the stage lacks in that architecture. `bms_mac.sh` starts the arm64 slice on Apple silicon even when Steam or the shell runs under Rosetta.

## Optional Black Mesa.app

```sh
"$build/stage.sh" "$out/darwin-arm64" "$out/staged-arm64" --content "$content" --retail-bin "$retail_bin" --app
# or, from an existing stage:
python3 "$build/bundle.py" --arm-game "$out/staged-arm64/game" --content "$content" --out "$out/app"
```

`--app` writes `Black Mesa.app` next to the staged game. It is opt-in and untested beyond building. The wrapper `Black Mesa` is the bundle executable, restarts on exit 42, and does not set `DYLD_*`. Ad-hoc signing uses `codesign --force --sign -` only. Do not pass `--deep --strict`. Put the app next to `bms/gameinfo.txt`, or pass `-contentdir` / `BMS_CONTENT`.

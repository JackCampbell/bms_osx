# Build Black Mesa on macOS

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
"$out/staged-arm64/game/run.sh" -console
```

The stage command copies available Mach-O binaries and links the 26768221 content. It copies known writable settings and caches. The Qt frameworks, plugins and QML imports link to the selected Qt installation, so keep that installation available. Use `--content`, `--qt` and `--arch` to select different inputs. Stage into a new directory when changing builds. `run.sh` sets the working directory, library paths and Steam app ID, and restarts the process on exit 42. Set `GAMEEXE=srcds_osx` to run the dedicated launcher.

The default Steam library is the donor's arm64 native bridge. Black Mesa's dedicated Steam initialization also requires the older `SteamInternal_GameServer_Init` export. Supply a compatible native Steamworks library or the Black Mesa bridge when it is available.

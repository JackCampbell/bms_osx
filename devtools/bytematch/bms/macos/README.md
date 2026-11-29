# Black Mesa on Apple Silicon

## Play

You need an Apple Silicon Mac, Steam, and an owned copy of Black Mesa. The engine targets macOS 11.0. The tested stage's SDL3 and FreeType libraries require macOS 26.0. The port was tested on 26.5.2. [Black Mesa on Steam](https://store.steampowered.com/app/362890/Black_Mesa/)

Install Black Mesa with Steam on Linux or SteamOS using the native Linux build and English game audio. On Steam Deck, turn off forced Proton compatibility for this install. In Steam, use **Properties → Installed Files → Browse** and copy the Black Mesa folder to a writable location on the Mac. The folder should contain `bms/gameinfo.txt`, `hl2/`, `platform/`, and the `bms_sound_vo_english_*.vpk` files in `bms/`.

To fetch the tested files directly from Steam, give DepotDownloader app ID `362890` and each depot and manifest ID below. Combine the downloaded files at the game root. Keep every VPK chunk alongside its `_dir.vpk`. [DepotDownloader usage](https://github.com/SteamRE/DepotDownloader#usage)

| Files | Depot | Manifest |
| --- | --- | --- |
| Shared content | `362891` | `7803529702937516345` |
| Linux binaries and launcher | `362892` | `5378912461829869153` |
| English voices | `362895` | `5909980735403050706` |

With `game` set to that writable game folder and `stage` set to the `game/` folder produced by `stage.py` below, install the Mac files. The `rsync` calls merge the binary directories and copy files that the stage links to outside them.

```bash
cp -fp "$stage/"{bms_osx,srcds_osx,bms.sh,qt.conf,fonts.conf,steam_appid.txt} "$game/"
rsync -a --copy-unsafe-links "$stage/bin/" "$game/bin/"
rsync -a --copy-unsafe-links "$stage/bms/bin/" "$game/bms/bin/"
cp -fp "$stage/bms/glbaseshaders_osx.cfg" "$game/bms/"
```

With Steam running, launch in a window. `bms.sh` restarts the game on exit 42. `stage.py` adds `FONTCONFIG_FILE` and `SSL_CERT_FILE` to the Darwin branch of the copied `bms.sh` (only when unset), so nothing else is needed.

```sh
cd "$game"
./bms.sh -game bms -windowed -condebug
```

The port uses legacy OpenGL and can stall in large outdoor scenes. Fullscreen, display switching and physical Steam Input still need hands-on checks. VR requires a native OpenVR library. `Black Mesa.app` is an optional build output whose runtime path still needs verification.

Report bugs to the maintainer of your port build. Include the commit or build ID, Mac model and macOS version, map or save, exact steps, and relevant lines from `bms/console.log`. For a crash, include the `.ips` report from `~/Library/Logs/DiagnosticReports/`. Remove account identifiers and personal paths from attachments.

## Build and stage

Use Xcode or its command-line tools, native arm64 Homebrew, and Python 3.9 or later with `pyelftools` for resource extraction. The tested build used Apple Clang 21.0.0, SDK 26.5 and Python 3.11.3. Install these Homebrew packages. The versions are the ones used for verification.

| Formula | Version |
| --- | --- |
| `sdl2` (`sdl2-compat`) / `sdl3` | 2.32.74 / 3.4.18 |
| `sdl2_mixer` | 2.8.1_1 |
| `freetype` / `fontconfig` | 2.14.3 / 2.18.3 |
| `curl` / `openssl@3` | 8.15.0 / 3.6.5 |
| `libogg` / `libvorbis` / `libpng` | 1.3.6 / 1.3.7 / 1.6.59 |
| `qt@5` | 5.15.16 |

Waf builds Crypto++ 5.6.1 from `external/crypto++-5.61`. Set `steam_api` to an arm64-capable Steamworks `libsteam_api.dylib`. The verified build used the redistributable in `steamworks-sys` 0.9.0. Set `content` to the owned content root with English audio and `retail_bin` to the Linux root with `bms.sh` and `bin/BlackMesaUI.so`. Both variables can point to the same complete Linux Steam install.

Run from the repo root. Set `lane` to your own directory under `/Volumes/Expansion/mac-ports/blackmesa-work/`. Use a unique `WAFLOCK` for concurrent builds in one checkout.

```sh
mkdir -p "$lane"
export TMPDIR="$lane" PYTHONDONTWRITEBYTECODE=1 WAFLOCK=.lock-waf-bms-arm64
python3 blackmesaui/extract_resources.py "$retail_bin/bin/BlackMesaUI.so" "$lane/ui"
python3 waf configure --bms-arch=arm64 --out="$lane/darwin-arm64" \
    --bms-ui-resources="$lane/ui" --bms-steam-api="$steam_api"
python3 waf build -j4
python3 devtools/bytematch/bms/macos/build/stage.py "$lane/darwin-arm64" "$lane/staged" \
    --content "$content" --retail-bin "$retail_bin" --qt "$(brew --prefix qt@5)"
stage="$lane/staged/game"
```

The stager links retail content, vendors Qt and the other runtime libraries, and ad-hoc signs the Mach-O files. Choose a fresh output directory for each stage. See the [build notes](build/README.md) for the optional app bundle.

## Background tests

Use the project's `playtest/nofocus/launch.sh` under `/Volumes/Expansion/mac-ports/blackmesa-work/` for development runs. It needs `libnofocus.dylib` alongside it and launches windowed and muted as Steam app 480. Give each running game its own private stage. Keep retail depots read-only. To edit a linked cfg, replace the symlink with a private copy first. Never pass `cl_cloud_settings` or use Steam app 362890 for development runs.

The integration probe follows the `bgtour.py` pattern. It clones the stage, adds a hook to `bms/cfg/skill_manifest.cfg`, and calls the launcher with a map and a test cfg. Put `wait` inside short, chained aliases. Capture frames with `jpeg` and end the cfg with `quit`. Use one short scenario per fix. [Probe source](../integration/int15/probe.py)

```sh
python3 devtools/bytematch/bms/integration/int15/probe.py "$lane" quoted-map --source "$stage"
```

Look in `$lane/evidence/quoted-map/` for the console log, JPEG and `result.json`.

## Linux byte matching and integration

Start a lane branch in its own worktree from the integration base named in the brief. Keep Darwin-specific paths under `OSX` and native-width fixes under `PLATFORM_64BITS` where appropriate. Preserve the retail i386 save, network and file formats. Keep Linux code intact unless the fix restores a retail byte match.

Rebuild every affected i386 translation unit and relink its modules, including server copies. Regenerate the per-module byte-match JSON with `linux/report.py` using the baseline's toolchain and retail inputs. Inspect loadable sections and relocations for any changed objects. Set `old_results` and `new_results` to the baseline and rebuilt report directories. The comparison must report zero lost exact functions by name and retail address. [Linux report script](../linux/report.py) · [Integration 15 build and comparison scripts](../integration/int15/)

```sh
python3 devtools/bytematch/bms/integration/int15/compare_int14.py "$old_results" "$new_results"
```

Commit the fix locally. In `lane-<branch>.md` in the survey directory, record the reproduction, before and after evidence, Linux proof, branch and final SHA. The integrator merges the lane branches and repeats the targeted macOS checks and Linux comparison on the combined tree. [Linux byte-match report](../reports/linux.md)

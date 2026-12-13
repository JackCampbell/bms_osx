# Black Mesa on Apple Silicon

## Install and launch

Follow the [player instructions](../../../../README.md) for NotProton or standalone play.
The installer reads the two menu shaders from the owned Windows or Linux download. It adds
Mac binaries and a launcher alongside the game. It leaves the depot launcher, saves and
settings in place. Run the installer again after a Steam repair if any Mac files go missing.

On an Intel Mac, run the installer with the Mac's own x86_64 Python and Intel Homebrew
(`/usr/local`, the same formulae as below). It builds the x86_64 runtime, which always uses
OpenGL: the Metal renderer is Apple silicon only. A universal stage (both slices) also installs
on either kind of Mac, and `bms_mac.sh` starts the arm64 slice on Apple silicon.

The installer reuses an existing `bin/libsteam_api.dylib` with this Mac's architecture and preserves symbolic links.
To supply a local build input, pass `--steam-api /path/to/libsteam_api.dylib` to
`install-macos.py`. An existing library in the game folder still takes precedence at launch.
If neither library is available, the installer downloads the pinned steamworks-sys 0.9.0
archive and checks its SHA-256 before extracting the Mac library. Windows and Linux Steam
files and settings stay in place.

## Host a dedicated server

The normal game includes the multiplayer client, server browser and listen server. To run a separate server without opening the game, use Steam's **Black Mesa Dedicated Server** tool.

1. Run `python3.11 install-macos.py --notproton` and restart Steam through NotProton. This updates the launcher for both apps.
2. In the Steam Library, show **Tools**, select **Black Mesa Dedicated Server**, and force **Black Mesa (native macOS)** under **Properties > Compatibility**. Install the tool.
3. Run `python3.11 install-macos.py --server`. For another Steam library, append the full path to its `Black Mesa Dedicated Server` folder in quotes.
4. Launch the tool in Steam. It starts a LAN match on `dm_crossfire` without a window. The latest `server-*.log` in `~/Library/Logs/Black Mesa/` shows the address and port. Use Steam's **Stop** button to close it.

Set the tool's Steam launch options to `+map dm_bounce -port 27030` to change the map and port. Use the normal game's launch options to join, for example `+connect 127.0.0.1:27030` on the same Mac. Remove the connection option to return to the menu.

## Troubleshooting

The launcher writes logs to `~/Library/Logs/Black Mesa/`. To try a window, add
`-windowed -w 1280 -h 720` to the launch command. Use `-metal` to test Metal on Apple silicon.
VR needs a native OpenVR library. The optional app bundle is experimental.

Report bugs to the maintainer of your port build. Include the commit or build ID, Mac model and macOS version, map or save, exact steps, and relevant lines from `bms/console.log`. For a crash, include the `.ips` report from `~/Library/Logs/DiagnosticReports/`. Remove account identifiers and personal paths from attachments.

## Manual Linux depot build for developers

Use Xcode with the Metal toolchain, native arm64 Homebrew, and Python 3.9 or later with `pyelftools` for resource extraction. The tested build used Apple Clang 21.0.0, SDK 26.5 and Python 3.11.3. Install these Homebrew packages. The versions are the ones used for verification.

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

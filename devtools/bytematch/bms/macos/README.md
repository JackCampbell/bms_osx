# Black Mesa on Apple Silicon

## Install and launch

Follow the [player instructions](../../../../README.md). `waf install` writes the Steam Play tool
`blackmesa_native` with the Mac build in its `game` folder. Each Play copies that build into Black
Mesa's install folder, next to the Windows files, and starts `bms_mac.sh` there. Steam repairs and
updates leave those extra files alone.

On an Intel Mac, build with the Mac's own x86_64 Python and Intel Homebrew (`/usr/local`). The
x86_64 runtime has both renderers (Metal needs macOS 11 there). A universal stage (both slices)
also installs on either kind of Mac, and `bms_mac.sh` starts the arm64 slice on Apple silicon.

Configure downloads Valve's Steamworks redistributable (from the `steamworks-sys` 0.9.0 crate on crates.io)
and checks its SHA-256. `--bms-steam-api` selects another library.

## Host a dedicated server

The normal game includes the multiplayer client, server browser and listen server. To run a separate server without opening the game, use Steam's **Black Mesa Dedicated Server** tool.

1. In the Steam Library, show **Tools**, select **Black Mesa Dedicated Server**, and force **Black Mesa (native macOS)** under **Properties > Compatibility**. Install the tool.
2. Build the server in its own output folder, with its own Waf lock, and install it into the tool's install folder (in another Steam library, use that library's `steamapps/common/Black Mesa Dedicated Server`):
   ```sh
   export WAFLOCK=.lock-waf-bms-server
   python3 ./waf configure -T release --prefix='' --build-games=bms --bms-dedicated --out=build-server
   python3 ./waf build
   python3 ./waf install --destdir="$HOME/Library/Application Support/Steam/steamapps/common/Black Mesa Dedicated Server"
   ```
3. Launch the tool in Steam. It starts a LAN match on `dm_crossfire` without a window. The latest `server-*.log` in `~/Library/Logs/Black Mesa/` shows the address and port. Use Steam's **Stop** button to close it.

Set the tool's Steam launch options to `+map dm_bounce -port 27030` to change the map and port. Use the normal game's launch options to join, for example `+connect 127.0.0.1:27030` on the same Mac. Remove the connection option to return to the menu.

## Troubleshooting

The launcher writes logs to `~/Library/Logs/Black Mesa/`. To try a window, add
`-windowed -w 1280 -h 720` to the launch command. Metal is the default renderer; use `-gl` to try OpenGL.
VR needs a native OpenVR library. The optional app bundle is experimental.

Report bugs to the maintainer of your port build. Include the commit or build ID, Mac model and macOS version, map or save, exact steps, and relevant lines from `bms/console.log`. For a crash, include the `.ips` report from `~/Library/Logs/DiagnosticReports/`. Remove account identifiers and personal paths from attachments.

## Build and stage by hand

Use the Xcode Command Line Tools, native arm64 Homebrew, and Python 3.9 or later. The tested build used Apple Clang 21.0.0, SDK 26.5 and Python 3.11.3, with these Homebrew packages:

| Formula | Version |
| --- | --- |
| `sdl2` (`sdl2-compat`) / `sdl3` | 2.32.74 / 3.4.18 |
| `sdl2_mixer` | 2.8.1_1 |
| `freetype` / `fontconfig` | 2.14.3 / 2.18.3 |
| `curl` / `openssl@3` | 8.15.0 / 3.6.5 |
| `libogg` / `libvorbis` / `libpng` | 1.3.6 / 1.3.7 / 1.6.59 |
| `qt@5` | 5.15.16 |

Waf builds Crypto++ 5.6.1 from `external/crypto++-5.61`. A stage is a self-contained game folder for running a build outside Steam. Set `out` to an output directory, `content` to an owned content root with English audio, and `retail_bin` to the Linux root with `bms.sh`. Both can point to the same complete Linux Steam install. Use a unique `WAFLOCK` for concurrent builds in one checkout.

```sh
export WAFLOCK=.lock-waf-bms-arm64
python3 waf configure --bms-arch=arm64 --out="$out/darwin-arm64"
python3 waf build -j4
devtools/bytematch/bms/macos/build/stage.sh "$out/darwin-arm64" "$out/staged" \
    --content "$content" --retail-bin "$retail_bin"
```

The stager links the retail content, vendors Qt and the other runtime libraries, and ad-hoc signs the Mach-O files. Choose a fresh output directory for each stage. The [build notes](build/README.md) cover Intel and universal builds and the optional app bundle.

## Shader families

`tometal/mtlfamilies.h` is generated from `materialsystem/stdshaders/*_family.fxc` by `devtools/bms_fxc/family.py` (`tometal/DESIGN.md`, Shader families). It compiles with the retail D3DX compiler under Wine: run `devtools/bms_fxc/setup.sh` once, with `BMS_FXC_WORK` set to a work folder and `BMS_FXC_WINE` to a 64-bit Wine if `wine64` is not on `PATH`.

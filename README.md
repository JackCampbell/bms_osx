# Black Mesa on Apple Silicon

This is an unofficial arm64 build. You need an Apple Silicon Mac, Xcode or its command-line tools, and a Steam account that owns Black Mesa (app `362890`). The bundled SDL3 and FreeType in the tested stage require macOS 26 or later. [Black Mesa on Steam](https://store.steampowered.com/app/362890/Black_Mesa/)

## Install dependencies and download the game

Use native arm64 [Homebrew](https://brew.sh). Run the commands from the root of this checkout.

```sh
git submodule update --init --recursive
brew install python@3.11 sdl2 sdl3 sdl2_mixer freetype fontconfig curl \
  openssl@3 libogg libvorbis libpng qt@5
brew install --cask steamcmd
```

SteamCMD's macOS bootstrap executable requires Rosetta. Install it with `softwareupdate --install-rosetta` if needed. Quit the Steam desktop client before downloading. Replace `YOUR_STEAM_LOGIN` with the login for the account that owns the game. Enter the password and Steam Guard code when prompted. [Apple's Rosetta instructions](https://support.apple.com/en-us/102527) · [Homebrew's SteamCMD cask](https://formulae.brew.sh/cask/steamcmd)

```sh
steamapps="$HOME/Library/Application Support/Steam/steamapps"
game="$steamapps/common/Black Mesa"
mkdir -p "$game"
steamcmd +@sSteamCmdForcePlatformType linux +force_install_dir "$game" \
  +login YOUR_STEAM_LOGIN +app_update 362890 validate +quit
```

The Linux download includes the shared content depot `362891` and the Linux depot `362892`. The build extracts UI resources from `bin/BlackMesaUI.so` and reuses `bms.sh`, which selects `bms_osx` on Darwin. Check for `bms/gameinfo.txt`, `bin/BlackMesaUI.so`, and `bms/bms_sound_vo_english_dir.vpk` before building. Keep the English voice VPK chunks with their index. [Valve's SteamCMD instructions](https://developer.valvesoftware.com/wiki/SteamCMD#Cross-Platform_Installation) · [SteamDB depots](https://steamdb.info/app/362890/depots/)

SteamCMD is expected to write `appmanifest_362890.acf` under `$game/steamapps` when using `force_install_dir`. The desktop client looks for it in the library's `steamapps` directory next to `common`. If SteamCMD put it inside the game folder, copy the generated file into place. Check that its `installdir` is `Black Mesa`. [Community example of manifest placement](https://www.reddit.com/r/macgaming/comments/1lrqsy8/guide_how_to_install_and_play_repo_on_macos_using/)

```sh
if [ -f "$game/steamapps/appmanifest_362890.acf" ]; then
  cp -i "$game/steamapps/appmanifest_362890.acf" "$steamapps/"
fi
ls "$steamapps/appmanifest_362890.acf"
```

## Build and install the Mac runtime

```sh
work="$HOME/blackmesa-build"
mkdir -p "$work"
python3.11 -m venv "$work/venv"
. "$work/venv/bin/activate"
python3 -m pip install pyelftools

curl -fL https://static.crates.io/crates/steamworks-sys/steamworks-sys-0.9.0.crate \
  -o "$work/steamworks-sys-0.9.0.crate"
tar -xf "$work/steamworks-sys-0.9.0.crate" -C "$work"
steam_api="$work/steamworks-sys-0.9.0/lib/steam/redistributable_bin/osx/libsteam_api.dylib"

export WAFLOCK=.lock-waf-bms-arm64
python3 blackmesaui/extract_resources.py "$game/bin/BlackMesaUI.so" "$work/ui"
python3 waf configure --bms-arch=arm64 --out="$work/darwin-arm64" \
  --bms-ui-resources="$work/ui" --bms-steam-api="$steam_api"
python3 waf build -j4

stager=devtools/bytematch/bms/macos/build/stage.py
python3 "$stager" "$work/darwin-arm64" "$work/staged" \
  --content "$game" --retail-bin "$game" --qt "$(brew --prefix qt@5)"
python3 "$stager" "$work/staged/game" --install "$game"
```

Use a fresh staging directory for each build. The install step copies the Mac binaries, Qt and launcher support files. It leaves the VPKs and saves in place. Reapply the Mac runtime after a Steam update or repair that replaces its files. [Detailed build notes](devtools/bytematch/bms/macos/README.md)

## Launch

With Steam running, launch from Terminal.

```sh
cd "$game"
./bms.sh -game bms -windowed
```

The staged `bms.sh` sets `FONTCONFIG_FILE` (the game's `fonts.conf`) and `SSL_CERT_FILE` (`/etc/ssl/cert.pem`) itself on macOS, unless they are already set, so Steam and a plain `./bms.sh` need nothing else.

Steam lists launch entries for Linux and Windows only. Expect the official Black Mesa entry to reject Play on macOS even with the manifest in place. The publisher would need to register a macOS launch entry for app `362890`. [SteamDB launch configuration](https://steamdb.info/app/362890/config/#launch) · [Steam platform requirements](https://help.steampowered.com/en/faqs/view/29ED-68C9-0171-2BA8)

For a Play button in the library, try **Games > Add a Non-Steam Game to My Library**. Set the shortcut's **Target** to `"/usr/bin/env"` and **Start In** to the full game folder path in quotes. Set **Launch Options** to `./bms.sh -game bms -windowed`, then press **Play** on the shortcut. [Steam shortcut instructions](https://help.steampowered.com/en/faqs/view/4B8B-9697-2338-40EC)

## Known limits and verification

Large outdoor scenes can stall in the OpenGL renderer. VR requires a native OpenVR library. Fullscreen switching, physical Steam Input, and launching the optional app bundle still need hands-on testing.

UI resource extraction and Waf configuration passed on Apple Silicon. Staging passed with an existing integration build. The install command passed twice in a fake Steam library made from retail content and Linux depots. The SteamCMD download, manifest recognition, and Play buttons still need a test with a signed-in macOS Steam account.

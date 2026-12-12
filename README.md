# Black Mesa on Apple Silicon

This unofficial Mac port needs an owned copy of [Black Mesa](https://store.steampowered.com/app/362890/Black_Mesa/) with English audio. Tested on macOS 26.

## Set up

Install Xcode and [Homebrew](https://brew.sh). Open Xcode once, then run these commands from the repository folder.

```sh
xcodebuild -downloadComponent MetalToolchain
brew install python@3.11 sdl2 sdl3 sdl2_mixer freetype fontconfig curl openssl@3 libogg libvorbis libpng qt@5
```

## Play through Steam with NotProton

1. Install [NotProton](https://github.com/NotProtonNot/NotProton). Run `python3.11 install-macos.py --notproton`.
2. Restart Steam through NotProton. Open **Black Mesa > Properties > Compatibility**. Force **Black Mesa (native macOS)** and install the game.
3. Run `python3.11 install-macos.py`. When it finishes, click **Play** in Steam.

If you use another Steam library, pass the game folder in step 3 as shown below.

## Play standalone

Copy your Windows or Linux Black Mesa folder to your Mac. Replace the path below with your copy.

```sh
game="$HOME/Games/Black Mesa"
python3.11 install-macos.py "$game"
```

Run `"$game/bms_mac.sh"` with Steam open, or use the included Steam emulator for offline single-player.

```sh
"$game/bms_mac.sh" --offline
```

Offline play uses local saves. Steam Cloud, achievements, Workshop and multiplayer are unavailable.

[Build notes and troubleshooting](devtools/bytematch/bms/macos/README.md)

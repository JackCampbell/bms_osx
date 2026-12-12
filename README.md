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

For multiplayer, click **Play** and choose **Multiplayer** in Black Mesa. To join a specific server, set Steam's launch options to `+connect HOST:PORT`. [Hosting a dedicated server](devtools/bytematch/bms/macos/README.md#host-a-dedicated-server) is optional.

For [Blue Shift](https://steamcommunity.com/sharedfiles/filedetails/?id=2424633574), subscribe in Steam and wait for the download. Choose **Add-ons > Games > Black Mesa: Blue Shift > Switch Game** in Black Mesa, or set the Steam launch options to `-game bshift`. Clear that option to launch Black Mesa again.

## Play standalone

Copy your Windows or Linux Black Mesa folder to your Mac. Replace the path below with your copy.

```sh
game="$HOME/Games/Black Mesa"
python3.11 install-macos.py "$game"
```

Start the game with Steam open.

```sh
"$game/bms_mac.sh"
```

The installer leaves existing Steam API files and settings in place. The Mac game needs an arm64 `libsteam_api.dylib`.

[Build notes and troubleshooting](devtools/bytematch/bms/macos/README.md)

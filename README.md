# Source Engine - Black Mesa for macOS

This branch is a native macOS port of [Black Mesa](https://store.steampowered.com/app/362890/Black_Mesa/), built from this Source Engine tree. It runs the Black Mesa you own on Steam, which must have English audio installed.

## Building & Installing

Clone the repository with its submodules and run every command below from inside it:

```sh
git clone --recursive --branch bms-xengine https://github.com/Yash-Singh1/source-engine-anniversary.git
cd source-engine-anniversary
```

Install the Xcode Command Line Tools (`xcode-select --install`), then the dependencies with [Homebrew](https://brew.sh):

```sh
brew install python3 sdl2 sdl2_mixer freetype fontconfig curl openssl@3 libogg libvorbis libpng qt@5
```

Black Mesa has no Mac version on Steam, so Steam starts this port as a Steam Play tool. Install [NotProton](https://github.com/NotProtonNot/NotProton), which turns Steam Play on in Steam for Mac:

```sh
brew install --cask notprotonnot/notproton/notproton
```

Then build and install:

```sh
python3 ./waf configure -T release --prefix='' --build-games=bms
python3 ./waf build
python3 ./waf install --destdir="$HOME/Library/Application Support/Steam/compatibilitytools.d/blackmesa_native"
```

Quit Steam and start it again with NotProton, once, so Steam finds the tool. Then, in Steam:

1. Right-click **Black Mesa** and open **Properties > Compatibility**.
2. Tick **Force the use of a specific Steam Play compatibility tool** and choose **Black Mesa (native macOS)**.
3. Install Black Mesa. Steam downloads the Windows version, whose game files this port uses.

## Launching

Press **Play** in Steam. Each launch copies the installed build into the Black Mesa folder first, so after rebuilding, run `waf install` again and press **Play**.

## Blue Shift

Subscribe to [Black Mesa: Blue Shift](https://steamcommunity.com/sharedfiles/filedetails/?id=2424633574) in the Steam Workshop and wait for the download. In Black Mesa, choose **Add-ons > Games > Black Mesa: Blue Shift > Switch Game**, or set the Steam launch options to `-game bshift`.

Apple silicon and Intel Macs both build the same way. To use the Metal renderer (macOS 11 or later), choose it under **Options > Video > Renderer**, or add `-metal` to the launch options.

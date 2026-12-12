# Black Mesa display switching on macOS

On December 11, 2026, I tested the int47 arm64 Metal build on macOS 26.5.2. Display 0 was a 1920x1200 Dell U2412M. Display 1 was the built-in 3456x2234 Retina panel. Mirroring was off. Both runs used private game copies, the offline Steam stub and app ID 480.

## Results after the fix

I rebuilt the launcher and engine with the display change and tested them in an isolated int47 game folder.
Both Metal and OpenGL loaded `bin/offline/libsteam_api.dylib` through `bms_mac.sh --offline`.
On each run, the window moved to the built-in panel before the engine converted the requested pixels to points.
The fullscreen screenshot showed the station scene on both renderers. Both game processes exited with code 0.

| Step | Display | Window in points | Drawable in pixels | Backbuffer in pixels |
| --- | --- | --- | --- | --- |
| Start windowed | Dell | 1280x720 | 1280x720 | 1280x720 |
| Select display 1 and resize | Retina | 800x450 | 1600x900 | 1600x900 |
| Enter desktop fullscreen | Retina | 1728x1117 | 3456x2234 | 1920x1080 |
| Return to display 0 | Dell | 1024x640 | 1024x640 | 1024x640 |

To repeat, copy [display-switch.cfg](display-switch.cfg) into a private game's `bms/cfg`.
Set `SDL_VIDEO_MAC_FULLSCREEN_SPACES=0` and run `./bms_mac.sh --offline -metal -windowed -displayindex 0 -w 1280 -h 720 -novid -condebug +exec display-switch`.
Repeat with `-gl`. Run the cfg once per launch. Check for `BME_DONE` and the four display lines in `bms/console.log`.
The test saves one JPEG and quits. It changes the private copy's video settings.

The retest used the background map and the no-focus shim described below. Metal shader translation used one
worker with background precompilation and pipeline caching disabled. This test does not cover a mid-game
switch during model restoration, exclusive modes, macOS fullscreen Spaces or persistence after restart.

## Original reproduction on int47

Start a private stage on display 0 with `-metal -windowed -displayindex 0 -w 1280 -h 720`. After the map loads, issue each row once in order. Wait for rendering to settle between rows. Check `sdl_displayindex`, `sdl_displayindex_fullscreen` and `mat_hidpi_info 100 100` after each row. Take an engine JPEG to check the real backbuffer.

| Command | Observed display | Window in points | Drawable in pixels | JPEG in pixels |
| --- | --- | --- | --- | --- |
| Start | 0 | 1280x720 | 1280x720 | 1280x720 |
| `mat_setvideomode 1280 720 0 0` | 0 | 1920x1200 | 1920x1200 | 1280x720 |
| `mat_setvideomode 1024 640 1 0` | 0 | 1024x640 | 1024x640 | 1024x640 |
| `sdl_displayindex 1; mat_hidpi 1; mat_setvideomode 1600 900 1 0` | 0 | 1600x900 | 1600x900 | 1600x900 |
| `mat_setvideomode 1920 1080 0 0` | 0 | 1920x1200 | 1920x1200 | 1920x1080 |

The last row should enter fullscreen on display 1. The preference read 1, but the active fullscreen index read 0. Cocoa also reported the Dell. In `CSDLMgr::SetWindowFullScreen`, a windowed resize records the new preference without moving the window. The next fullscreen call sees an unchanged preference and uses the current display. A fix needs to preserve manual window placement when the preference stays unchanged and use the destination scale for window sizing.

## Original test conditions

The table uses the first checkpoints from the menu run on `background01`. A second copy of the probe started during the last row because both the startup command and the map hook ran it. Its first step only queried state. Discard later interleaved results. The first fullscreen transition set SDL flags 0x20003005 and Cocoa reported a visible window on the active Space covering the entire Dell. Returning to windowed mode restored flags 0x20002004. The JPEGs matched all five backbuffers and contained nonuniform pixels.

The separate `bm_c1a0a` run captured a 1280x720 gameplay frame. The window reached 1920x1200, but the 290-second launch timeout expired before a fullscreen readback. A sample during the switch showed model data reads in `CMDLCache::RestoreMaterialSystemObjects`. Neither run showed a crash. Testing stopped early to reduce CPU use, before a restart, OpenGL or a confirmed Retina transition.

The no-focus shim keeps windows transparent, click-through and below the desktop. It blocks Cocoa's `toggleFullScreen:`. With `SDL_VIDEO_MAC_FULLSCREEN_SPACES=0`, SDL used desktop fullscreen and never called the blocked toggle. The test checked window geometry and game frames. It did not exercise native fullscreen Spaces, foreground visibility or exclusive display modes.

# Black Mesa display switching on macOS

On December 11, 2026, I tested the int47 arm64 Metal build on macOS 26.5.2. Display 0 was a 1920x1200 Dell U2412M. Display 1 was the built-in 3456x2234 Retina panel. Mirroring was off. Both runs used private game copies, the offline Steam stub and app ID 480.

## Reproduce the missed display selection

Start a private stage on display 0 with `-metal -windowed -displayindex 0 -w 1280 -h 720`. After the map loads, issue each row once in order. Wait for rendering to settle between rows. Check `sdl_displayindex`, `sdl_displayindex_fullscreen` and `mat_hidpi_info 100 100` after each row. Take an engine JPEG to check the real backbuffer.

| Command | Observed display | Window in points | Drawable in pixels | JPEG in pixels |
| --- | --- | --- | --- | --- |
| Start | 0 | 1280x720 | 1280x720 | 1280x720 |
| `mat_setvideomode 1280 720 0 0` | 0 | 1920x1200 | 1920x1200 | 1280x720 |
| `mat_setvideomode 1024 640 1 0` | 0 | 1024x640 | 1024x640 | 1024x640 |
| `sdl_displayindex 1; mat_hidpi 1; mat_setvideomode 1600 900 1 0` | 0 | 1600x900 | 1600x900 | 1600x900 |
| `mat_setvideomode 1920 1080 0 0` | 0 | 1920x1200 | 1920x1200 | 1920x1080 |

The last row should enter fullscreen on display 1. The preference read 1, but the active fullscreen index read 0. Cocoa also reported the Dell. In `CSDLMgr::SetWindowFullScreen`, a windowed resize records the new preference without moving the window. The next fullscreen call sees an unchanged preference and uses the current display. A fix needs to preserve manual window placement when the preference stays unchanged and use the destination scale for window sizing.

## What the tests covered

The table uses the first checkpoints from the menu run on `background01`. A second copy of the probe started during the last row because both the startup command and the map hook ran it. Its first step only queried state. Discard later interleaved results. The first fullscreen transition set SDL flags 0x20003005 and Cocoa reported a visible window on the active Space covering the entire Dell. Returning to windowed mode restored flags 0x20002004. The JPEGs matched all five backbuffers and contained nonuniform pixels.

The separate `bm_c1a0a` run captured a 1280x720 gameplay frame. The window reached 1920x1200, but the 290-second launch timeout expired before a fullscreen readback. A sample during the switch showed model data reads in `CMDLCache::RestoreMaterialSystemObjects`. Neither run showed a crash. Testing stopped early to reduce CPU use, before a restart, OpenGL or a confirmed Retina transition.

The no-focus shim keeps windows transparent, click-through and below the desktop. It blocks Cocoa's `toggleFullScreen:`. With `SDL_VIDEO_MAC_FULLSCREEN_SPACES=0`, SDL used desktop fullscreen and never called the blocked toggle. The test checked window geometry and game frames. It did not exercise native fullscreen Spaces, foreground visibility or exclusive display modes.

# Request from bms-render-r2 to bms-build: Valve's thirdparty/SDL2 headers were SDL 2.0.3

Retail libtogl.so `IDirect3DDevice9::CreateTexture` (0x2c430) calls `SDL_GetWindowWMInfo` after
`SDL_VERSION( &info.version )`, which stores the bytes 2, 0, 3 (`movb $0x2,-0x44(%ebp); movb $0x0,-0x43(%ebp);
movb $0x3,-0x42(%ebp)`), and its frame (0x5c, no stack protector) fits SDL 2.0.3's `SDL_SysWMinfo`, whose
union ends in `int dummy`. The build image's /usr/include/SDL2 (2.24.1, via image_env.sh's CPATH) pads the
union with `Uint8 dummy[64]`, so our copy gets a 0xac frame and a stack-protector canary (938 vs 927 bytes).
So Valve's `thirdparty/SDL2` (on every VPC include path, absent from the leak) held SDL 2.0.3 headers with a
configured Linux SDL_config.h (SDL_VIDEO_DRIVER_X11). The engine's sys_mainwind.cpp/sys_getmodes.cpp use
`SDL_VERSION` too, so they likely differ the same way. Suggested: put SDL 2.0.3's include/ (libsdl.org
release tarball) plus an X11-configured SDL_config.h in thirdparty/SDL2.

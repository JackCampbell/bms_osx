# Done in bms-render-r2: Valve's thirdparty/SDL2 headers were SDL 2.0.3

Retail libtogl.so `IDirect3DDevice9::CreateTexture` (0x2c430) stores `SDL_VERSION` as 2, 0, 3 before
`SDL_GetWindowWMInfo`, and its 0x5c frame (no stack protector) fits SDL 2.0.3's 16-byte X11 `SDL_SysWMinfo`. The
build image's /usr/include/SDL2 (2.24.1, via image_env.sh's CPATH) pads the union to 64 bytes.

bms-render-r2 added SDL 2.0.3's public headers to `thirdparty/SDL2/` (Valve's flat layout; libsdl.org release
tarball, zlib license, provenance in `thirdparty/SDL2/PROVENANCE.txt`) with an X11 `SDL_config.h` from SDL's
configure in the scout i386 image. Only `togl/togl.vpc` and `materialsystem/shaderapidx9/shaderapidx9.vpc` put the
directory on their include path; `vpc_scripts/source_video_base.vpc` no longer adds it for every SDL project, so
the other projects keep building against the image's 2.24 headers. The engine's `sys_mainwind.cpp` /
`sys_getmodes.cpp` also use `SDL_VERSION`; the engine lane can opt in with the same one-line VPC addition and
measure.

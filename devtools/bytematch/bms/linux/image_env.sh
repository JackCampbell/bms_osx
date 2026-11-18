# Sourced inside the scout image by build_in_image.sh and build_proj.sh before make.
#
# SDL2: Valve's tree had SDL2 headers in thirdparty/SDL2 (on the VPC include path); the leak and
# our tree don't. Use the image's libsdl2-dev 2.24.1 headers through CPATH, which changes neither
# the compile line nor DW_AT_producer. scout ships libsdl2-dev for amd64 only; its config header is
# architecture-neutral (identical to the i386 one in the Steam Runtime libsdl2-dev packages), so
# expose it to -m32 compiles too.
if [ -f /usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h ]; then
  mkdir -p /usr/include/i386-linux-gnu/SDL2
  cp /usr/include/x86_64-linux-gnu/SDL2/_real_SDL_config.h /usr/include/i386-linux-gnu/SDL2/
fi
export CPATH=/usr/include/SDL2
# -l<name> link inputs the image lacks as i386 dev symlinks (standins.sh syslib/), if mounted.
if [ -d /standins/syslib ]; then export LIBRARY_PATH=/standins/syslib; fi

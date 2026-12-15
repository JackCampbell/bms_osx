#!/bin/sh
# Build the headless retail shader compiler: fxcserver.exe + d3dx9_42 / D3DCompiler_42 (Aug 2009)
# in a Wine prefix with no display or audio driver. d3dx9_31 (Oct 2006) checks shaders retail built with
# the older 5.04.00.3900 compiler.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=${BMS_FXC_WORK:-/Volumes/Expansion/mac-ports/blackmesa-work/bms-r18-fxcsource}
REDIST=${BMS_DX_REDIST:-"$HOME/Library/Application Support/Steam/steamapps/common/Steamworks Shared/_CommonRedist/DirectX/Jun2010"}
mkdir -p "$WORK/bin" "$WORK/redist"
for cab in Aug2009_d3dx9_42_x86 Aug2009_D3DCompiler_42_x86 OCT2006_d3dx9_31_x86; do
    mkdir -p "$WORK/redist/$cab"
    tar -xf "$REDIST/$cab.cab" -C "$WORK/redist/$cab"
done
cp "$WORK/redist/Aug2009_d3dx9_42_x86/d3dx9_42.dll" "$WORK/redist/Aug2009_D3DCompiler_42_x86/D3DCompiler_42.dll" \
   "$WORK/redist/OCT2006_d3dx9_31_x86/d3dx9_31.dll" "$WORK/bin/"
# Retail Black Mesa's bin/d3dx9_42.dll is this same file.
(cd "$WORK/bin" && shasum -c <<SUMS
a173e7007e0f522d47eb97068df0ca43563b22bc  d3dx9_42.dll
38eef8d8917351ee9bdff2cc4fbfaefaa16b8231  D3DCompiler_42.dll
7d39afbf94675487a9ff7e41d2dbb8daedf7ad00  d3dx9_31.dll
SUMS
)
i686-w64-mingw32-gcc -O2 -Wall -static -o "$WORK/bin/fxcserver.exe" "$HERE/fxcserver.c"
python3 -c "
import subprocess, sys
sys.dont_write_bytecode = True
sys.path.insert(0, '$HERE')
import fxcclient
subprocess.run([str(fxcclient.WINE), 'wineboot', '-i'], env=fxcclient.wine_env(), check=True,
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
"
echo "compiler ready in $WORK"

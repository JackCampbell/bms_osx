#!/bin/bash
# Stage the x86 C compiler from Microsoft's Windows SDK 7.1 compiler update.
# https://www.microsoft.com/en-us/download/details.aspx?id=4422
set -euo pipefail
package=${1:?Pass the path to VC-Compiler-KB2519277.exe}
root=${BMS_WIN_TOOLCHAIN:-"$HOME/.cache/source-bytematch/toolchain/win32"}
dest="$root/jpeg-vc10-sp1"
sha=46497a249dac03f8a6d6b4f4a737546246752ca751ae16c34127a1d784232645
if [[ $(shasum -a 256 < "$package" | cut -d ' ' -f 1) != "$sha" ]]; then
    echo "Unexpected SHA-256 for the SDK compiler update" >&2
    exit 1
fi
if [[ -e "$dest" ]]; then
    echo "Compiler directory already exists at $dest" >&2
    exit 1
fi
mkdir -p "$root"
scratch=$(mktemp -d "$root/.jpeg-vc10.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
7z x -mmt1 -y "-o$scratch" "$package" vc_stdx86.cab vc_stdx86.msi >/dev/null
msiextract -C "$scratch" "$scratch/vc_stdx86.msi" >/dev/null
vs="$scratch/Program Files/Microsoft Visual Studio 10.0"
mkdir -p "$scratch/stage/bin/1033"
cp -R "$vs/VC/include" "$scratch/stage/"
cp "$vs/VC/bin/"{cl.exe,cl.exe.config,c1.dll,c2.dll} \
   "$vs/Common7/IDE/"mspdb*.dll "$scratch/Win/System/"{msvcr100,msvcp100}.dll "$scratch/stage/bin/"
cp "$vs/VC/bin/1033/clui.dll" "$scratch/stage/bin/1033/"
mv "$scratch/stage" "$dest"
echo "Staged VC10 SP1 for jpeglib in $dest"

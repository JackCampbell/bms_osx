#!/bin/bash
# Build Valve's VPC from the leak's external/vpc in the scout image (gcc-4.8 -m32, its own
# Makefile). Unlike the SDK 2013 devtools/bin/vpc_linux (Sep 2015), this generator honours
# $Create/UsePrecompiledHeader on POSIX: "Use" TUs compile with -include <pch> against a .gch
# (COMPILE_FILE_WITH_PCH in makefile_base_posix.mak), and static libraries get Valve's install
# path as GAMEOUTPUTFILE. File lists, defines and LIBFILES are otherwise identical.
#
# usage: build_vpc.sh      -> $TOOLS/vpc_linux_leak (prints the path)
# Env: SRC (tree), TOOLS (default /Volumes/Expansion/mac-ports/blackmesa-work/build/vpc), IMAGE.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
TOOLS=${TOOLS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/vpc}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
mkdir -p "$TOOLS"
rsync -a --delete --exclude obj "$SRC/external/vpc/" "$TOOLS/src/"
docker run --rm --platform linux/amd64 -v "$TOOLS/src":/vpc -w /vpc/utils/vpc "$IMAGE" bash -c '
  make -j4 CC_OVERRIDE="gcc-4.8 -m32" CPP_OVERRIDE="g++-4.8 -m32" obj/Linux/release/vpc > /vpc/build.log 2>&1' \
  || { tail -20 "$TOOLS/src/build.log" >&2; exit 1; }
cp "$TOOLS/src/utils/vpc/obj/Linux/release/vpc" "$TOOLS/vpc_linux_leak"
echo "$TOOLS/vpc_linux_leak"

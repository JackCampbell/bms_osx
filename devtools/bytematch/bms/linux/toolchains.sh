#!/bin/bash
# Stage the two older i386 compilers whose tags appear in retail .comment sections:
#   gcc-4.8.1-steamrt2  "Ubuntu 4.8.1-2ubuntu1~12.04+steamrt2+srt1": Crypto++ and video_services.
#                       Valve's repository no longer serves it. The Internet Archive keeps the 2018
#                       copies of the packages and of the scout i386 Packages index, whose SHA-256
#                       values are listed below.
#   gcc-4.6.3-precise   "Ubuntu/Linaro 4.6.3-1ubuntu5": stock Ubuntu 12.04, not the Steam Runtime
#                       rebuild; libogg, libvorbis and libedit. Hashes from the precise Packages index.
# libmpc2 (Ubuntu 12.04) is the math library both compilers need.
#
# usage: toolchains.sh [base]   (default /Volumes/Expansion/mac-ports/blackmesa-work/build/toolchains)
# Writes <base>/<name>/{debs,root,mounts.sh}. Each mounts.sh sets MOUNTS_<NAME> (GCC481, GCC463):
# docker -v arguments that put that compiler in place of the i386 scout image's gcc-4.8 or gcc-4.6.
set -euo pipefail
BASE=${1:-/Volumes/Expansion/mac-ports/blackmesa-work/build/toolchains}
IMAGE=${SCOUT_AMD64:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
WB=https://web.archive.org/web
RT=http://repo.steampowered.com/steamrt/pool/main/g/gcc-4.8
OLD=https://old-releases.ubuntu.com/ubuntu/pool/main
V481='4.8.1-2ubuntu1~12.04+steamrt2+srt1'
mkdir -p "$BASE"
BASE=$(cd "$BASE" && pwd)
packages=()
fetch() {  # dir url sha256
  local f="$1/debs/$(basename "$2")"
  mkdir -p "$1/debs"
  packages+=("debs/${f##*/}")
  if [ ! -f "$f" ]; then
    curl -sSfL --retry 3 --max-time 600 "$2" -o "$f.part"
    mv "$f.part" "$f"
  fi
  echo "$3  $f" | shasum -a 256 -c - > /dev/null || { echo "checksum mismatch: $f" >&2; rm -f "$f"; exit 1; }
}
unpack() {
  docker run --rm --platform linux/amd64 -v "$1":/tc "$IMAGE" bash -ec \
    'cd /tc && rm -rf root && mkdir root && for f; do dpkg -x "$f" root; done' bash "${packages[@]}"
  packages=()
}
# Keep paths with spaces as single mount arguments when the caller sources the array.
mounts() {
  local array=$1 root=$2 spec
  shift 2
  printf '%s=(' "$array"
  for spec; do
    [ -e "$root/${spec%%:*}" ] || { echo "missing compiler input: $spec" >&2; return 1; }
    printf ' -v %q\n' "$root/$spec:ro"
  done
  echo ')'
}
MPC="$OLD/m/mpclib/libmpc2_0.9-4_i386.deb 2a3495e067c81eca2e7498f528f14f72d4f33f2da5b749c40f28a6a8f3230023"

D="$BASE/gcc-4.8.1-steamrt2"
while read -r pkg ts sha; do
  fetch "$D" "$WB/${ts}id_/$RT/${pkg}_${V481}_i386.deb" "$sha"
done <<'LIST'
cpp-4.8 20180917235908 e542a372bb5ad1430d8890faeebdcdccf2478e96efdffd714806ae03bd83f64a
g++-4.8 20180917235758 2b79c37c47af88044dbbb8323e7ed82ca92ca5e53714361bc16e19dacf07e6a7
gcc-4.8 20180917235859 50df8e0549dc0bb0c18aa0ea5203827c9b9f19fbb9922e844eed456ef1807606
gcc-4.8-base 20180917235734 89cd844d5695386482d7fbc58d8452daf45fa563253b3d29be12224b95b12dbd
libgcc-4.8-dev 20180917235931 d845caede1281e814bb35005acd5469161e6d21552b9d27b2adea6f0017bfc08
libstdc++-4.8-dev 20180917235841 5eab16349e1dde42224d6f06663cda064742fb25348b9bee901e57c872d70e40
LIST
fetch "$D" $MPC
unpack "$D"
files=()
for t in cpp gcc g++ gcc-ar gcc-nm gcc-ranlib; do
  files+=("bin/$t-4.8:/usr/bin/$t-4.8")
done
mounts MOUNTS_GCC481 "$D/root/usr" "${files[@]}" \
  lib/gcc/i686-linux-gnu/4.8:/usr/lib/gcc/i686-linux-gnu/4.8 \
  include/c++/4.8:/usr/include/c++/4.8 \
  include/i386-linux-gnu/c++/4.8:/usr/include/i386-linux-gnu/c++/4.8 \
  lib/i386-linux-gnu/libmpc.so.2.0.0:/usr/lib/i386-linux-gnu/libmpc.so.2 > "$D/mounts.tmp"
mv "$D/mounts.tmp" "$D/mounts.sh"

D="$BASE/gcc-4.6.3-precise"
while read -r pkg sha; do
  fetch "$D" "$OLD/g/gcc-4.6/${pkg}_4.6.3-1ubuntu5_i386.deb" "$sha"
done <<'LIST'
cpp-4.6 7b95f7e2b007a23a30aea88fe295fc1cbbf8b66a2aa22b2672089f443f24a0cd
gcc-4.6 d80505adfa1f2d449529ae11cc946d91894b30d582dd8f1754cc1bf73a4ab5b8
gcc-4.6-base e65b41c345c5d7501b9ad3d630a530b84666df7cdbe68dc4a9fb0873add3dd04
LIST
fetch "$D" $MPC
unpack "$D"
mounts MOUNTS_GCC463 "$D/root/usr" \
  bin/gcc-4.6:/usr/bin/gcc-4.6 bin/cpp-4.6:/usr/bin/cpp-4.6 \
  lib/gcc/i686-linux-gnu/4.6:/usr/lib/gcc/i686-linux-gnu/4.6 \
  lib/i386-linux-gnu/libmpc.so.2.0.0:/usr/lib/i386-linux-gnu/libmpc.so.2 > "$D/mounts.tmp"
mv "$D/mounts.tmp" "$D/mounts.sh"
echo "staged $BASE/gcc-4.8.1-steamrt2 and $BASE/gcc-4.6.3-precise"

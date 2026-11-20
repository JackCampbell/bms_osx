#!/bin/bash
# Compile one TU of another lane's tree (mounted read-only) with a flags file, optional header
# replacements and extra gcc flags; for inline-budget probes in TUs this lane doesn't own.
# usage: xtu.sh <tree> <src rel path> <flags file> <tag> [hdr=alt ...] [-- extra gcc flags]
#   flags file: the compile command up to (not including) -o/-c, e.g. ccl-world-b's client_cflags.txt
#   hdr=alt: bind <alt> over <tree>/<hdr> (both paths; hdr relative to the tree)
# Output: obj_logs/xtu/<tag>/<basename>.o plus any dumps. Env: IMAGE (default amd64 scout, as the
# client lanes use), CDIR (compile dir, default the source's dir), PRE (extra flags before the
# extra ones, e.g. "-include cbase.h").
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
TREE=$(cd "$1" && pwd); REL=$2; FL=$3; T=$4; shift 4
MNT=(-v "$TREE":/workspace/src:ro)
while [ $# -gt 0 ] && [ "$1" != -- ]; do
  h=${1%%=*}; a=${1#*=}; a=$(cd "$(dirname "$a")" && pwd)/$(basename "$a")
  MNT+=(-v "$a":/workspace/src/"$h":ro); shift
done
[ "${1:-}" = -- ] && shift
OUT=$SRC/obj_logs/xtu/$T; mkdir -p "$OUT"
b=$(basename "${REL%.*}")
CDIR=${CDIR:-$(dirname "$REL")}
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-xtu-$T-$$" "${MNT[@]}" -v "$OUT":/out "$IMAGE" bash -c \
  "cd /workspace/src/$CDIR && $(cat "$FL") ${PRE:-} $* -dumpdir /out/ -o /out/$b.o -c /workspace/src/$REL" 2>&1 | grep -E 'error' | head -10 || true
ls -la "$OUT/$b.o" | awk '{print $5, $NF}'

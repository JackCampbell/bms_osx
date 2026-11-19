#!/bin/bash
# Frozen source snapshot of a lane head for cvvar.sh: git archive of <commit> plus the generated
# makefiles (git-ignored) copied from the lane's worktree.
# usage: cvsnap.sh <snapdir> <name> <commit> <lane worktree> <makefile rel path>...
set -euo pipefail
S=$1; N=$2; C=$3; WT=$4; shift 4
SRC=$(cd "$(dirname "$0")/../../../.." && pwd)
[ -e "$S/$N" ] && { echo "$S/$N exists" >&2; exit 1; }
mkdir -p "$S/$N"
git -C "$SRC" archive "$C" | tar -x -C "$S/$N"
for m in "$@"; do cp "$WT/$m" "$S/$N/$m"; done
echo "$N $(git -C "$SRC" rev-parse --short "$C") $(date +%T) $*" >> "$S/SNAPSHOTS.txt"

#!/bin/bash
# Working-tree overlay of the other lanes' headers the engine_srv numbers are measured with (none
# of it is committed here): public/ and common/ from bms-headers, the tier header dirs from
# bms-tier, bms-headers' tier1.h request, the Steamworks 1.52 headers (steamworks152.py) and
# this lane's remaining request patches. Refs default to the heads measured last; override with
# HEADERS=<ref> TIER=<ref>.
# usage: overlay.sh        apply
#        overlay.sh -R     restore public/ and common/ to HEAD
cd "$(dirname "$0")/../../../.."
HEADERS=${HEADERS:-0807fcd0}
TIER=${TIER:-5cda2acc}
if [ "${1:-}" = -R ]; then
  git restore --source=HEAD --worktree -- public common && git clean -fdq -- public common
  echo "public/ and common/ restored to HEAD"; exit
fi
git restore --source="$HEADERS" --worktree -- public common
git restore --source="$TIER" --worktree -- public/tier0 public/tier1 public/mathlib public/vstdlib
git show "$HEADERS:devtools/bytematch/bms/requests/headers-appsystem-tier1.patch" | git apply -
python3 devtools/bytematch/bms/engine/steamworks152.py
for p in devtools/bytematch/bms/requests/engine-steamworks152-*.patch devtools/bytematch/bms/requests/engine-csgo-*.patch; do git apply "$p"; done
echo "overlay: bms-headers $HEADERS, bms-tier $TIER"

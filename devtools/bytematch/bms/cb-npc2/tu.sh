#!/bin/bash
# Compile game/server/bms TUs with the server project's flags and match them against retail.
#
# usage: tu.sh [-v] <name> [<name> ...]     name: npc_leech or npc_leech.cpp
#   -v   list every function (status, ours/retail size) instead of only the summary
# Objects: game/server/obj_npc2/<name>.o; JSON per TU: obj_logs/npc2/<name>.json.
# Env: JOBS (parallel compiles, default 4), CPUS (docker CPU cap, default 2), RETAIL, PY, EXTRA (extra compiler flags).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
# FASTAS=1: amd64 scout cc1plus (Rosetta, not qemu) with the i386 image's as 2.22; same objects, 3-4x faster
FASTMOUNTS=()
if [ "${FASTAS:-0}" = 1 ]; then
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  FASTMOUNTS=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
RETAIL=${RETAIL:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so}
PY=${PY:-$TREE/devtools/bytematch/.venv-bms/bin/python}
[ -x "$PY" ] || PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python
VERBOSE=0
[ "${1:-}" = "-v" ] && { VERBOSE=1; shift; }
OBJ=$TREE/game/server/obj_npc2; LOG=$TREE/obj_logs/npc2
mkdir -p "$OBJ" "$LOG"
CMD=$(cat "$HERE/compile_cmd.txt")
[ -n "${EXTRA:-}" ] && CMD="$CMD $EXTRA"   # extra compiler flags, e.g. EXTRA=-fdump-ipa-inline
script=$LOG/compile.$$.sh   # per run, so concurrent tu.sh runs don't overwrite each other
echo 'cd /workspace/src/game/server' > "$script"
names=()
for n in "$@"; do
  n=${n%.cpp}; n=${n##*/}; names+=("$n")
  c=${CMD//@OBJ@//workspace/src/game/server/obj_npc2/$n.o}
  c=${c//@SRC@//workspace/src/game/server/bms/$n.cpp}
  echo "( $c > /workspace/src/obj_logs/npc2/$n.err 2>&1 || echo FAIL $n )" >> "$script"
done
# measurement-only header overlays (see overlay/README.md), mounted over the tree
mounts=(); created=()
# overlay-patches/*.patch and the pending request patches of this lane and the server lane
# apply to the current tree files; patches the tree already contains are skipped
PATCHED=$LOG/overlay-patched.$$
rm -rf "$PATCHED"; mkdir -p "$PATCHED"
trap 'rm -rf "$PATCHED" "$script"' EXIT
if [ "${NO_OVERLAY:-0}" != 1 ]; then
  for p in "$HERE"/overlay-patches/*.patch "$HERE"/../requests/cb-ai-*.patch "$HERE"/../requests/cb-npc2-*.patch "$HERE"/../requests/server-r2-*.patch; do
    [ -e "$p" ] || continue
    grep -qxF "$(basename "$p")" "$HERE/overlay-skip.txt" 2>/dev/null && continue
    git -C "$TREE" apply --reverse --check "$p" 2>/dev/null && continue
    for f in $(grep -E '^\+\+\+ b/' "$p" | sed -E 's#^\+\+\+ b/##; s#	.*##'); do
      src=$TREE/$f; [ -e "$LOG/overlay-lanes/$f" ] && [ ! -e "$src" ] && src=$LOG/overlay-lanes/$f
      mkdir -p "$PATCHED/$(dirname "$f")"
      [ -e "$PATCHED/$f" ] || [ ! -e "$src" ] || cp "$src" "$PATCHED/$f"
    done
    patch -s -N -f -p1 -d "$PATCHED" -i "$p" </dev/null || echo "overlay patch failed: $p" >&2
  done
  find "$PATCHED" -name '*.orig' -delete
  for root in "$HERE/overlay" "$PATCHED" "$LOG/overlay-lanes"; do
    [ -d "$root" ] || continue
    while IFS= read -r f; do
      rel=${f#$root/}
      [ "$root" != "$HERE/overlay" ] && [ -e "$HERE/overlay/$rel" ] && continue
      [ "$root" = "$LOG/overlay-lanes" ] && [ -e "$PATCHED/$rel" ] && continue
      [ -e "$TREE/$rel" ] || created+=("$rel")
      mounts+=(-v "$f:/workspace/src/$rel:ro")
    done < <(find "$root" -type f ! -name README.md)
  done
fi
docker run --rm --cpus "${CPUS:-2}" --name "cbnpc2-tu-$$" --platform linux/amd64 -v "$TREE":/workspace/src ${mounts[@]+"${mounts[@]}"} ${FASTMOUNTS[@]+"${FASTMOUNTS[@]}"} "$IMAGE" \
  bash -c "cat /workspace/src/obj_logs/npc2/compile.$$.sh | xargs -d '\n' -P ${JOBS:-4} -I{} bash -c '{}'"
# docker leaves empty mount points on the host for overlay files the tree doesn't have
for rel in ${created[@]+"${created[@]}"}; do
  rm -f "$TREE/$rel"; d=$(dirname "$rel")
  while [ "$d" != . ] && rmdir "$TREE/$d" 2>/dev/null; do d=$(dirname "$d"); done
done
for n in "${names[@]}"; do
  if grep -q ' error' "$LOG/$n.err"; then
    echo "== $n: compile errors"; grep -E 'error' "$LOG/$n.err" | head -${ERRS:-15}; continue
  fi
  "$PY" "$HERE/clonefix.py" "$OBJ/$n.o"
  printf '%-28s ' "$n"
  "$PY" "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$LOG/$n.json" "$RETAIL" "$OBJ/$n.o" | head -1
  if [ $VERBOSE = 1 ]; then "$PY" "$HERE/fnlist.py" "$LOG/$n.json"; fi
done

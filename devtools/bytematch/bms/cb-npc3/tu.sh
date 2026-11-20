#!/bin/bash
# Compile game/server/bms TUs with the server project's flags and match them against retail.
#
# usage: tu.sh [-v] <name> [<name> ...]     name: npc_leech or npc_leech.cpp
#   -v   list every function (status, ours/retail size) instead of only the summary
# Objects: game/server/obj_npc3/<name>.o; JSON per TU: obj_logs/npc3/<name>.json.
# Env: JOBS (parallel compiles, default 2), FASTAS (1=amd64 gcc -S + i386 as, default 1; 0=i386 gcc), RETAIL, PY, FNM_OVERRIDE (matcher), EXTRA (extra compiler flags, diagnostics only).
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
FASTAS=${FASTAS:-1}
IMAGE_I386=${IMAGE_I386:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
IMAGE_AMD64=${IMAGE_AMD64:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
IMAGE=${IMAGE:-$IMAGE_I386}
RETAIL=${RETAIL:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so}
PY=${PY:-$TREE/devtools/bytematch/.venv-bms/bin/python}
[ -x "$PY" ] || PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python
# strict matcher (strict_exact: call/data targets and literals checked)
FNM=$HERE/../linux/fnmatch_named.py
grep -q 'def strict_exact' "$FNM" || FNM=$TREE/obj_logs/npc3/fnmatch_named_strict.py
FNM=${FNM_OVERRIDE:-$FNM}
VERBOSE=0
[ "${1:-}" = "-v" ] && { VERBOSE=1; shift; }
OBJ=$TREE/game/server/obj_npc3; LOG=$TREE/obj_logs/npc3
mkdir -p "$OBJ" "$LOG"
CMD=$(cat "$HERE/compile_cmd.txt")
script=$LOG/compile.sh
echo 'cd /workspace/src/game/server' > "$script"
names=()
I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
USE_I386AS=0
[ "$FASTAS" = 1 ] && [ -x "$I386AS/as" ] && USE_I386AS=1
for n in "$@"; do
  n=${n%.cpp}; n=${n##*/}; names+=("$n")
  if [ "$FASTAS" = 1 ] && [ "$USE_I386AS" = 0 ]; then
    c=${CMD//@OBJ@//workspace/src/game/server/obj_npc3/$n.s}
    c=${c//@SRC@//workspace/src/game/server/bms/$n.cpp}
    c=${c/ -c / -S }
    echo "( rm -f /workspace/src/game/server/obj_npc3/$n.o /workspace/src/game/server/obj_npc3/$n.s; $c ${EXTRA:-} > /workspace/src/obj_logs/npc3/$n.err 2>&1 || { rm -f /workspace/src/game/server/obj_npc3/$n.s; echo FAIL $n; } )" >> "$script"
  else
    c=${CMD//@OBJ@//workspace/src/game/server/obj_npc3/$n.o}
    c=${c//@SRC@//workspace/src/game/server/bms/$n.cpp}
    echo "( rm -f /workspace/src/game/server/obj_npc3/$n.o; $c ${EXTRA:-} > /workspace/src/obj_logs/npc3/$n.err 2>&1 || echo FAIL $n )" >> "$script"
  fi
done
# measurement-only header overlays (see overlay/README.md), mounted over the tree
mounts=(); created=()
# overlay-patches/*.patch and the pending request patches of this lane and the server lane
# apply to the current tree files; patches the tree already contains are skipped
PATCHED=$LOG/overlay-patched
rm -rf "$PATCHED"; mkdir -p "$PATCHED"
if [ "${NO_OVERLAY:-1}" != 1 ]; then
  for p in "$HERE"/overlay-patches/*.patch "$HERE"/../requests/cb-ai-*.patch "$HERE"/../requests/cb-npc2-*.patch "$HERE"/../requests/cb-npc3-*.patch "$HERE"/../requests/server-r2-*.patch; do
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
CCIMAGE=$IMAGE
[ "$FASTAS" = 1 ] && CCIMAGE=$IMAGE_AMD64
[ -f "$HERE/../linux/fake_cpuinfo" ] && mounts+=(-v "$HERE/../linux/fake_cpuinfo:/proc/cpuinfo:ro")
as_env=()
if [ "$USE_I386AS" = 1 ]; then
  mounts+=(-v "$I386AS:/i386as:ro")
  as_env+=(-e COMPILER_PATH=/i386as)
fi
docker run --rm --cpus ${CPUS:-2} --name bms-cbn3-tu-$$ --platform linux/amd64 -v "$TREE":/workspace/src ${mounts[@]+"${mounts[@]}"} ${as_env[@]+"${as_env[@]}"} "$CCIMAGE" \
  bash -c "cat /workspace/src/obj_logs/npc3/compile.sh | xargs -d '\n' -P ${JOBS:-2} -I{} bash -c '{}'"
if [ "$FASTAS" = 1 ] && [ "$USE_I386AS" = 0 ]; then
  docker run --rm --cpus ${CPUS:-2} --name bms-cbn3-tuas-$$ --platform linux/amd64 -v "$OBJ":/out -w /out "$IMAGE_I386" \
    bash -c 'for n in "$@"; do [ -s "$n.s" ] && as --32 -o "$n.o" "$n.s" && rm -f "$n.s"; done; true' _ "${names[@]}"
fi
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
  "$PY" "$FNM" --quiet --no-search --json "$LOG/$n.json" "$RETAIL" "$OBJ/$n.o" | head -1
  if [ $VERBOSE = 1 ]; then "$PY" "$HERE/fnlist.py" "$LOG/$n.json"; fi
done

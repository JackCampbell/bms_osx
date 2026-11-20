#!/bin/bash
# Recompile server TUs from this checkout with the commands logged by a full build, then compare
# them with that build's matcher result.
# usage: retu.sh <base-variant> <new-variant> <tu.cpp> [...]
#   Commands come from a complete full-build log (CMDLOG, default obj_logs/server_cmds.log), objects go to
#   game/server/obj_<new>/, results to obj_logs/res/<new>.json, compared with the same objects of
#   game/server/obj_<base>/ measured alone (obj_logs/res/<new>.base.json; COMDAT attribution differs
#   between whole-directory and subset runs).
# Env: JOBS (parallel compiles, default 2), CPUS (docker --cpus, default 2), LIST=1 (cmpres --list),
#      EXTRA (extra g++ flags appended to every command, e.g. -DHL2_EPISODIC),
#      FAST=1 (cc1plus in the amd64 scout image, then the i386 image's as: same objects, ~3x faster).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
BASE=$1; NEW=$2; shift 2
LOG=${CMDLOG:-$SRC/obj_logs/server_cmds.log}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so
mkdir -p "$SRC/game/server/obj_$NEW" "$SRC/obj_logs/res"
cmds=$SRC/obj_logs/retu_$$.cmds
: > "$cmds"
objs=(); bobjs=()
for tu in "$@"; do
  tu=$(basename "$tu")
  line=$(grep -E "^echo \"---- $tu ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; //')
  [ -z "$line" ] && { echo "no command for $tu" >&2; exit 1; }
  line=$(echo "$line" | sed -E "s#\./obj_[A-Za-z0-9_-]+#./obj_$NEW#; s#obj_[A-Za-z0-9_-]+/#obj_$NEW/#g")
  [ -n "${FAST:-}" ] && line=$(echo "$line" | sed -E 's#( -o obj_[^ ]+)\.o -c #\1.s -S #')
  echo "cd /workspace/src/game/server && $line ${EXTRA:-}" >> "$cmds"
  objs+=("$SRC/game/server/obj_$NEW/${tu%.*}.o"); bobjs+=("$SRC/game/server/obj_$BASE/${tu%.*}.o")
done
docker rm -f "sr2-retu-$NEW" >/dev/null 2>&1 || true
CCIMAGE=$IMAGE
[ -n "${FAST:-}" ] && CCIMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
docker run --rm --cpus "${CPUS:-2}" --name "sr2-retu-$NEW" --platform linux/amd64 -v "$SRC":/workspace/src -v "$HERE/../linux/fake_cpuinfo":/proc/cpuinfo:ro "$CCIMAGE" \
  bash -c "tr '\n' '\0' < /workspace/src/obj_logs/retu_$$.cmds | xargs -0 -P ${JOBS:-2} -I{} bash -c '{}' 2>&1 | grep -E 'error|Error' | head -20" || true
rm -f "$cmds"
if [ -n "${FAST:-}" ]; then
  docker run --rm --cpus "${CPUS:-2}" --name "sr2-retu-as-$NEW" --platform linux/amd64 -v "$SRC/game/server/obj_$NEW":/out -w /out "$IMAGE" \
    bash -c 'for s in *.s; do [ -f "$s" ] && as --32 -o "${s%.s}.o" "$s" && rm -f "$s"; done; true'
fi
keep=(); bkeep=()
for i in "${!objs[@]}"; do
  if [ -f "${objs[$i]}" ]; then keep+=("${objs[$i]}"); bkeep+=("${bobjs[$i]}"); else echo "missing ${objs[$i]##*/}" >&2; fi
done
objs=("${keep[@]}"); bobjs=("${bkeep[@]}")
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search \
  --json "$SRC/obj_logs/res/$NEW.json" "$RETAIL" "${objs[@]}" | head -1
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search \
  --json "$SRC/obj_logs/res/$NEW.base.json" "$RETAIL" "${bobjs[@]}" > /dev/null
python3 "$HERE/cmpres.py" "$SRC/obj_logs/res/$NEW.base.json" "$SRC/obj_logs/res/$NEW.json" ${LIST:+--list}

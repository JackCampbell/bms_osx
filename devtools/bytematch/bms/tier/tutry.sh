#!/bin/bash
# Compile one TU with the compile line a build variant's log recorded, optionally from another
# source file (bind-mounted read-only over the original), with extra gcc flags; then match it
# against every retail _srv module and check its .text order (tuorder.py).
# usage: tutry.sh <variant> <src rel path> <tag> [alt source] [-- extra gcc flags]
# Output: obj_logs/tu/<tag>.o and <tag>_<module>.json. Env: IMAGE, MODS (regex on module names,
# default all _srv modules), LOG (build log with the compile line), ORDER (module for the order check, default scenefilecache_srv).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
B=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
V=$1; REL=$2; T=$3; shift 3
ALT=; [ $# -gt 0 ] && [ "$1" != -- ] && { ALT=$1; shift; }
[ "${1:-}" = -- ] && shift
XF="$*"
proj=${REL%%/*}
LOG=${LOG:-$SRC/obj_logs/build_${proj}_$V.log}
line=$(grep -m1 -- "-c /workspace/src/$REL *$" "$LOG" | sed -E 's/^echo "[^"]*"; //; s/^mkdir -p [^&]*&& //')
[ -n "$line" ] || { echo "no compile line for $REL in $LOG" >&2; exit 1; }
D=$SRC/obj_logs/tu; mkdir -p "$D"
line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ -o [^ ]+ # -o /out/$T.o #")
MNT=(-v "$SRC":/workspace/src -v "$D":/out)
[ -n "$ALT" ] && MNT+=(-v "$(cd "$(dirname "$ALT")" && pwd)/$(basename "$ALT")":/workspace/src/$REL:ro)
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-tu-$T-$$" "${MNT[@]}" -w "/workspace/src/$proj" "$IMAGE" \
  bash -c "cd /out && $line $XF" 2>&1 | grep -E "error|Error" | head -20 || true
[ -f "$D/$T.o" ] || exit 1
mods=$(ls $B/bin/*_srv.so $B/bms/bin/server_srv.so | grep -E "${MODS:-.}")
for so in $mods; do
  m=$(basename "$so" .so)
  "$PY" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search --json "$D/${T}_$m.json" "$so" "$D/$T.o" > /dev/null &
done
wait
for so in $mods; do
  m=$(basename "$so" .so)
  "$PY" - "$D/${T}_$m.json" "$m" <<'EOF'
import json, sys
r = json.load(open(sys.argv[1]))
if not r:
    sys.exit()
ex = [x for x in r if x['status'] == 'exact']
miss = [x['name'] for x in r if x['status'] != 'exact']
print(f"  {sys.argv[2]:28s} {len(ex)}/{len(r)}  miss: {' '.join(miss)[:300]}")
EOF
done
"$PY" "$HERE/tuorder.py" "$B/bin/${ORDER:-scenefilecache_srv}.so" "$D/$T.o" $([ -n "${VERBOSE:-}" ] || echo -q)

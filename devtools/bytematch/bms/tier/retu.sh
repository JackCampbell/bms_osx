#!/bin/bash
# Recompile TUs in place (into <proj>/obj_<variant>/) with the command logged by build_tier.sh,
# then print the matcher line for those objects.
# usage: retu.sh <proj> <variant> <tu.cpp> [...]
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
P=$1; V=$2; shift 2
LOG=$SRC/obj_logs/build_$(echo $P | tr / _)_$V.log
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
case $P in
  tier0) SO=libtier0_srv.so ;; vstdlib) SO=libvstdlib_srv.so ;; *) SO=${SO:-engine_srv.so} ;;
esac
script=$SRC/obj_logs/retu_$$.sh
: > "$script"
objs=()
for tu in "$@"; do
  line=$(grep -E "^echo \"---- $tu ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; //')
  [ -z "$line" ] && { echo "no command for $tu" >&2; exit 1; }
  echo "cd /workspace/src/$P && $line" >> "$script"
  objs+=("$SRC/$P/obj_$V/${tu%.*}.o")
done
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-retu-$$" -v "$SRC":/workspace/src "$IMAGE" bash "/workspace/src/obj_logs/retu_$$.sh" 2>&1 \
  | grep -E 'error' | head -5 || true
rm -f "$script"
"$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search \
  /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$SO "${objs[@]}" | head -1

#!/bin/bash
# Recompile one TU with extra compiler flags per trial and print the matcher line for each.
# usage: tryflags.sh <proj> <variant> <tu.cpp> "<flags 1>" ["<flags 2>" ...]
# Objects go to /tmp-like obj_logs/try/<n>.o; the variant's object is left untouched.
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
P=$1; V=$2; TU=$3; shift 3
LOG=$SRC/obj_logs/build_$(echo $P | tr / _)_$V.log
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
case $P in tier0) SO=libtier0_srv.so ;; vstdlib) SO=libvstdlib_srv.so ;; *) SO=${SO:-engine_srv.so} ;; esac
line=$(grep -E "^echo \"---- $TU ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; //')
mkdir -p "$SRC/obj_logs/try"
script=$SRC/obj_logs/try/run.sh; : > "$script"
i=0
for f in "$@"; do
  out=/workspace/src/obj_logs/try/$i.o
  echo "cd /workspace/src/$P && $(echo "$line" | sed -E "s# -o [^ ]+\.o# -o $out#") $f" >> "$script"
  i=$((i+1))
done
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-flags-$$" -v "$SRC":/workspace/src "$IMAGE" bash -c "cat /workspace/src/obj_logs/try/run.sh | xargs -P 2 -I{} bash -c '{}'" 2>&1 | grep -E 'error' | head -5
i=0
for f in "$@"; do
  printf '%-40s ' "$f"
  "$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/linux/fnmatch_named.py" --quiet --no-search \
    /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$SO "$SRC/obj_logs/try/$i.o" | head -1 | cut -c1-90
  i=$((i+1))
done

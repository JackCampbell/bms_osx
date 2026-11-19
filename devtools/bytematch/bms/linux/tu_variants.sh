#!/bin/bash
# Recompile selected TUs from a build log with flag variants and match each against retail.
#
# usage: tu_variants.sh <src_root> <build.log> <retail.so> "<tu1.cpp tu2.cpp ...>" "<variant flags>" ["<variant flags>" ...]
# Each variant string is appended to the logged compile command (later flags win).
# Prints one matcher summary line per variant.
set -euo pipefail
SRC=$1; LOG=$2; RETAIL=$3; TUS=$4; shift 4
HERE=$(cd "$(dirname "$0")" && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
OUT=$(mktemp -d /tmp/tuvar.XXXX)
i=0
for v in "$@"; do
  i=$((i+1))
  script="$OUT/v$i.sh"
  echo "set -e; mkdir -p /out/v$i" > "$script"
  for tu in $TUS; do
    line=$(grep -E "^echo \"---- $tu ----\"" "$LOG" | head -1 | sed -E 's/^echo "[^"]*"; mkdir -p [^ ]+ && //')
    [ -z "$line" ] && { echo "no command for $tu" >&2; continue; }
    dir=$(echo "$line" | grep -oE '\-c /workspace/src/[^ ]+' | sed -E 's/^-c //; s|/[^/]+$||')
    obj=${tu%.*}.o
    line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ -o [^ ]+ -c # -o /out/v$i/$obj -c #")
    echo "cd $(echo "$line" | grep -oE 'PROJECTDIR=[^ ]+' | cut -d= -f2) && $line $v" >> "$script"
  done
done
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" -v "$SRC":/workspace/src -v "$OUT":/out "$IMAGE" \
  bash -c "for s in /out/v*.sh; do bash \$s 2>&1 | grep -E ' error' | head -3 || true; done" >&2
i=0
for v in "$@"; do
  i=$((i+1))
  printf '%-60s ' "${v:-<none>}"
  "${PY:-$HERE/../../.venv-bms/bin/python}" "$HERE/fnmatch_named.py" --quiet --no-search "$RETAIL" "$OUT/v$i" | head -1
done
rm -rf "$OUT"

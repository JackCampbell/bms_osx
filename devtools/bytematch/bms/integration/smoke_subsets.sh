#!/bin/bash
# Smoke runs with subsets of our linked _srv modules swapped into the retail dedicated server.
#   smoke_subsets.sh <variant> <tag>=<file>[,<file>...] ...
# Files are basenames from obj_bms/<variant>/smoke/override-all (written by report.py --smoke).
# Runs P (default 3) at a time; one line per run: tag verdict failure.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
VAR=${1:?usage: smoke_subsets.sh <variant> tag=file,file ...}
shift
V=${OUT:-$SRC/obj_bms}/$VAR/smoke
[ -d "$V/override-all" ] || { echo "missing $V/override-all" >&2; exit 1; }

one() {
	local tag=${1%%=*} files=${1#*=} d rd
	d=$V/override-$tag
	rd=$V/run-$tag
	rm -rf "$d" "$rd"
	mkdir -p "$d"
	for f in ${files//,/ }; do cp -p "$V/override-all/$f" "$d/"; done
	sh "$SRC/devtools/bytematch/bms/smoke/smoke.sh" --override "$d" --out "$rd" > "$rd.log" 2>&1 || true
	python3 - "$tag" "$rd/result.json" <<'EOF'
import json, sys
tag, p = sys.argv[1:]
try:
    r = json.load(open(p))
    bt = r.get('backtrace') or []
    print('%s %s %s%s' % (tag, r.get('verdict'), r.get('failure') or '', (' | ' + bt[0][:160]) if bt else ''))
except OSError:
    print('%s no-result' % tag)
EOF
}
export -f one
export V SRC
printf '%s\n' "$@" | xargs -P "${P:-3}" -I{} bash -c 'one "$1"' _ {}

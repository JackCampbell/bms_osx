#!/bin/bash
# One command: build, link and strip every in-scope module (or the given ones), run the matcher
# against the named retail modules and compare the linked files with retail.
#
# usage: tree_report.sh <variant> [id ...]
#   tree_report.sh r3                 whole tree -> devtools/bytematch/bms/reports/linux.md
#   tree_report.sh r3 engine_srv      lane mode: one module (incremental make), rows printed only
#   tree_report.sh r3 --game-only     playable game modules, per-module JSON in $OUT/r3/res
# Env: JOBS (make -j and parallel matcher runs, default 4), NO_BUILD=1 (report on existing objects),
#      SMOKE=1|each (headless dedicated-server run with the linked _srv modules, see report.py),
#      FNMATCH_FLAGS (diagnostics only: e.g. "--no-check-literals --no-check-targets"; the default
#      metric checks call/data targets and literals and matches the COMDAT copy each module's link kept),
#      plus build_tree.sh's ARCH/EXTRA/TARGET/OUT/STANDINS. Stand-ins and makefiles must exist
#      (standins.sh, gen_makefiles.sh).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
PY=${PY:-$HERE/../../.venv-bms/bin/python}
VAR=${1:?usage: tree_report.sh <variant> [id ...]}
[ "${NO_BUILD:-0}" = 1 ] || "$HERE/build_tree.sh" "$@"
"$PY" "$HERE/report.py" --jobs "${JOBS:-4}" "$@"

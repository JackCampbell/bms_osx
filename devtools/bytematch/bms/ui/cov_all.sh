#!/bin/bash
# Module coverage (coverage.py) of every UI module from the match_ui.sh results of variant <var>.
# usage: cov_all.sh <var>
HERE=$(cd "$(dirname "$0")" && pwd)
V=$1
L=${SRC:-$(cd "$HERE/../../../.." && pwd)}
RES=${RES:-$L/obj_logs/res}
PYBIN=${PY:-$HERE/../../.venv-bms/bin/python}
cd "$RES"
for m in vgui2 vguimatsurface GameUI ServerBrowser inputsystem GameUI2 BlackMesaUI; do
  f=$(ls ${V}_*.json 2>/dev/null | grep -v '_hi.json' | grep -E "^${V}_(${m}|[a-z_]+_in_${m})\.json$")
  [ -n "$f" ] || continue
  printf '%-16s ' "$m"; "$PYBIN" "$HERE/coverage.py" "$m" $f | sed "s/^$m: //"
done

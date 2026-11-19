#!/bin/bash
# run.sh name... : compile variants (2 at a time), then distance
cd "$(dirname "$0")"
printf '%s\n' "$@" | xargs -P 2 -I{} python3 try.py {} v{}.txt
objs=(); for n in "$@"; do [ -f v_$n.o ] && objs+=(v_$n.o); done
../../devtools/bytematch/.venv-bms/bin/python dist.py ${DV:+-v} ${DF:+-f "$DF"} "${objs[@]}"

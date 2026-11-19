#!/bin/bash
# Recompile TU 294 and compare the TakeDamage hook (size, differing lines, per-call segments).
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
PY=$TREE/devtools/bytematch/.venv-bms/bin/python
S=${S:-/Volumes/Storage/sco/bms-survey/ccl-world-a-scratch/s7}
cd "$TREE" && "$HERE/cc.sh" game/client/bms/init_0294.cpp || exit 1
"$PY" "$HERE/diffsum.py" game/client/obj_ccl/init_0294.o TakeDamage 0x433490
(cd "$HERE" && "$PY" dumpfn.py "$TREE/game/client/obj_ccl/init_0294.o" TakeDamage 0x433490 "$S/td" ; [ -z "$SEGS" ] || "$PY" segs.py "$S/td")

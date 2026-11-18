#!/bin/bash
# Side-by-side diff of one function (our obj_cbw object vs retail), differing lines only.
# usage: fd.sh <tu basename> <mangled-name regex> [max lines] [all]
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
SO=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so
P=${P:-/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python}
cd "$TREE/devtools/bytematch/bms/linux"
out=$("$P" fndiff.py "$SO" "$TREE/game/server/obj_${VAR:-cbw}/$1.o" "$2" "${3:-400}")
if [ "$4" = all ]; then echo "$out"; else echo "$out" | grep -E '^(==|\*)' | grep -vE '^\* (call|add ebx|lea e.x, \[ebx|mov e.x, dword ptr \[ebx)' | head -${5:-60}; fi

#!/bin/bash
# fndiff for one vphysics/ivp function: vpd.sh <obj.o under any obj dir or path> <mangled> [ctx]
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/vphysics_srv.so
o=$1; shift
[ -f "$o" ] || o=$(ls "$SRC"/ivp/*/obj_${VAR:-tvp0}/$o "$SRC"/ivp/havana/obj_${VAR:-tvp0}/$o "$SRC"/ivp/havana/havok/*/obj_${VAR:-tvp0}/$o "$SRC"/vphysics/obj_${VAR:-tvp0}/$o 2>/dev/null | head -1)
exec "$SRC/devtools/bytematch/.venv-bms/bin/python" "$SRC/devtools/bytematch/bms/small/fndiff.py" "$o" "$R" "$@"

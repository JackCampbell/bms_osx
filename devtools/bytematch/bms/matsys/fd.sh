#!/bin/bash
# fd.sh <object basename or path> <symbol regex> [fdiff options] : fdiff.py against materialsystem_srv.so
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
o=$1; shift; [ -f "$o" ] || o=$SRC/materialsystem/obj_${VAR:-r3}/${o%.o}.o
pat=$1; shift
exec "$SRC/devtools/bytematch/.venv-bms/bin/python" "$HERE/fdiff.py" "$@" "$o" "$pat"

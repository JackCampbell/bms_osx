#!/bin/bash
# Misses of one object against a retail module: objmiss.sh <obj.o> [retail .so name, default engine_srv.so]
HERE=$(cd "$(dirname "$0")" && pwd)
PY=$HERE/../../.venv-bms/bin/python
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/${2:-engine_srv.so}
T=$(mktemp)
$PY "$HERE/../linux/fnmatch_named.py" --quiet --no-search --json "$T" "$R" "$1" > /dev/null
$PY "$HERE/misses.py" "$T"
rm -f "$T"

#!/bin/bash
# Decompile one retail stdshader_dx9 function with the render lane's ghdec.sh (own Ghidra project),
# naming params[info.X] from a Vars_t struct, then compact it with ghmin.py.
# usage: dec.sh <name> 0xADDR [<header>:<struct>:<param_N>]
# Output: $OUT/<name>.c (annotated) and <name>.min.c (compacted); OUT defaults to the lane scratch dir.
HERE=$(cd "$(dirname "$0")" && pwd)
R=$HERE/../render
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/render-gb/dec}
export JAVA_HOME=${JAVA_HOME:-/Users/yashsingh/Library/Java/JavaVirtualMachines/jbr-21/Contents/Home}
export PATH=$JAVA_HOME/bin:$PATH
export G=${G:-/Volumes/Expansion/mac-ports/blackmesa-work/render-gb/ghidra}
mkdir -p "$OUT"
VARS=${3:-} "$R/ghdec.sh" "$OUT/$1.c" "$2"
"$HERE/../../.venv-bms/bin/python" "$R/ghmin.py" "$OUT/$1.c" > "$OUT/$1.min.c"
wc -l "$OUT/$1.min.c"

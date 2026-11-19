#!/bin/bash
# Decompile every retail function of lane TUs with headless Ghidra (bms-cb-npc1's DecompList.java
# and annotate.py, copied to $S) into $G/dec/<tu>.c.
# usage: dectu.sh <tu> [...]
# Env: G (Ghidra dir with ghidra_12.2_PUBLIC and proj/, default blackmesa-work/cb-weapons),
#      S (scripts, default bms-survey/cb-weapons-scratch/ghidra)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
P=$TREE/devtools/bytematch/.venv-bms/bin/python
G=${G:-/Volumes/Expansion/mac-ports/blackmesa-work/cb-weapons}
S=${S:-/Volumes/Storage/sco/bms-survey/cb-weapons-scratch/ghidra}
# Ghidra 12.2 exits silently under JDK 27; the launcher follows PATH, not only JAVA_HOME
JBR=/Users/yashsingh/Library/Java/JavaVirtualMachines/jbr-21/Contents/Home
[ -d "$JBR" ] && export JAVA_HOME=${JAVA_HOME:-$JBR}
export JAVA_HOME=${JAVA_HOME:-$(/usr/libexec/java_home -v 21)} PATH=${JAVA_HOME}/bin:$PATH
mkdir -p "$G/scripts" "$G/dec" && cp "$S/DecompList.java" "$G/scripts/"
for t in "$@"; do
  b=$(basename "$t" .cpp)
  "$P" "$HERE/tumatch.py" --list "$b" > "$G/dec/$b.lst"
  "$G/ghidra_12.2_PUBLIC/support/analyzeHeadless" "$G/proj" bms \
    -process server_srv.so -noanalysis -readOnly -scriptPath "$G/scripts" \
    -postScript DecompList.java "$G/dec/$b.lst" "$G/dec/$b.c" > "$G/dec/$b.log" 2>&1 || tail -20 "$G/dec/$b.log"
  "$P" "$S/annotate.py" "$G/dec/$b.c" > "$G/dec/$b.c.tmp" && mv "$G/dec/$b.c.tmp" "$G/dec/$b.c"
  echo "$G/dec/$b.c"
done

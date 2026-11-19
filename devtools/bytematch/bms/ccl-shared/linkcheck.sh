#!/bin/bash
# Link client.so from a reference build's objects and archives (read-only) with this lane's
# objects swapped in, to list duplicate and undefined symbols the lane's TUs add or remove.
#
# usage: linkcheck.sh [tag]        output: game/client/obj_ccls_link/<tag>.{log,undef.txt,dup.txt}
# Env: REF (worktree with the reference build, default bms-int-2's), VAR (its variant, int2-i3),
#      OBJ (lane objects, default game/client/obj_ccls), IMAGE.
# The reference object for a slot is dropped when the lane has an object of the same basename or
# when it is the stub of a slot client_bms.vpc no longer lists (bms/init_NNNN*.o).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
TAG=${1:-link}
REF=${REF:-/Users/yashsingh/.t3/worktrees/source-engine/t3-87417d3f-5827477f5fc33738}
VAR=${VAR:-int2-i3}
OBJ=${OBJ:-game/client/obj_ccls}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}   # int2-i3 linked in the amd64 image
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
OUT=$TREE/game/client/obj_ccls_link
mkdir -p "$OUT"
LOG=$REF/obj_bms/$VAR/logs/game_client__client_linux32_bms.log
line=$(grep -m1 -- '-Wl,-Map,obj_.*client.map -shared' "$LOG" | sed 's/; *$//')
vpc=$(tr '\\' '/' < "$TREE/game/client/client_bms.vpc")
objs=()
for o in $(echo "$line" | tr ' ' '\n' | grep '\.o$'); do
  b=$(basename "$o")
  [ -e "$TREE/$OBJ/$b" ] && continue
  case "$b" in init_0*) s=${b%.o}; grep -q "bms/$s.cpp" <<< "$vpc" || continue ;; esac
  objs+=("/ref/game/client/$o")
done
for o in "$TREE/$OBJ"/*.o; do objs+=("/workspace/src/$OBJ/$(basename "$o")"); done
cmd=$(echo "$line" | tr ' ' '\n' | grep -v '\.o$' | sed -e "s#^-Wl,-Map,.*#-Wl,-Map,/workspace/src/game/client/obj_ccls_link/$TAG.map#" \
  -e "s#^\./obj_.*client\.so#/workspace/src/game/client/obj_ccls_link/$TAG.so#" \
  -e 's#\.\./\.\./lib/#/reflib/#g' -e 's#^-Wl,--version-script=\.\./\.\./#-Wl,--version-script=/ref/#' \
  -e 's#^-Wl,--start-group$#@OBJS -Wl,--start-group#' | tr '\n' ' ')
printf '%s\n' "${objs[@]}" > "$OUT/$TAG.objs"
docker run --rm --name "bms-ccls-link-$TAG" --platform linux/amd64 \
  -v "$TREE":/workspace/src -v "$REF":/ref:ro -v "$REF/obj_bms/$VAR/lib":/reflib:ro \
  -v "$STANDINS/syslib":/standins/syslib:ro "$IMAGE" bash -c "
    export LIBRARY_PATH=/standins/syslib; cd /ref/game/client
    $(echo "$cmd" | sed "s#@OBJS#\$(cat /workspace/src/game/client/obj_ccls_link/$TAG.objs | tr '\\n' ' ')#") -Wl,--no-demangle
  " > "$OUT/$TAG.log" 2>&1 || true
grep -o "undefined reference to \`[^']*'" "$OUT/$TAG.log" | sed "s/undefined reference to \`//; s/'$//" | sort -u | c++filt > "$OUT/$TAG.undef.txt" || true
grep -o "multiple definition of \`[^']*'" "$OUT/$TAG.log" | sed "s/multiple definition of \`//; s/'$//" | sort -u | c++filt > "$OUT/$TAG.dup.txt" || true
echo "$TAG: $(wc -l < "$OUT/$TAG.undef.txt") undefined, $(wc -l < "$OUT/$TAG.dup.txt") multiply defined; $(ls "$OUT/$TAG.so" 2>/dev/null || echo 'not linked')"

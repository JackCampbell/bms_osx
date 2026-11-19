#!/bin/bash
# inl.sh SRC.cpp [OUTNAME]: compile one source (a lane TU or a variant copy anywhere under the tree) in the lane
# container with -fdump-ipa-inline-details; writes game/server/obj_cbai/inl/OUTNAME.o and the .inline dump.
# Then: inl.sh -s DUMP CALLEE_REGEX lists GCC's decision (inlined / reason) for each edge into CALLEE.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
if [ "${1:-}" = -s ]; then
  awk -v callee="$3" '
  /^Considering / { cons = ($0 ~ callee); hdr = $0; next }
  cons && /to be inlined into/ { into = $0; sub(/.*inlined into /, "", into); next }
  cons && /Estimated badness/ { bad = $4; next }
  cons && /Inlined into/ { printf "INLINED  bad %-10s %s\n", bad, into; cons = 0; next }
  cons && /not inlinable|limit reached|not inlined/ { r = $0; sub(/^ */, "", r); printf "no       bad %-10s %s: %s\n", bad, into, r; cons = 0; next }
  ' "$2"
  grep -n "limit reached" "$2" | head -5
  exit 0
fi
src=$(cd "$(dirname "$1")" && pwd)/$(basename "$1"); rel=${src#$TREE/}
name=${2:-$(basename "${1%.cpp}")}
D=game/server/obj_cbai/inl; mkdir -p "$TREE/$D"
rm -f "$TREE/$D/$name".*
CMD=$(cat "$HERE/compile_cmd.txt")
"$TREE/devtools/bytematch/.venv-bms/bin/python" -c "import sys; sys.path.insert(0, '$HERE'); import cb; cb.ensure_container()"
docker exec -w /workspace/src/game/server bms-cb-ai-r3-scout bash -c \
  "$CMD -fdump-ipa-inline-details -dumpdir /workspace/src/$D/ -o /workspace/src/$D/$name.o -c /workspace/src/$rel > /workspace/src/$D/$name.log 2>&1" \
  || { echo "FAILED $rel"; grep -m5 error "$TREE/$D/$name.log"; exit 1; }
mv "$TREE/$D/$(basename "$rel")".*i.inline "$TREE/$D/$name.inline" && echo "$TREE/$D/$name.inline"

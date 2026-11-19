#!/bin/bash
# Evaluate integer constant expressions in the server compile context (overlays included).
# usage: probe.sh [-i header.h ...] 'EXPR' ['EXPR' ...]
#   e.g. probe.sh -i ai_basenpc.h 'LAST_SHARED_SCHEDULE' 'sizeof(CAI_BaseNPC)'
# Each EXPR must be an integral constant; prints "EXPR = value (hex)".
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
PY=${PY:-$TREE/devtools/bytematch/.venv-bms/bin/python}
[ -x "$PY" ] || PY=/Users/yashsingh/.t3/worktrees/source-engine/t3-41e39ccd-5d351e312cfae4a8/devtools/bytematch/.venv-bms/bin/python
incs=("cbase.h")
while [ "${1:-}" = "-i" ]; do incs+=("$2"); shift 2; done
P=$TREE/game/server/bms/npc3_probe_tmp.cpp
{
  echo '#define private public'; echo '#define protected public'
  for i in "${incs[@]}"; do echo "#include \"$i\""; done
  n=0
  for e in "$@"; do echo "extern const int npc3q_$n = (int)( $e );"; n=$((n+1)); done
} > "$P"
trap 'rm -f "$P"' EXIT
"$HERE/tu.sh" npc3_probe_tmp >/dev/null 2>&1 || true
if [ ! -f "$TREE/game/server/obj_npc3/npc3_probe_tmp.o" ] || grep -q ' error' "$TREE/obj_logs/npc3/npc3_probe_tmp.err"; then
  grep -E 'error' "$TREE/obj_logs/npc3/npc3_probe_tmp.err" | head -10; exit 1
fi
"$PY" - "$TREE/game/server/obj_npc3/npc3_probe_tmp.o" "$@" <<'EOF'
import sys, struct
from elftools.elf.elffile import ELFFile
e = ELFFile(open(sys.argv[1], 'rb'))
exprs = sys.argv[2:]
st = e.get_section_by_name('.symtab')
for s in st.iter_symbols():
    if s.name.startswith('npc3q_'):
        i = int(s.name[len('npc3q_'):])
        sec = e.get_section(s['st_shndx'])
        v = struct.unpack('<i', sec.data()[s['st_value']:s['st_value'] + 4])[0]
        print(f'{exprs[i]} = {v} ({v & 0xffffffff:#x})')
EOF
rm -f "$TREE/game/server/obj_npc3/npc3_probe_tmp.o"

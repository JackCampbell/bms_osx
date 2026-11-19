#!/bin/bash
# Show the differing lines of every missed function of a match_ui.sh result against its retail address
# (relocated call targets and GOT setup filtered out).
# usage: mdiff.sh <result.json> <module> <objdir> [name-regex] [max-lines-per-function]
# Env: RET (retail address override, for unnamed functions: mdiff.sh with one regex and RET=0x...).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/$2.so
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/$2.lnx.csv
"$HERE/../../.venv-bms/bin/python" - "$1" "${4:-.}" "$M" "${RET:-}" <<'EOF' | while IFS='|' read -r obj sym addr size; do
import json, re, sys, csv
res, pat, mp, ret = sys.argv[1:5]
sizes = {int(r['address'], 16): int(r['size'] or 0) for r in csv.DictReader(open(mp))}
for r in json.load(open(res)):
    if r['found'] or not re.search(pat, r['name']):
        continue
    a = r.get('retail') or ret
    if not a:
        continue
    a = int(a, 16) if isinstance(a, str) else a
    print(f"{r['obj']}|{r['name']}|{a:#x}|{sizes.get(a) or r['size']}")
EOF
  echo "--- $sym ($addr, retail $size bytes)"
  "$HERE/rdiff.sh" "$3/$obj" "$sym" "$R" "$addr" "$size" | grep -E '[|<>]' \
    | grep -vE 'addl \$(ADDR|0x[0-9a-f]+), %ebx' | head -"${5:-25}"
done

#!/bin/bash
# Round-4 behaviour tools (bms-survey/behavior) on integration 12's final binaries.
#   usage: behave_int12.sh      (needs capstone + pyelftools; PY selects the interpreter's venv)
# Outputs in bms-survey/int12-scratch: fp/, int12-fields-server_srv.json, candidates-int12.md,
# candidates_compare.txt, strings/, strings_counts.txt, missing/, missing_counts.txt.
set -euo pipefail
WT=$(cd "$(dirname "$0")/../../../../.." && pwd)
B=/Volumes/Expansion/mac-ports/blackmesa-work
S=/Volumes/Storage/sco/bms-survey
O=$S/int12-scratch
T=$S/behavior
RET=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
export G=$B/int12/int3-i3/game RES=$B/int12/int12-final-r3g-res WT PYTHONDONTWRITEBYTECODE=1
export BMS_LINUX_TOOLS=$WT/devtools/bytematch/bms/linux
VENV=${VENV:-$B/int9/venv}
export PATH=$VENV/bin:$PATH
[ -d "$RES" ] && [ -d "$G" ] || { echo "no int12 build or results" >&2; exit 1; }
mkdir -p "$O/fp" "$O/strings" "$O/missing"

OUTD=$O/fp bash "$T/runall.sh"
M=$S/symbols/out/26713286
SEMFP_FIELDS=1 python3 "$T/semfp.py" server_srv "$RES/server_srv.json" "$G/bms/bin/server_srv.so" \
  "$RET/bms/bin/server_srv.so" > "$O/int12-fields-server_srv.json" 2> "$O/fields.err"
python3 "$T/candidates.py" "$O/fp" "$O/int12-fields-server_srv.json" > "$O/candidates-int12.md"
python3 "$(dirname "$0")/compare_candidates.py" "$S/int11-scratch/candidates-int11.md" "$O/candidates-int12.md" \
  > "$O/candidates_compare.txt"

# strdiff: the 23 modules integration 11 listed, plus the three new modules
mods=$(cd "$S/int11-scratch/strings" && ls *.txt | sed 's/\.txt$//')
for m in $mods GameUI2 BlackMesaUI vaudio_vorbis; do
  p=$(awk -F'\t' -v m="$m" '$1==m{print $2}' "$BMS_LINUX_TOOLS/modules.tsv")
  python3 "$T/strdiff.py" "$G/$p" "$RET/$p" > "$O/strings/$m.txt" &
done
wait
{ echo "module | int11 ours-only retail-only | int12 ours-only retail-only"
  count() { [ -f "$1" ] && sed -n 's/^## [a-z-]* (\([0-9]*\))$/\1/p' "$1" | tr '\n' ' ' || echo "- - "; }
  for m in $mods GameUI2 BlackMesaUI vaudio_vorbis; do
    echo "$m | $(count "$S/int11-scratch/strings/$m.txt")| $(count "$O/strings/$m.txt")"
  done; } > "$O/strings_counts.txt"

OUTD=$O/missing bash "$T/missing_all.sh"
{ echo "module int11 int12"
  nmiss() { [ -f "$1" ] && sed -n '1s/^# \([0-9]*\) retail functions missing.*/\1/p' "$1" || true; }
  for f in "$O"/missing/*.txt; do
    m=$(basename "$f" .txt); a=$(nmiss "$S/int11-scratch/missing/$m.txt")
    echo "$m ${a:--} $(nmiss "$f")"
  done; } > "$O/missing_counts.txt"
cat "$O/candidates_compare.txt" | head -5; cat "$O/strings_counts.txt"; cat "$O/missing_counts.txt"

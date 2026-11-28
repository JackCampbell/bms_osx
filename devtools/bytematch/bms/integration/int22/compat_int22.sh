#!/bin/bash
# Compatibility re-check with the bms-r5-compat tools (devtools/bytematch/bms/datatables).
# Extracts registration data from int21's and int22's linked modules and compares both with retail.
#   usage: compat_int22.sh [retail|int21|int22|diff ...]      (default: all four steps)
# Needs int12/venv (unicorn, pyelftools; used read-only) and int22/compat/retail-maps (cloned from
# int21's copy of the bms-r5-compat maps). Every pass uses the same demangler (Homebrew llvm-cxxfilt).
set -euo pipefail
SRC=$(cd "$(dirname "$0")/../../../../.." && pwd)
DT=$SRC/devtools/bytematch/bms/datatables
B=/Volumes/Expansion/mac-ports/blackmesa-work
C=$B/int22/compat
PY=$B/int12/venv/bin/python
RET=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
export PATH=/opt/homebrew/opt/llvm/bin:$PATH PYTHONDONTWRITEBYTECODE=1
steps=${*:-retail int21 int22 diff}
mkdir -p "$C"

extract() { # tag root
  rm -rf "$C/$1" && mkdir -p "$C/$1"
  "$PY" "$DT/compat_extract.py" "$2" "$C/$1" --jobs 3 > "$C/extract-$1.log" 2>&1 ||
    { echo "$1 extraction failed"; tail -20 "$C/extract-$1.log"; exit 1; }
  echo "$1: $(grep -c ': extracted' "$C/extract-$1.log") modules extracted, absent: $(sed -n 's/: absent//p' "$C/extract-$1.log" | tr '\n' ' ')"
}

maps() { # tag root : <tag>-maps/<module>.map from each linked module's .dbg (or own) symbol table
  rm -rf "$C/$1-maps" && mkdir -p "$C/$1-maps"
  "$PY" - "$2" "$C/$1" "$C/$1-maps" "$SRC/devtools/bytematch/bms/linux" <<'EOF'
import sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
root, extraction, out, linux = map(Path, sys.argv[1:])
sys.path.insert(0, str(linux))
import plan
paths = {m['id']: m['retail'] for m in plan.read_modules(linux / 'modules.tsv', want_all=True)}
for result in sorted(extraction.glob('*.json')):
    module = root / paths.get(result.stem, 'bin/%s.so' % result.stem)
    debug = Path(str(module) + '.dbg')
    with open(debug if debug.exists() else module, 'rb') as stream, open(out / (result.stem + '.map'), 'w') as rows:
        for symbol in ELFFile(stream).get_section_by_name('.symtab').iter_symbols():
            if symbol.name and symbol['st_value']:
                print('%x %s' % (symbol['st_value'], symbol.name), file=rows)
EOF
}

messages() { # tag root
  "$PY" "$DT/user_messages.py" "$2/bms/bin/client.so" --symbols "$C/$1-maps/client.map" > "$C/$1-client-messages.json"
  for m in server server_srv; do
    "$PY" "$DT/user_messages.py" "$2/bms/bin/$m.so" --symbols "$C/$1-maps/$m.map" > "$C/$1-$m-messages.json"
  done
}

for s in $steps; do
  case $s in
    retail)
      extract retail "$RET"
      "$PY" "$DT/user_messages.py" "$RET/bms/bin/client.so" --symbols "$C/retail-maps/client.map" > "$C/retail-client-messages.json"
      "$PY" "$DT/user_messages.py" "$RET/bms/bin/server.so" --symbols "$C/retail-maps/server.map" > "$C/retail-server-messages.json"
      "$PY" "$DT/user_messages.py" "$RET/bms/bin/server_srv.so" > "$C/retail-server_srv-messages.json" ;;
    int21|int22)
      root=$B/$s/int3-i3/game
      extract "$s" "$root"; maps "$s" "$root"; messages "$s" "$root" ;;
    diff)
      for s2 in int21 int22; do
        echo "== retail vs $s2"
        rm -rf "$C/diff-$s2"
        "$PY" "$DT/compat_diff.py" "$C/retail" "$C/$s2" "$C/diff-$s2" \
          --retail-symbols "$C/retail-maps" --rebuilt-symbols "$C/$s2-maps" | tee "$C/diff-$s2.log"
      done
      echo "== SendTable CRC (recomputed from the extraction)"
      "$PY" "$DT/sendtable_crc.py" "$C"/{retail,int21,int22}/server.json "$C"/{retail,int21,int22}/server_srv.json |
        tee "$C/crc.txt"
      echo "== user messages (name, size, id) against retail"
      for s2 in int21 int22; do
        for m in client server server_srv; do
          cmp -s "$C/retail-$m-messages.json" "$C/$s2-$m-messages.json" && r=equal || r=DIFFERENT
          echo "$s2 $m: $(grep -c '"name"' "$C/$s2-$m-messages.json") messages, $r"
        done
      done | tee "$C/messages.txt" ;;
    *) echo "unknown step $s" >&2; exit 1 ;;
  esac
done

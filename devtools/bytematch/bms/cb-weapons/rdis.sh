#!/bin/bash
# Disassemble one retail server_srv.so function (Intel syntax) and annotate GOT-relative
# lea/mov operands with the string or float they point at, and vtable calls with slot names.
# usage: rdis.sh <mangled name> [vtable symbol for vcall names, e.g. _ZTV15CItem_AmmoCrate]
HERE=$(cd "$(dirname "$0")" && pwd)
TREE=$(cd "$HERE/../../../.." && pwd)
SO=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so
P=$TREE/devtools/bytematch/.venv-bms/bin/python
read A S < <(/opt/homebrew/opt/llvm/bin/llvm-nm -S "$SO" | awk -v n="$1" '$4 == n { print $1, $2; exit }')
[ -z "$A" ] && { echo "no symbol $1" >&2; exit 1; }
/opt/homebrew/opt/llvm/bin/llvm-objdump -d --no-show-raw-insn -M intel --start-address=0x$A \
  --stop-address=$(printf '0x%x' $((0x$A + 0x$S))) "$SO" | tail -n +7 | cut -c1-110 |
"$P" -c '
import re, subprocess, sys
HERE = sys.argv[1]; vt = sys.argv[2] if len(sys.argv) > 2 else ""
sys.path.insert(0, HERE)
from rd import read_str, read_f
GOT = 0xf71ff4
slots = {}
if vt:
    out = subprocess.run([sys.executable, HERE + "/vtslot.py", vt] + [hex(i) for i in range(0, 0x900, 4)],
                         capture_output=True, text=True).stdout
    for l in out.splitlines():
        p = l.split()
        if len(p) == 2: slots[p[0]] = p[1]
for l in sys.stdin:
    l = l.rstrip()
    m = re.search(r"\[ebx ([-+]) (0x[0-9a-f]+)\]", l)
    if m and ("lea" in l or "movss" in l or "fld" in l):
        a = GOT + (int(m.group(2), 16) * (-1 if m.group(1) == "-" else 1))
        try:
            if "lea" in l:
                s = read_str(a)
                if s and all(32 <= ord(c) < 127 or c in "\n\t" for c in s): l += "   ; " + repr(s)
            else:
                l += "   ; %g" % read_f(a)
        except Exception:
            pass
    m = re.search(r"call\s+dword ptr \[e.x \+ (0x[0-9a-f]+)\]", l)
    if m and m.group(1) in slots:
        l += "   ; " + slots[m.group(1)]
    print(l)
' "$HERE" "$2"

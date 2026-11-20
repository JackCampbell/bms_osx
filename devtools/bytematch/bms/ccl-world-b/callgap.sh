#!/bin/bash
# callgap.sh <obj> <sym> <retail addr> <retail size>: offsets of each call (and ret) in retail vs ours, with the
# running size difference, to see where a same-flow function gains or loses bytes
read SA SZ < <(/opt/homebrew/opt/llvm/bin/llvm-nm -S --defined-only $1 | awk -v s=$2 '$4==s{print $1, $2}')
python3 - "$1" "$SA" "$SZ" "$3" "$4" <<'PY'
import subprocess, sys, re
obj, sa, sz, ra, rs = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16), int(sys.argv[4], 0), int(sys.argv[5])
OD = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
R = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
def calls(args, base):
    out = subprocess.run([OD, '-d', '--no-show-raw-insn'] + args, capture_output=True, text=True).stdout
    res = []
    for l in out.split('\n'):
        m = re.match(r'\s*([0-9a-f]+):\s+(calll|retl)\s*(\S*)', l)
        if m:
            t = m.group(3) if m.group(3).startswith('*') else ''
            res.append((int(m.group(1), 16) - base, m.group(2) + ' ' + t))
    return res
r = calls(['--start-address=%d' % ra, '--stop-address=%d' % (ra + rs), R], ra)
o = calls(['--section=.text', '--start-address=%d' % sa, '--stop-address=%d' % (sa + sz), obj], sa)
prev = 0
for i in range(max(len(r), len(o))):
    a = r[i] if i < len(r) else (0, '-')
    b = o[i] if i < len(o) else (0, '-')
    d = b[0] - a[0]
    print('%3d  r %5d %-18s o %5d %-18s diff %+4d%s' % (i, a[0], a[1], b[0], b[1], d, '  <-' if d != prev else ''))
    prev = d
PY

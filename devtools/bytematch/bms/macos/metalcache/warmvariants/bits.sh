#!/bin/bash
# fraction of a run's pipeline builds whose fragment pluginData has bytes 24-25 set
for r in "$@"; do python3 - "$r" <<'PY'
import re, sys
L='/Volumes/Expansion/mac-ports/blackmesa-work/bms-r11-warmvariants'
n=nz=b40=0
for l in open(L+'/evidence/%s/stdout.log' % sys.argv[1], errors='replace'):
    m=re.search(r'ff\.pluginData\.hex=([0-9a-f]*)', l)
    if m:
        b=bytes.fromhex(m[1]); n+=1; nz+=bool(b[24] or b[25]); b40+=bool(b[40])
print(sys.argv[1], 'builds', n, 'byte24-25 set', nz, 'byte40 set', b40)
PY
done

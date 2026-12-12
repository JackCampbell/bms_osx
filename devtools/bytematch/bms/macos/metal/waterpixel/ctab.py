#!/usr/bin/env python3
"""ctab.py <depot> <shader> : sampler/constant registers from each unique combo's CTAB in the retail VCS."""
import struct, sys
from pathlib import Path
sys.dont_write_bytecode = True
R = Path('/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r13-waterpixel/devtools/bytematch/bms/macos/render')
sys.path.insert(0, str(R))
import vcs
depot, want = Path(sys.argv[1]), sys.argv[2].lower()
SETS = {0: 'b', 1: 'i', 2: 'c', 3: 's'}
for name, archive, data in vcs.read_shader_archives(depot):
    if name != want:
        continue
    dyn, cen, streams = vcs.decode(data)
    seen = {}
    for st, combos in sorted(streams.items()):
        for d, code in sorted(combos.items()):
            words = struct.unpack('<%dI' % (len(code) // 4), code)
            i = 1
            while i < len(words):
                w = words[i]
                if (w & 0xFFFF) == 0xFFFE:
                    n = w >> 16
                    blob = code[(i + 1) * 4:(i + 1 + n) * 4]
                    if blob[:4] == b'CTAB':
                        b = blob[4:]
                        size, creator, ver, count, info = struct.unpack_from('<5I', b)
                        out = []
                        for k in range(count):
                            no, rs, ri, rc = struct.unpack_from('<IHHH', b, info + 20 * k)
                            nm = b[no:b.index(b'\0', no)].decode()
                            out.append('%s%d:%s' % (SETS[rs], ri, nm))
                        key = ' '.join(sorted(out))
                        seen.setdefault(key, []).append((st, d))
                    i += n + 1
                    continue
                i += 1
    print(name, archive, 'dynamic combos', dyn)
    for key, where in seen.items():
        print(len(where), 'combos e.g. static', where[0][0] // 1, ':', key)
    break

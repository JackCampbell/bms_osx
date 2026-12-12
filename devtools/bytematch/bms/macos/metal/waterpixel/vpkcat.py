#!/usr/bin/env python3
"""vpkcat.py <depot> <regex> [outdir] : list (or extract) files matching regex from the depot's bms/hl2 VPKs."""
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, '/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r13-waterpixel/devtools/bytematch/bms/smoke')
from vpkdir import archive_path, entries
depot, rx = Path(sys.argv[1]), re.compile(sys.argv[2], re.I)
out = Path(sys.argv[3]) if len(sys.argv) > 3 else None
for name in ('bms', 'hl2', 'platform'):
    for d in sorted((depot / name).glob('*_dir.vpk')):
        for fn, index, preload, pos, size in entries(d):
            if not rx.search(fn):
                continue
            print(d.name, fn, size + len(preload))
            if out:
                data = preload
                if size:
                    with open(archive_path(str(d), index), 'rb') as f:
                        f.seek(pos); data += f.read(size)
                p = out / fn; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(data)

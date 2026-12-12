#!/usr/bin/env python3
"""Pre-read the content test games need into the file cache (the retail depot is only read), because the
external drive is saturated by other jobs and a game's random reads starve.

usage: warm.py [--list]
The cache does not stay warm for long while other jobs read the same drive: run the checks right after it.
Reads, in order: platform, the VPK directory files, the map chunks holding the maps the checks load, the
chunks earlier test games had open, then hl2 and bms materials, misc, textures and models.
"""
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / 'macos/parity'))
import vpk  # noqa: E402

D = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221')
MAPS = ('bm_c2a1a', 'bm_c2a1b', 'bm_c2a5a', 'bm_c1a1a', 'background')
archive = vpk.Archive(D / 'bms/bms_maps_dir.vpk')
chunks = sorted({e[1] for n, e in archive.entries.items()
                 if n.startswith('maps/') and any(Path(n).name.startswith(m) for m in MAPS) and e[1] != 0x7FFF})
files = sorted((D / 'platform').glob('*.vpk')) + sorted(D.glob('*/*_dir.vpk'))
files += [D / ('bms/bms_maps_%03d.vpk' % i) for i in chunks]
for name in ('menu-opened.txt', 'map-opened.txt'):
    if (HERE / name).is_file():
        files += [Path(l) for l in (HERE / name).read_text().split()]
for pattern in ('hl2/hl2_materials_*', 'bms/bms_materials_*', 'hl2/hl2_misc_*', 'bms/bms_misc_*', 'hl2/hl2_textures_*',
                'bms/bms_textures_*', 'hl2/hl2_models_*', 'bms/bms_models_*'):
    files += sorted(D.glob(pattern + '.vpk'))
seen, ordered = set(), []
for f in files:
    if f not in seen and f.is_file():
        seen.add(f)
        ordered.append(f)
total = sum(f.stat().st_size for f in ordered)
print('map chunks %s; %d files, %.1f GB' % (chunks, len(ordered), total / 1e9), flush=True)
if '--list' in sys.argv:
    sys.exit()
done, start, mark = 0, time.time(), 0
for f in ordered:
    with open(f, 'rb', buffering=0) as stream:
        while True:
            block = stream.read(8 << 20)
            if not block:
                break
            done += len(block)
    if done - mark > 2e9:
        mark = done
        print('%.1f / %.1f GB, %.0f MB/s' % (done / 1e9, total / 1e9, done / 1e6 / (time.time() - start)), flush=True)
print('done: %.1f GB in %.0f s' % (done / 1e9, time.time() - start))

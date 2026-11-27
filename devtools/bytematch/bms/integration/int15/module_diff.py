"""Allocated sections of every linked int14 module against int15's (GNU build ID excluded).

usage: module_diff.py     (needs pyelftools)"""
import glob, io, os
from elftools.elf.elffile import ELFFile
B = '/Volumes/Expansion/mac-ports/blackmesa-work'

def sections(path):
    elf = ELFFile(io.BytesIO(open(path, 'rb').read()))
    return {s.name: (s['sh_size'], None if s['sh_type'] == 'SHT_NOBITS' else s.data())
            for s in elf.iter_sections() if s['sh_flags'] & 2 and s.name != '.note.gnu.build-id'}

def modules(v):
    root = '%s/%s/int3-i3/game' % (B, v)
    out = {}
    for p in glob.glob(root + '/**/*', recursive=True):
        if os.path.isfile(p) and not p.endswith('.dbg'):
            with open(p, 'rb') as f:
                if f.read(4) == b'\x7fELF':
                    out[os.path.relpath(p, root)] = p
    return out

old, new = modules('int14'), modules('int15')
print('modules: int14 %d, int15 %d; only one side: %s' % (len(old), len(new), sorted(set(old) ^ set(new))))
same = 0
for name in sorted(set(old) & set(new)):
    a, b = sections(old[name]), sections(new[name])
    diff = sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))
    if diff:
        print('differs %s: %s' % (name, ' '.join(diff)))
    else:
        same += 1
print('identical in all allocated sections: %d' % same)

#!/usr/bin/env python3
"""Read the VPC-generated Linux makefiles of the leak (client and `/dedicated` variants).

Each project gives its release DEFINES, INCLUDEDIRS, CPPFILES (VPC order) and LIBFILES (link order).
Writes projects.json in the lane directory: modules[mod][variant] with the module's own sources,
its static libraries in link order (each with its own sources), and the combined define set.

usage: projects.py
"""
import json, os, re, sys
import cfg

BASE_DEFINES = ['-D_GLIBCXX_USE_CXX11_ABI=0', '-DVPROF_LEVEL=1', '-DGNUC', '-DNO_HOOK_MALLOC']


def _block(text, var):
    m = re.search(r'^%s\s*=\s*\\\n(.*?)(?:\n\s*\n|\Z)' % re.escape(var), text, re.M | re.S)
    if not m:
        return []
    out = []
    for line in m.group(1).splitlines():
        line = line.strip().rstrip('\\').strip()
        if line:
            out.append(line)
    return out


def parse_mak(rel):
    path = os.path.join(cfg.LEAK, rel)
    text = open(path, errors='replace').read()
    projdir = os.path.dirname(rel)
    name = re.search(r'^NAME=(\S+)', text, re.M).group(1)
    conftype = re.search(r'^CONFTYPE=(\S+)', text, re.M).group(1)
    rel_defs = None
    m = re.search(r'ifeq "\$\(CFG\)" "debug"\nDEFINES \+= (.*?)\nelse\nDEFINES \+= (.*?)\nendif', text, re.S)
    if m:
        rel_defs = m.group(2).split()
    incs = []
    m = re.search(r'^INCLUDEDIRS \+= (.*)$', text, re.M)
    if m:
        for d in m.group(1).split():
            incs.append(os.path.normpath(os.path.join(projdir, d)))
    files = []
    for f in _block(text, 'CPPFILES'):
        files.append(os.path.normpath(os.path.join(projdir, f)))
    libs = []
    for f in _block(text, 'LIBFILES'):
        f = f.split()[-1]
        if f.endswith('.a'):
            stem = os.path.basename(f)[:-2]
            stem = re.sub(r'_srv$', '', stem)
            libs.append(stem)
        elif f.startswith('-l'):
            libs.append(f)
    return dict(name=name, mak=rel, projdir=projdir, conftype=conftype,
                defines=(rel_defs or []) + BASE_DEFINES, includes=incs, files=files, libs=libs)


def main():
    out = {'leak': cfg.LEAK, 'modules': {}, 'libs': {}}
    for mod, (mak, _, _) in cfg.MODULES.items():
        out['modules'][mod] = {}
        for v in ('', '_srv'):
            p = parse_mak(mak.format(v=v))
            out['modules'][mod]['srv' if v else 'norm'] = p
    for lib, mak in cfg.LIBS.items():
        out['libs'][lib] = {}
        for v in ('', '_srv'):
            rel = mak.format(v=v)
            if os.path.exists(os.path.join(cfg.LEAK, rel)):
                out['libs'][lib]['srv' if v else 'norm'] = parse_mak(rel)
    used = set()
    for mod, vs in out['modules'].items():
        for v, p in vs.items():
            for l in p['libs']:
                if not l.startswith('-l'):
                    used.add(l)
    missing = sorted(l for l in used if l not in out['libs'])
    out['external_libs'] = missing
    json.dump(out, open(os.path.join(cfg.OUT, 'projects.json'), 'w'), indent=1)
    for mod, vs in out['modules'].items():
        print(mod, {v: (len(p['files']), p['libs']) for v, p in vs.items()})
    print('external archives (no leak project):', missing)


if __name__ == '__main__':
    sys.exit(main())

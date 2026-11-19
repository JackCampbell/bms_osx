"""Compiled reference from strict.py's staged objects: integration 3's build, with each file replaced by its owner
lane's build when that is newer than integration 3's last merge (strict.py stage). Writes cref.py's snapshot layout
($WORK/cref/<CREF_VAR>/src/<projdir>/{<makefile>,obj_<CREF_VAR>/}) with integration 3's makefiles (the client's
from integration 4, as strict.py stages it), so `r3run.py link` links it unchanged.

usage: CREF_VAR=i3l python hybrid.py <module> ...      (module as in strict.py: engine, client)"""
import os, shutil, sys
import r3env  # noqa: F401
import bmscfg, cref
import strict


def build(mods):
    libidx = cref.lib_projects(strict.INT3_TREE)
    for mod in mods:
        projdir, mak = bmscfg.CREF[mod]
        root = strict.CLIENT_MAK_ROOT if mod == 'client' else strict.INT3_TREE
        p = cref.parse(root, projdir, mak)
        p['root'] = root
        _, libs = cref.closure(strict.INT3_TREE, mod, libidx)
        for q in [p] + [l for _, l in libs]:
            src = os.path.join(strict.WORK, mod, q['projdir'])
            dst = os.path.join(cref.SNAP, q['projdir'])
            od = os.path.join(dst, f'obj_{cref.VAR}')
            shutil.rmtree(od, ignore_errors=True)
            os.makedirs(od)
            shutil.copy2(os.path.join(q.get('root', strict.INT3_TREE), q['projdir'], q['makefile']), dst)
            have = 0
            for o in q['objs']:
                if os.path.exists(os.path.join(src, o)):
                    os.link(os.path.join(src, o), os.path.join(od, o))
                    have += 1
            print(f'{mod}: {q["projdir"]}/{q["makefile"]}: {have}/{len(q["objs"])} objects', flush=True)


if __name__ == '__main__':
    build(sys.argv[1:])

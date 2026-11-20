"""Compiled reference from strict.py's staged objects: integration 3's build, with each file replaced by its owner
lane's build when that is newer than integration 3's last merge (strict.py stage). Writes cref.py's snapshot layout
($WORK/cref/<CREF_VAR>/src/<projdir>/{<makefile>,obj_<CREF_VAR>/}) with integration 3's makefiles (the client's
from integration 4, as strict.py stages it), so `r3run.py link` links it unchanged.

usage: CREF_VAR=i3l python hybrid.py <module> ...      (module as in strict.py: engine, client)"""
import os, shutil, subprocess, sys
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
        libs = [(b, dict(cref.parse(r, *libidx[b]), root=r)) for b, _ in libs for r in [strict.mak_root(*libidx[b])]]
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
            if q is p:
                stubs(od, os.path.join(dst, q['makefile']))


NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
MC = '/opt/homebrew/opt/llvm/bin/llvm-mc'
STUB = 'zz_r3_local_stubs.o'


def stubs(od, mak):
    """A GOTOFF reference to an undefined file-local symbol (`_ZL...`: declared static, never defined, e.g. the
    client's newrenderer.cpp ConCommand callbacks) stops `-shared`; define each as a hidden `ret`, as
    integration 3's measure_link.sh does, and add the object at the end of the makefile's list."""
    objs = sorted(os.path.join(od, o) for o in os.listdir(od) if o.endswith('.o'))
    out = subprocess.run([NM, '-u'] + objs, capture_output=True, text=True).stdout.split()
    syms = sorted({s for s in out if s.startswith('_ZL')})
    if not syms:
        return
    src = ''.join(f'.globl {s}\n.hidden {s}\n.type {s},@function\n{s}:\nret\n' for s in syms)
    subprocess.run([MC, '-triple=i386-pc-linux-gnu', '-filetype=obj', '-o', os.path.join(od, STUB)],
                   input='.text\n' + src, text=True, check=True)
    with open(mak, 'a') as fp:
        fp.write(f'\n$(OBJ_DIR)/{STUB} : $(abspath {STUB[:-2]}.s)\n')
    print(f'   {len(syms)} undefined file-local symbols stubbed: {" ".join(syms)}', flush=True)


if __name__ == '__main__':
    build(sys.argv[1:])

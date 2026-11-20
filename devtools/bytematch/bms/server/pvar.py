#!/usr/bin/env python3
"""Source-variant sweep for one server TU.

usage: pvar.py <tu path> <variants.py> <function regex> [--keep]

variants.py defines OLD (text in the TU) and VARS (list of replacement texts; '' entries are skipped,
put OLD itself first to get the baseline). Every variant is written as <tu dir>/pv<pid>_<i>/<tu name> (same
basename, so _GLOBAL__sub_I_<name> pairs; `#line 1 "<tu>"` keeps __FILE__ and line numbers; -iquote <tu dir>), all are compiled in
one `docker run --rm --cpus $CPUS` with the TU's logged command (obj_logs/server_cmds.log, i386 scout
image), and each object is scored with the strict matcher (obj_logs/s16/fnmatch_strict.py
--check-literals). FAST=1 runs cc1plus in the amd64 scout image and assembles with the i386 image's as (same
objects, ~3x faster). Prints, per variant, the TU's exact count and the status and size of the functions
matching the regex. The TU itself is not modified; the copies are always removed, the objects
(obj_logs/pv<pid>/) unless --keep.
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '../../../..'))
LOG = os.environ.get('CMDLOG', SRC + '/obj_logs/server_cmds.log')
IMAGE = os.environ.get('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0')
A64 = 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0'
FAST = bool(os.environ.get('FAST'))
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
PY = SRC + '/devtools/bytematch/.venv-bms/bin/python'
MATCH = SRC + '/obj_logs/s16/fnmatch_strict.py'


def main():
    args = [a for a in sys.argv[1:] if a != '--keep']
    keep = '--keep' in sys.argv
    tu, vf, rx = args
    tu = os.path.relpath(os.path.abspath(tu), SRC)
    ns = {}
    exec(open(vf).read(), ns)
    orig = open(SRC + '/' + tu).read()
    assert orig.count(ns['OLD']) == 1, 'OLD must occur exactly once'
    name = os.path.basename(tu)
    line = None
    for l in open(LOG):
        if l.startswith('echo "---- %s ----"' % name):
            line = re.sub(r'^echo "[^"]*"; mkdir -p \S+ && ', '', l.strip())
            break
    assert line, 'no logged command for ' + name
    cpath = re.search(r' -c (\S+)', line).group(1)
    tag = 'pv%d' % os.getpid()
    od = 'obj_logs/%s' % tag
    os.makedirs(SRC + '/' + od, exist_ok=True)
    base = name.rsplit('.', 1)[0]
    cmds, srcs, objs = [], [], []
    for i, v in enumerate(ns['VARS']):
        if v == '':
            continue
        vd = '%s/pv%d_%d' % (os.path.dirname(tu), os.getpid(), i)
        os.makedirs(SRC + '/' + vd, exist_ok=True)
        p = '%s/%s' % (vd, name)
        open(SRC + '/' + p, 'w').write('#line 1 "%s"\n' % cpath + orig.replace(ns['OLD'], v))
        srcs.append(p)
        o = '%s/%s_v%d.o' % (od, base, i)
        objs.append((i, o))
        c = re.sub(r' -MMD -MP -MF \S+ -MT \S+ -o \S+ -c \S+', ' -iquote /workspace/src/%s -o /workspace/src/%s -c /workspace/src/%s'
                   % (os.path.dirname(tu), o, p), line)
        assert c != line, 'command shape not recognised'
        if FAST:
            c = c.replace(' -o /workspace/src/%s -c ' % o, ' -o /workspace/src/%s.s -S ' % o[:-2])
        cmds.append(c)
    with open(SRC + '/' + od + '/cmds.txt', 'w') as f:
        for c in cmds:
            f.write('cd /workspace/src/game/server && %s 2>&1 | grep -E error | head -5\n' % c)
    with open(SRC + '/' + od + '/cmds.sh', 'w') as f:
        f.write("tr '\\n' '\\0' < /workspace/src/%s/cmds.txt | xargs -0 -P %s -I{} bash -c '{}'\n"
                % (od, os.environ.get('JOBS', '2')))
    try:
        subprocess.run(['docker', 'run', '--rm', '--platform', 'linux/amd64', '--cpus', os.environ.get('CPUS', '2'),
                        '--name', 'sr2-' + tag, '-v', SRC + ':/workspace/src',
                        '-v', SRC + '/devtools/bytematch/bms/linux/fake_cpuinfo:/proc/cpuinfo:ro', A64 if FAST else IMAGE,
                        'bash', SRC.replace(SRC, '/workspace/src') + '/' + od + '/cmds.sh'], check=False)
        if FAST:
            subprocess.run(['docker', 'run', '--rm', '--platform', 'linux/amd64', '--cpus', os.environ.get('CPUS', '2'),
                            '--name', 'sr2-as-' + tag, '-v', SRC + '/' + od + ':/out', '-w', '/out', IMAGE, 'bash', '-c',
                            'for s in *.s; do [ -f "$s" ] && as --32 -o "${s%.s}.o" "$s" && rm -f "$s"; done; true'],
                           check=False)
        frx = re.compile(rx)
        for i, o in objs:
            if not os.path.exists(SRC + '/' + o):
                print(i, 'compile failed', flush=True)
                continue
            js = SRC + '/' + o + '.json'
            out = subprocess.run([PY, MATCH, '--quiet', '--no-search', '--check-literals', '--json', js, RETAIL,
                                  SRC + '/' + o], capture_output=True, text=True).stdout
            head = out.splitlines()[0] if out else '?'
            m = re.search(r'(\d+)/(\d+)', head)
            rows = [r for r in json.load(open(js)) if frx.search(r['name'])]
            desc = ' '.join('%s:%s:%d' % (r['name'][-28:], r['status'][:5], r['size']) for r in rows)
            print(i, m.group(0) if m else head, desc, flush=True)
    finally:
        for p in srcs:
            os.remove(SRC + '/' + p)
            os.rmdir(os.path.dirname(SRC + '/' + p))
        if not keep:
            subprocess.run(['rm', '-rf', SRC + '/' + od])
        else:
            print('kept', od)


if __name__ == '__main__':
    main()

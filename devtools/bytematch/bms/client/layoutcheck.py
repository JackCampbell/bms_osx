#!/usr/bin/env python3
"""Check our compiled member offsets of client classes against retail datatables.

usage: layoutcheck.py [--var VAR] [--header H] [--size N] <class> [...]

Retail offsets come from the datatables lane's client.json: the class's RecvTables (nested
member tables keep their path, e.g. m_Local.m_iHideHUD) and its datamaps. A probe TU with
offsetof()/sizeof() for each name is compiled to assembly with the compile line make used for
c_baseplayer.o in obj_logs/build_game_client_<VAR>.log (scout image, tree at /workspace/src),
and the values are read back. Names the compiler rejects are dropped and reported. Prints
mismatches only, plus sizeof when --size gives the retail size.
"""
import argparse, json, os, re, shlex, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
DT = '/Volumes/Storage/sco/bms-survey/datatables-scratch/client.json'
IMAGE = os.environ.get('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0')
PROBE = 'game/client/zz_layoutprobe.cpp'


def retail_offsets(d, cls):
    rt = {t['name']: t for t in d['recvtables']}
    tables = [c['table'] for c in d['clientclasses'] if c.get('cls') == cls]
    guess = 'DT_' + (cls[2:] if cls.startswith('C_') else cls[1:] if cls.startswith('C') else cls)
    if guess in rt and guess not in tables:
        tables.append(guess)
    out = {}

    def walk(name, base, prefix, seen):
        t = rt.get(name)
        if not t or name in seen:
            return
        seen.add(name)
        for p in t['props']:
            pn = p['name']
            if pn == 'baseclass':
                continue
            if p['type'] == 'DPT_DataTable' and p.get('table'):
                if p['table'] == pn:
                    out.setdefault(prefix + pn, base + p['offset'])
                elif pn in ('localdata',) or not pn.startswith('m_') and p['offset'] == 0:
                    walk(p['table'], base + p['offset'], prefix, seen)
                else:
                    out.setdefault(prefix + pn, base + p['offset'])
                    walk(p['table'], base + p['offset'], prefix + pn + '.', seen)
            elif p['type'] != 'DPT_Array':
                out.setdefault(prefix + pn, base + p['offset'])
    for t in tables:
        walk(t, 0, '', set())
    for m in d['datamaps']:
        if m['cls'] == cls:
            for f in m['fields']:
                if f.get('name') and not f['name'].startswith('baseclass'):
                    out.setdefault(f['name'], f['offset'])
    return out


def compile_line(var):
    log = os.path.join(TREE, 'obj_logs', f'build_game_client_{var}.log')
    for line in open(log, errors='replace'):
        if ' -c ' in line and '/c_baseplayer.cpp' in line and 'g++' in line:
            cmd = line[line.index('g++'):].strip()
            return cmd
    sys.exit(f'no c_baseplayer.cpp compile line in {log}')


def probe(cmd, header, items):
    names = {}
    src = ['#define private public', '#define protected public', '#include "cbase.h"',
           f'#include "{header}"', '#include <stddef.h>', 'extern "C" {']
    for i, (cls, member) in enumerate(items):
        expr = f'sizeof({cls})' if member is None else f'__builtin_offsetof({cls}, {member})'
        names[len(src) + 1] = i
        src.append(f'extern const int P_{i}; const int P_{i} = {expr};')
    src.append('}')
    open(os.path.join(TREE, PROBE), 'w').write('\n'.join(src) + '\n')
    args = shlex.split(cmd)
    out, skip = [], 0
    for k, a in enumerate(args):
        if skip:
            skip -= 1
            continue
        if a in ('-MF', '-MT', '-o', '-include'):
            skip = 1
            continue
        if a in ('-MMD', '-MP', '-c') or a.endswith('.cpp'):
            continue
        out.append(a)
    out += ['-S', '-o', '/tmp/probe.s', f'/workspace/src/{PROBE}']
    sh = ('. /image_env.sh; cd /workspace/src/game/client; ' + ' '.join(shlex.quote(x) for x in out) +
          ' 2>&1 | grep -E "zz_layoutprobe.cpp:[0-9]+:[0-9]+: error" ; cat /tmp/probe.s 2>/dev/null')
    r = subprocess.run(['docker', 'run', '--rm', '--cpus', os.environ.get('CPUS', '2'), '--platform', 'linux/amd64',
                        '-v', f'{TREE}:/workspace/src',
                        '-v', f'{TREE}/devtools/bytematch/bms/linux/image_env.sh:/image_env.sh:ro',
                        IMAGE, 'bash', '-c', sh], capture_output=True, text=True)
    bad = set()
    for m in re.finditer(r'zz_layoutprobe\.cpp:(\d+):\d+: error', r.stdout):
        if int(m.group(1)) in names:
            bad.add(names[int(m.group(1))])
    vals = {}
    for m in re.finditer(r'^P_(\d+):\s*\n\s*\.long\s+(-?\d+)', r.stdout, re.M):
        vals[int(m.group(1))] = int(m.group(2))
    return vals, bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--var', default='r2')
    ap.add_argument('--header', default='c_baseplayer.h')
    ap.add_argument('--size', type=int)
    ap.add_argument('classes', nargs='+')
    a = ap.parse_args()
    d = json.load(open(DT))
    cmd = compile_line(a.var)
    items, want = [], []
    for cls in a.classes:
        for name, off in sorted(retail_offsets(d, cls).items(), key=lambda kv: kv[1]):
            items.append((cls, name))
            want.append(off)
        items.append((cls, None))
        want.append(a.size if a.size and cls == a.classes[0] else None)
    dropped = []
    for _ in range(4):
        vals, bad = probe(cmd, a.header, items)
        if not bad:
            break
        dropped += [items[i] for i in sorted(bad)]
        keep = [i for i in range(len(items)) if i not in bad]
        items, want = [items[i] for i in keep], [want[i] for i in keep]
    os.remove(os.path.join(TREE, PROBE))
    ok = 0
    for i, ((cls, name), w) in enumerate(zip(items, want)):
        got = vals.get(i)
        if name is None:
            print(f'{cls}: sizeof ours {got}' + (f' retail {w} ({got - w:+d})' if w and got is not None else ''))
        elif got is None:
            print(f'  ?      {w:6d}  {name}')
        elif got != w:
            print(f'  {got:6d} {w:6d} {got - w:+5d}  {name}')
        else:
            ok += 1
    print(f'{ok} offsets agree; dropped (not members): {", ".join(n for _, n in dropped) or "-"}')


if __name__ == '__main__':
    main()

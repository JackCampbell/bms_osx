#!/usr/bin/env python3
"""Every function whose compiled code changed between integration 16 and 14, exact against retail or not.

The retail comparison only sees exact <-> non-exact transitions, so a behaviour change inside an
already non-exact function is invisible to it. Here the matcher's "retail" side is int16's own
unstripped linked module and the compiled side is int17's objects: every row that is not exact is a
function whose code (bytes, call/data targets or literals) differs. Static libraries are checked once
each, in their first host module. Functions present on one side only are listed from the symbol tables.

usage: changed_code.py <outdir> [jobs]     (needs capstone + pyelftools)"""
import collections, concurrent.futures, json, os, subprocess, sys
from elftools.elf.elffile import ELFFile
HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', '..', 'linux'))
sys.path.insert(0, LINUX)
import plan, fnmatch_named as fm  # noqa: E402
B = '/Volumes/Expansion/mac-ports/blackmesa-work'
SRC = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..', '..'))
T = plan.Tree(SRC)
out = sys.argv[1]
os.makedirs(out, exist_ok=True)


def objdir(v, p):
    return '%s/%s/objs/%s_obj_int3-i3%s' % (B, v, p['projdir'].replace('/', '_'), p['objsuffix'])


def linked(v, p):
    d = objdir(v, p)
    name = os.path.basename(p['gameoutput'] or p['output'])
    c = [os.path.join(d, f) for f in os.listdir(d) if f.endswith('.so') or f == name]
    if not c:
        c = [os.path.normpath(os.path.join(B, v, 'int3-i3/game', name))]
    return c[0]


def funcs(path):
    e = ELFFile(open(path, 'rb'))
    t = e.get_section_by_name('.symtab')
    return collections.Counter(s.name for s in t.iter_symbols() if s['st_info']['type'] == 'STT_FUNC'
                               and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF') if t else None


jobs, seen, onesided = [], set(), []
for m in plan.select(plan.read_modules(os.path.join(LINUX, 'modules.tsv'), want_all=True), []):
    p = T.project(m)
    if not os.path.isdir(objdir('int16', p)):  # new in this round: no int16 build to compare with
        onesided.append((m['id'], 'NEW MODULE', ''))
        continue
    old, new = linked('int16', p), linked('int17', p)
    jobs.append((m['id'], old, new, objdir('int17', p)))
    fo, fn = funcs(old), funcs(new)
    if fo is None or fn is None:
        onesided.append((m['id'], 'NO SYMTAB', ''))
    else:
        onesided += [(m['id'], 'removed', n) for n in sorted((fo - fn).elements())]
        onesided += [(m['id'], 'added', n) for n in sorted((fn - fo).elements())]
    for lp in T.deps(p)[0]:
        k = (lp['projdir'], lp['makefile'])
        if k not in seen and os.path.isdir(objdir('int16', lp)):
            seen.add(k)
            jobs.append(('%s:%s(%s)' % (m['id'], lp['name'], lp['config']), old, 'none', objdir('int17', lp)))


def run(j, control=False):
    key, old, new, od = j
    if control:
        od = od.replace(B + '/int17/', B + '/int16/')
        new = new.replace(B + '/int17/', B + '/int16/')
    o = os.path.join(out, key.replace('/', '_') + ('.control' if control else '') + '.json')
    cmd = [sys.executable, os.path.join(LINUX, 'fnmatch_named.py'), '--quiet', '--no-search', '--json', o,
           '--linked', new, old, od]
    r = subprocess.run(cmd, capture_output=True, text=True)
    return j, o, None if r.returncode == 0 else (r.stderr.strip().splitlines() or ['failed'])[-1]


total = collections.Counter()
rows = []
noise = collections.Counter()
with concurrent.futures.ThreadPoolExecutor(int(sys.argv[2]) if len(sys.argv) > 2 else 6) as ex:
    for j, o, err in ex.map(lambda j: run(j, True), jobs):
        if err:
            print('FAILED control', j[0], err)
            total['failed'] += 1
            continue
        for r in json.load(open(o)):
            if r['status'] not in ('unnamed', 'exact'):
                noise[(j[0], r['obj'], r['name'], r['retail'])] += 1
    for j, o, err in ex.map(run, jobs):
        if err:
            print('FAILED', j[0], err)
            total['failed'] += 1
            continue
        for r in json.load(open(o)):
            if r['status'] == 'unnamed':
                total['unpaired'] += 1
                continue
            total[r['status']] += 1
            if r['status'] != 'exact':
                k = (j[0], r['obj'], r['name'], r['retail'])
                if noise[k]:
                    noise[k] -= 1
                    total['also differs int16 against itself'] += 1
                    continue
                rows.append((j[0], r['obj'], r['name'], r.get('cls'), r['size'], r['retail']))
print('jobs %d; paired functions: %s' % (len(jobs), dict(total)))
print('\n## code differs (module, object, function, class, int16 size, int16 address): %d' % len(rows))
for x in sorted(rows):
    print('\t'.join(str(v) for v in x))
print('\n## defined on one side only: %d' % len(onesided))
for x in onesided:
    print('\t'.join(x))

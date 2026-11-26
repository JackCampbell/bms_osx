#!/usr/bin/env python3
"""Prepare integration 12's APFS clone of the int11 objects for an incremental build.

usage: prepare_objs.py [--apply]      (without --apply: report only)

The generated makefiles don't track precompiled-header dependencies (the .gch rule depends only
on the header itself, and PCH users' .P files omit what the PCH includes), and a fresh checkout
is newer than every cloned object. So:
  1. every tracked file unchanged since BASE gets an old mtime, changed files keep a new one;
  2. a .gch whose own .P names a changed file is deleted, with all objects that include it;
  3. an object whose .P names a changed file is deleted;
  4. all objects of the three game projects are deleted (client_bms.vpc changed; full rebuild of all three);
  5. objects with no rule in the current makefile (removed TUs) are deleted;
  6. all linked outputs are deleted, so every module relinks.
Projects new in this round (the three UI modules) have no cloned objects and build from nothing.
"""
import csv, glob, os, re, subprocess, sys, time

SRC = '/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-int-12'
OBJS = '/Volumes/Expansion/mac-ports/blackmesa-work/int12/objs'
PLAN = '/Volumes/Storage/sco/bms-survey/int12-scratch/plan.tsv'
BASE = '46a7fc843'
NEW = {'gameui2', 'blackmesaui', 'vaudio_vorbis'}
VAR = 'int3-i3'
OLD = time.mktime((2026, 1, 1, 0, 0, 0, 0, 0, -1))
GAME = {'server_linux32_bms.mak': '_server_bms', 'server_linux32_srv_bms.mak': '_srv_server_bms',
        'client_linux32_bms.mak': '_client_bms'}
apply = '--apply' in sys.argv


def git(*a):
    return subprocess.check_output(['git', '-C', SRC] + list(a)).decode()


changed = set(git('diff', '--name-only', BASE).split())
changed_l = {c.lower() for c in changed}

if apply:
    for f in git('ls-files', '-z').split('\0'):
        p = os.path.join(SRC, f)
        if f and f not in changed and os.path.isfile(p) and not os.path.islink(p):
            os.utime(p, (OLD, OLD))
    for f in changed:
        p = os.path.join(SRC, f)
        if os.path.isfile(p):
            os.utime(p)


def deps(pfile, projdir):
    text = open(pfile, errors='replace').read().replace('\\\n', ' ')
    first = text.split('\n', 1)[0]
    out = set()
    for tok in first.split(':', 1)[1].split() if ':' in first else []:
        if not tok.startswith('/'):
            tok = os.path.join('/workspace/src', projdir, tok)
        tok = os.path.normpath(tok)
        if tok.startswith('/workspace/src/'):
            out.add(tok[len('/workspace/src/'):].lower())
    return out


plan = []
for line in open(PLAN):
    if line.startswith('#') or not line.strip():
        continue
    r = line.rstrip('\n').split('\t')
    suffix = GAME.get(r[1], '' if r[5] == '-' else r[5])
    plan.append((r[0], r[1], r[4], suffix))

delete, why = [], {}
total_obj = 0
for projdir, mak, output, suffix in plan:
    d = os.path.join(OBJS, '%s_obj_%s%s' % (projdir.replace('/', '_'), VAR, suffix))
    if projdir in NEW:
        if os.path.isdir(d) and glob.glob(d + '/*.o'):
            sys.exit('new project %s already has objects' % projdir)
        continue
    if not os.path.isdir(d):
        sys.exit('no object dir %s' % d)
    mk = open(os.path.join(SRC, projdir, mak), errors='replace').read()
    rules = {m.group(1) for m in re.finditer(r'^\$\(OBJ_DIR\)/(\S+)\.o :', mk, re.M)}
    # which PCH each object uses
    pch_of = {m.group(1): m.group(2) for m in re.finditer(
        r'^\$\(OBJ_DIR\)/(\S+)\.o : TARGET_PCH_FILE = \$\(OBJ_DIR\)/(\S+)$', mk, re.M)}
    objs = {os.path.basename(p)[:-2] for p in glob.glob(d + '/*.o')}
    total_obj += len(rules)
    bad_pch = set()
    for gch in glob.glob(d + '/*.gch'):
        h = os.path.basename(gch)[:-4]
        pf = os.path.join(d, h + '.P')
        if mak in GAME or not os.path.exists(pf) or deps(pf, projdir) & changed_l:
            bad_pch.add(h)
            delete.append(gch)
    for o in sorted(objs):
        pf = os.path.join(d, o + '.P')
        if o not in rules:
            reason = 'stale'
        elif mak in GAME:
            reason = 'game'
        elif pch_of.get(o) in bad_pch:
            reason = 'pch'
        elif not os.path.exists(pf):
            reason = 'nodeps'
        elif deps(pf, projdir) & changed_l:
            reason = 'dep'
        else:
            continue
        why.setdefault((projdir, mak, reason), []).append(o)
        delete.append(os.path.join(d, o + '.o'))
        if reason == 'stale' and os.path.exists(pf):
            delete.append(pf)
    for p in glob.glob(d + '/*'):
        base = os.path.basename(p)
        if base.endswith('.so') or base == os.path.basename(output) and not base.endswith('.a'):
            if os.path.isfile(p) or os.path.islink(p):
                delete.append(p)
                why.setdefault((projdir, mak, 'linked'), []).append(base)
    new = rules - objs
    if new:
        why[(projdir, mak, 'new')] = sorted(new)

counts = {}
for (projdir, mak, reason), os_ in sorted(why.items()):
    counts[reason] = counts.get(reason, 0) + len(os_)
    if reason in ('stale', 'new', 'dep', 'pch', 'nodeps'):
        print('%-28s %-38s %-6s %4d %s' % (projdir, mak, reason, len(os_),
              ' '.join(os_[:6]) + (' ...' if len(os_) > 6 else '')))
print('changed files: %d; rules in plan: %d; ' % (len(changed), total_obj) +
      ', '.join('%s %d' % kv for kv in sorted(counts.items())))
if apply:
    for p in set(delete):
        os.remove(p)
    # makefiles: old mtime outside the game projects, so unchanged objects stay current
    for projdir, mak, _, _ in plan:
        if mak not in GAME:
            os.utime(os.path.join(SRC, projdir, mak), (OLD, OLD))
    print('applied: %d files deleted' % len(set(delete)))

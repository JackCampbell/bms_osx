#!/usr/bin/env python3
"""IPA inline decisions of one TU (from -fdump-ipa-inline-details) in GCC's order, with retail's evidence.
usage: inlcmp.py <dump .048i.inline> [--from BADNESS] [--to BADNESS] [--callee REGEX] [--all]
For each small-function edge: badness, frequency, our decision, then how often retail's caller calls the
callee out of line (rN) next to how often ours does (oN, from tucc.sh's object if given with --obj).
A '!' marks edges where retail calls the callee more often than ours (retail did not inline some edge
that we did) or less often (retail inlined one we didn't). Without --all only marked edges are printed.
Retail text: obj_logs/s11/server_srv.dis."""
import argparse, os, re, subprocess
from collections import Counter, defaultdict

SRC = os.path.abspath(os.path.join(os.path.dirname(__file__), '../../../..'))
RDIS = os.path.join(SRC, 'obj_logs/s11/server_srv.dis')
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'

ap = argparse.ArgumentParser()
ap.add_argument('dump')
ap.add_argument('--obj')
ap.add_argument('--from', dest='lo', type=float, default=-1e18)
ap.add_argument('--to', dest='hi', type=float, default=1e18)
ap.add_argument('--callee')
ap.add_argument('--all', action='store_true')
a = ap.parse_args()


def qual(sig):
    """'virtual void A::B(int) const' -> 'A::B(int) const' (drop return type / virtual / static)."""
    sig = sig.strip()
    depth = 0
    for i, ch in enumerate(sig):
        if ch in '<(':
            depth += 1
            if ch == '(' and depth == 1:
                head = sig[:i]
                j = len(head)
                d2 = 0
                while j > 0:
                    c = head[j - 1]
                    if c == '>':
                        d2 += 1
                    elif c == '<':
                        d2 -= 1
                    elif c == ' ' and d2 == 0:
                        break
                    j -= 1
                return (head[j:] + sig[i:]).replace('*', '').strip()
        elif ch in '>)':
            depth -= 1
    return sig


edges = []
cur = None
with open(a.dump) as f:
    for ln in f:
        if ln.startswith('Considering '):
            m = re.match(r'Considering (.*) with -?\d+ size', ln)
            cur = {'callee': m.group(1) if m else ln[12:].strip()}
            continue
        if cur is None:
            continue
        m = re.search(r' to be inlined into (.*) in (\S+):(\d+)', ln)
        if m:
            cur['caller'] = m.group(1); cur['line'] = m.group(3); continue
        m = re.search(r'Estimated badness is (-?[\d.e+]+), frequency ([\d.]+)', ln)
        if m:
            cur['bad'] = float(m.group(1)); cur['fr'] = m.group(2); continue
        if 'Inlined into' in ln or ' not inlinable' in ln or 'not inlinable:' in ln:
            if 'caller' in cur:
                cur['res'] = 'INL' if 'Inlined into' in ln else 'no: ' + ln.strip().split(', ')[-1][:40]
                edges.append(cur)
            cur = None


def calls(lines, names, callees):
    hdr = re.compile(r'^[0-9a-f]+ <(.+)>:$')
    cnt = defaultdict(Counter)
    fn = None
    for ln in lines:
        m = hdr.match(ln)
        if m:
            fn = re.sub(r' \[clone [^\]]+\]', '', m.group(1)).replace('*', '')
            fn = fn if fn in names else None
            if fn is not None:
                cnt[fn]
            continue
        if fn is None or ('call' not in ln and 'R_386_P' not in ln):
            continue
        if '+0x' in ln and 'call' in ln:
            continue
        for c in callees:
            if c in ln.replace('*', ''):
                cnt[fn][c] += 1
    return cnt


callers = {qual(e['caller']) for e in edges}
callees = {qual(e['callee']) for e in edges}
with open(RDIS) as f:
    rc = calls(f, callers, callees)
oc = None
if a.obj:
    txt = subprocess.run([OBJDUMP, '-dr', '--demangle', '--no-show-raw-insn', a.obj],
                         capture_output=True, text=True).stdout.splitlines()
    oc = calls(txt, callers, callees)
for e in edges:
    if not (a.lo <= e['bad'] <= a.hi):
        continue
    if a.callee and not re.search(a.callee, e['callee']):
        continue
    cr, ce = qual(e['caller']), qual(e['callee'])
    r = rc.get(cr, Counter())[ce] if cr in rc else '?'
    o = oc.get(cr, Counter())[ce] if oc is not None and cr in oc else '?'
    mark = '!' if (o != '?' and r != '?' and r != o) else ' '
    if mark == '!' or a.all:
        print('%s %9.0f fr %-5s %-4s r%s o%s  %s  <-  %s:%s' % (mark, e['bad'], e['fr'], e['res'][:20], r, o,
                                                         ce[:60], cr[:60], e['line']))

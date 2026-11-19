#!/usr/bin/env python3
"""Reorder a TU's top-level function definitions to retail address order.

usage: reorder.py TU [--after KEY@START_RE@END_RE ...] [--dry]
Function chunks (a column-0 line with 'A::B(' up to the next column-0 '}', plus the comment lines
right above it) are sorted by the address of the retail function with the same 'Class::Name' key
(server manifest). Chunks without a retail match keep their position relative to the next matched
chunk. Everything before the first function stays in place. '--after KEY@START@END' moves the
non-function block whose first line matches START (regex) through the line matching END to just
after the chunk KEY (e.g. a datadesc or schedule block).
"""
import json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
FRE = re.compile(r'(\w+)::(~?\w+)\s*\(')


def key_of_dem(dem):
    head = dem.split('(')[0]
    parts = head.split('::')
    return '::'.join(parts[-2:])


def main():
    tu = sys.argv[1]
    dry = '--dry' in sys.argv
    moves = []
    for i, a in enumerate(sys.argv):
        if a == '--after':
            k, s, e = sys.argv[i + 1].split('@')
            moves.append((k, s, e))
    d = json.load(open(os.path.join(TREE, 'devtools/bytematch/bms/manifest-server/server.manifest.json')))
    ff = d['function_fields']
    t = next(t for t in d['tus'] if t['basename'] == tu + '.cpp')
    rank = {}
    for f in sorted((dict(zip(ff, f)) for f in t['functions']), key=lambda f: f['srv']):
        if f['phase'] == 'text' and f['kind'] != 'startup' and f['dem']:
            rank.setdefault(key_of_dem(f['dem']), len(rank))
    path = os.path.join(TREE, 'game/server/bms', tu + '.cpp')
    src = open(path).read().split('\n')
    n = len(src)
    # pull out moved blocks first
    blocks = {}
    for k, s, e in moves:
        a = next(i for i in range(n) if re.match(s, src[i]))
        b = next(i for i in range(a, n) if re.match(e, src[i]))
        while b + 1 < n and src[b + 1] == '':
            b += 1
        blocks[k] = src[a:b + 1]
        src = src[:a] + src[b + 1:]
        n = len(src)
    items = []  # (kind, key, lines)
    i = 0
    cur = []
    while i < n:
        line = src[i]
        m = FRE.search(line) if line[:1].isalpha() and ';' not in line and not re.match(r'[A-Z_]+\(', line) else None
        if m:
            k = i
            while k > 0 and cur and src[k - 1].startswith('//'):
                k -= 1
            ncom = i - k
            if ncom:
                cur = cur[:-ncom]
            if cur:
                items.append(('T', None, cur))
            cur = []
            j = i
            while j < n and src[j] != '}':
                j += 1
            body = src[k:j + 1]
            while j + 1 < n and src[j + 1] == '':
                j += 1
                body.append('')
            items.append(('F', m.group(1) + '::' + m.group(2), body))
            i = j + 1
        else:
            cur.append(line)
            i += 1
    if cur:
        items.append(('T', None, cur))
    first = next(x for x, it in enumerate(items) if it[0] == 'F')
    lastf = max(x for x, it in enumerate(items) if it[0] == 'F')
    head, mid, tail = items[:first], items[first:lastf + 1], items[lastf + 1:]
    funcs = [it for it in mid if it[0] == 'F']
    others = [it for it in mid if it[0] == 'T' and any(l.strip() for l in it[2])]
    if others:
        print('non-function text between functions (kept after its preceding function):', file=sys.stderr)
        for o in others:
            print('  ' + o[2][0][:80], file=sys.stderr)
    # unmatched functions sort right before the next matched one
    big = len(rank) + 1
    keyed = []
    nxt = big
    for it in reversed(mid):
        if it[0] == 'F' and it[1] in rank:
            nxt = rank[it[1]]
        keyed.append((nxt, it))
    keyed.reverse()
    order = sorted(range(len(keyed)), key=lambda x: (keyed[x][0], x))
    out = [l for it in head for l in it[2]]
    for x in order:
        it = keyed[x][1]
        out += it[2]
        if it[0] == 'F' and it[1] in blocks:
            out += blocks.pop(it[1])
    for it in tail:
        out += it[2]
    for k, b in blocks.items():
        print(f'warning: anchor {k} not found; block appended', file=sys.stderr)
        out += b
    if dry:
        for x in order:
            it = keyed[x][1]
            print(it[0], it[1], rank.get(it[1]))
        return
    open(path, 'w').write('\n'.join(out))


if __name__ == '__main__':
    main()

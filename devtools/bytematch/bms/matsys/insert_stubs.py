#!/usr/bin/env python3
"""Insert stub method declarations into a class body in retail vtable order.

usage: insert_stubs.py <file.cpp> <ClassName> <retail module stem> <table index> <stubs file>

<stubs file> lines: '<name>|<full declaration text>' (one per new method). Each declaration is
inserted after the declaration (in our class body) of the nearest preceding retail slot whose
function name we already declare. Matching is by bare function name (first overload wins).
"""
import sys, re, json

RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'


def bare(slot):
    head = slot.split('(')[0]
    return head.split('::')[-1]


def main():
    path, cls, mod, tix, stubf = sys.argv[1:6]
    slots = json.load(open(f'{RETAIL}/{mod}.json'))['classes'][cls]['tables'][int(tix)]['slots']
    stubs = [l.rstrip('\n').split('|', 1) for l in open(stubf) if '|' in l]
    src = open(path).read()
    start = re.search(r'\nclass ' + re.escape(cls) + r'\b[^;]*?\n\{', src).end()
    depth, i = 1, start
    while depth:
        c = src[i]
        depth += c == '{'
        depth -= c == '}'
        i += 1
    body = src[start:i - 1]
    lines = body.split('\n')

    def decl_line(name):
        rx = re.compile(r'^\s*(virtual\s+)?[\w:<>\*&\s,]*?\b' + re.escape(name) + r'\s*\(')
        for k, l in enumerate(lines):
            if rx.match(l) and 'return' not in l.split('(')[0]:
                # skip to end of this member (closing brace at same indent or ';')
                ind = len(l) - len(l.lstrip('\t'))
                j = k
                if '{' in l and l.count('{') == l.count('}'):
                    return j
                if l.rstrip().endswith(';') or l.rstrip().endswith('OVERRIDE;'):
                    return j
                while j + 1 < len(lines):
                    j += 1
                    if lines[j].strip() == '}' and len(lines[j]) - len(lines[j].lstrip('\t')) == ind:
                        return j
                    if lines[j].rstrip().endswith(';') and '{' not in ''.join(lines[k:j + 1]):
                        return j
                return j
        return None

    order = [bare(s) for s in slots]
    for name, text in stubs:
        if name not in order:
            print('not in retail table:', name)
            continue
        pos = order.index(name)
        at = None
        for p in range(pos - 1, -1, -1):
            if any(n == order[p] for n, _ in stubs[:stubs.index([name, text])]) or True:
                at = decl_line(order[p])
                if at is not None:
                    break
        if at is None:
            print('no anchor for', name)
            continue
        lines.insert(at + 1, text)
    newbody = '\n'.join(lines)
    open(path, 'w').write(src[:start] + newbody + src[i - 1:])


if __name__ == '__main__':
    main()

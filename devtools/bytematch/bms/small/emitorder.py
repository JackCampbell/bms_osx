#!/usr/bin/env python3
"""Predict GCC 4.8's function emission order for one TU from its -fdump-ipa-cgraph dump.

usage: emitorder.py <tu>.000i.cgraph [regex]

Reads the "Optimized Symbol table" (the symtab right before expand_all_functions) and replays
ipa_reverse_postorder (gcc-4.8 ipa-utils.c): two passes over the function list (newest node
first); pass 0 starts only from non-address-taken, non-inline-copy functions that are not
"only called directly"; a depth-first walk follows callers (and alias references) and appends
nodes in postorder; expansion runs that array backwards. Prints the predicted emission order
of functions that get a body, with the node whose walk first reached each one ("via"), so the
reason a function is emitted late can be read off. Only lines matching regex are printed.
"""
import re, subprocess, sys

path = sys.argv[1]
pat = re.compile(sys.argv[2]) if len(sys.argv) > 2 else None
text = open(path).read()
text = text[text.index('Optimized Symbol table:'):]
head = re.compile(r'^(\S+)/(\d+) \((.*)\) @0x[0-9a-f]+$')
nodes, order, cur = {}, [], None
for line in text.splitlines():
    m = head.match(line)
    if m:
        key = int(m.group(2))
        if key in nodes:
            break  # second dump of the same table
        cur = dict(name=m.group(1), uid=key, type=None, lines=[])
        nodes[key] = cur
        order.append(key)
    elif cur is not None:
        cur['lines'].append(line)

edge = re.compile(r'(\S+)/(\d+) ')
for n in nodes.values():
    L = n['lines']
    get = lambda p: next((l[len(p):] for l in L if l.startswith(p)), '')
    n['type'] = get('  Type: ')
    vis = get('  Visibility: ').split()
    n['addr'] = any(l.startswith('  Address is taken.') for l in L)
    n['inl'] = any(' is inline copy in ' in l for l in L)
    n['alias'] = any(l.startswith('  Alias of ') for l in L)
    n['thunk'] = any(l.startswith('  Thunk of ') for l in L)
    n['virtual'] = 'virtual' in vis
    n['force'] = 'force_output' in vis
    n['local'] = 'prevailing_def_ironly' in vis
    n['external'] = 'external' in vis
    n['ctor'] = 'constructor' in vis or 'destructor' in vis
    flags = get('  Function flags: ').split()
    n['body'] = 'body' in flags
    n['callers'] = [int(u) for _, u in edge.findall(get('  Called by: '))]
    n['alias_refs'] = [int(u) for _, u in re.findall(r'(\S+)/(\d+) \(alias\)', get('  Referring: '))]

funcs = [nodes[k] for k in order if nodes[k]['type'] == 'function']

def only_direct(n):
    return not (n['force'] or n['addr'] or n['virtual'] or n['ctor'] or not (n['local'] or n['external']))

aux, post, via = set(), [], {}
for pss in (0, 1):
    for n in funcs:
        if n['uid'] in aux:
            continue
        if not pss and (n['addr'] or n['inl'] or n['alias'] or n['thunk'] or only_direct(n)):
            continue
        root = n['uid']
        aux.add(root)
        stack = [[root, list(nodes[root]['callers']), list(nodes[root]['alias_refs'])]]
        while stack:
            while True:
                top = stack[-1]
                nxt = None
                while top[1] and nxt is None:
                    nxt = top[1].pop(0)
                while top[2] and nxt is None:
                    nxt = top[2].pop(0)
                if nxt is None:
                    break
                if nxt not in aux and nxt in nodes:
                    aux.add(nxt)
                    stack.append([nxt, list(nodes[nxt]['callers']), list(nodes[nxt]['alias_refs'])])
            u = stack.pop()[0]
            post.append(u)
            via[u] = (pss, root)

names = [nodes[u]['name'] for u in reversed(post)]
dem = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names + [nodes[v[1]]['name'] for v in via.values()]),
                     capture_output=True, text=True).stdout.splitlines()
dmap = dict(zip(names + [nodes[v[1]]['name'] for v in via.values()], dem))
i = 0
for u in reversed(post):
    n = nodes[u]
    if not n['body'] or n['inl'] or n['alias'] or n['thunk'] or n['external']:
        continue
    i += 1
    pss, root = via[u]
    s = f"{i:4d} p{pss} {dmap[n['name']]}   via {dmap[nodes[root]['name']]}/{root}"
    if not pat or pat.search(s):
        print(s)

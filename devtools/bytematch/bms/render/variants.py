#!/usr/bin/env python3
"""Compile source variants of one stdshader_dx9 TU side by side and diff one function against retail.

usage: variants.py <tu> <symbol regex> <variants.txt>
variants.txt holds blocks separated by lines '=== name'; each block is 'OLD' text, a line '---',
then 'NEW' text, applied to materialsystem/stdshaders/<tu>.cpp (several OLD/NEW pairs per variant
are separated by '+++'). Runs at most JOBS (default 3) one.sh containers at once; the copies are
named <tu>__<name>.cpp and removed afterwards.
"""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
SD = os.path.join(SRC, 'materialsystem', 'stdshaders')


def parse(path):
    out, name, buf = [], None, []
    for line in open(path).read().split('\n'):
        if line.startswith('=== '):
            if name: out.append((name, '\n'.join(buf)))
            name, buf = line[4:].strip(), []
        else:
            buf.append(line)
    if name: out.append((name, '\n'.join(buf)))
    return out


def run(tu, sym, name, body):
    text = open(os.path.join(SD, tu + '.cpp')).read()
    for pair in body.split('\n+++\n'):
        old, new = pair.split('\n---\n')
        old, new = old.strip('\n'), new.strip('\n')
        if old not in text:
            return f'{name}: OLD text not found'
        text = text.replace(old, new, 1)
    f = f'{tu}__{name}'
    open(os.path.join(SD, f + '.cpp'), 'w').write(text)
    try:
        r = subprocess.run([os.path.join(HERE, 'one.sh'), f, sym], capture_output=True, text=True,
                           env=dict(os.environ))
        return f'{name}: ' + ' '.join(r.stdout.split())
    finally:
        os.remove(os.path.join(SD, f + '.cpp'))


tu, sym, vf = sys.argv[1:4]
with ThreadPoolExecutor(int(os.environ.get('JOBS', 3))) as ex:
    for line in ex.map(lambda v: run(tu, sym, *v), parse(vf)):
        print(line)

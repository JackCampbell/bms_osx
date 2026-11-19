#!/usr/bin/env python3
"""For each lane TU whose suggested (non-stub) file exists, point its client_bms.vpc line at it
(same position) and delete the empty stub. usage: rename.py"""
import os, re, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-npc-weapons.txt'
VPC = os.path.join(TREE, 'game/client/client_bms.vpc')
txt = open(VPC).read()
for l in open(LIST):
    if not l.strip():
        continue
    path, rest = l.split('\t', 1)
    stub = re.search(r'stub (\S+?),', rest).group(1)
    if path == stub or not os.path.exists(os.path.join(TREE, path)):
        continue
    old = '"' + stub[len('game/client/'):].replace('/', '\\') + '"'
    new = '"' + path[len('game/client/'):].replace('/', '\\') + '"'
    if old in txt:
        txt = txt.replace(old, new)
        sp = os.path.join(TREE, stub)
        if os.path.exists(sp) and os.path.getsize(sp) == 0:
            subprocess.run(['git', 'rm', '-q', stub], cwd=TREE)
        print('renamed', stub, '->', path)
open(VPC, 'w').write(txt)

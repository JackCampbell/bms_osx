#!/usr/bin/env python3
"""Splice aiblock.py output into a TU: variables and enums before `class CLASS`, declarations into the
class's AI_BEGIN_CUSTOM_NPC block (replacing its old contents).

usage: aiapply.py FILE CLASS AIBLOCK_OUTPUT [--no-defs]
"""
import re, sys


def main():
    path, cls, gen = sys.argv[1:4]
    t = open(gen).read()
    defs = t[:t.index('// ---- block')]
    members = re.findall(r'^MEMBER (\w+)$', defs, re.M)
    defs = re.sub(r'^MEMBER \w+\n', '', defs, flags=re.M)
    block = t[t.index('// ---- block') + len('// ---- block\n'):]
    defs = re.sub(r'^// ---- .*\n', '', defs, flags=re.M).strip()
    s = open(path).read()
    kept = []
    for chunk in re.split(r'\n(?=enum\n)', defs):
        names = re.findall(r'^\t(\w+)', chunk, re.M) if chunk.startswith('enum') else []
        clash = [n for n in names if re.search(r'\b' + n + r'\b', s)]
        if clash:
            print(f'{path}: skipping enum starting {names[0]} (already has {clash[0]}); check values by hand')
            continue
        kept.append(chunk)
    defs = '\n'.join(kept).strip()
    if '--no-defs' not in sys.argv and defs:
        m = re.search(r'^class ' + re.escape(cls) + r'\b', s, re.M)
        s = s[:m.start()] + defs + '\n\n' + s[m.start():]
    if members:
        m = re.search(r'^class ' + re.escape(cls) + r'\b', s, re.M)
        k = s.index('\tDEFINE_CUSTOM_AI;', m.end())
        s = s[:k] + ''.join(f'\tstatic int {n};\n' for n in members) + '\n' + s[k:]
        m = re.search(r'AI_BEGIN_CUSTOM_NPC\(\s*\w+,\s*' + re.escape(cls) + r'\s*\)\n', s)
        s = s[:m.start()] + ''.join(f'int {cls}::{n};\n' for n in members) + '\n' + s[m.start():]
    m = re.search(r'AI_BEGIN_CUSTOM_NPC\(\s*\w+,\s*' + re.escape(cls) + r'\s*\)\n', s)
    j = s.index('AI_END_CUSTOM_NPC()', m.end())
    s = s[:m.end()] + block.rstrip() + '\n\n' + s[j:]
    open(path, 'w').write(s)


if __name__ == '__main__':
    main()

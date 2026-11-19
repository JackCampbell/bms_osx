#!/usr/bin/env python3
"""Compact a dectu.sh Ghidra decompile for reading: drops generated functions (datadesc, send
tables, factories, thunks, static init), local declarations and blank lines, and collapses the
recurring expansions (inlined ConVar getters, edict change-tracking blocks, prediction-filter
loops) into one-line pseudo calls.

usage: dcomp.py <tu basename> [function-name regex]
"""
import os, re, sys

DEC = '/Volumes/Expansion/mac-ports/blackmesa-work/cb-weapons3/dec'
SKIP = re.compile(r'DataMapInit|ServerClassInit|CEntityFactory|_ZThn|_ZTv|GetDataDescMap|GetBaseMap|'
                  r'GetServerClass|YouForgotToImplement|__tcf_|_GLOBAL__sub_I|NetworkStateChanged_')
DECL = re.compile(r'^\s+(undefined\d?|float|int|uint|ushort|short|byte|char|bool|code|longdouble|double|'
                  r'undefined\d \*|float \*|int \*|uint \*|ushort \*|byte \*|char \*|code \*\*?)\s*\**\s*[\w\[\]]+;$')
CVAR = re.compile(r'if \(\(undefined1 \*\)(\w+)\._28_4_ == \1\) \{\s*(\w+) = \(float\)\(\1\._44_4_ \^ [^;]*;\s*\}\s*'
                  r'else \{\s*\w+ = \(longdouble\)\s*\(\*\*\(code \*\*\)\(\*\(int \*\)\1\._28_4_ \+ 0x2c\)\)\s*'
                  r'\(\1\._28_4_\);\s*\2 = \(float\)\w+;\s*\}', re.S)
PRED = re.compile(r'for \(iVar\d+ = _ZN17IPredictionSystem20g_pPredictionSystemsE;.*?\+ (1|-1);\s*\}', re.S)


def collapse_statechange(body):
    # Edict change-tracking expansion: from 'if (*(char *)(X + 0x5c) == ...' / '(char)param_1[0x17]'
    # up to the matching '| 1;' fallback. Replace by STATECHANGED(<offsets seen>).
    out, i = [], 0
    lines = body.split('\n')
    while i < len(lines):
        l = lines[i]
        m = re.search(r"\(char\)param_1\[0x17\] == '\\0'|\((\w+) \+ 0x5c\) == '\\0'", l)
        if m:
            depth, j, offs = 0, i, set()
            while j < len(lines):
                depth += lines[j].count('{') - lines[j].count('}')
                offs.update(re.findall(r'= (0x[0-9a-f]+);\s*$', lines[j]) if 'SharedChangeInfo' in lines[j] or 'puVar' in lines[j] else [])
                if '| 1;' in lines[j] and depth <= 1:
                    j += 1
                    while j < len(lines) and lines[j].strip() == '}':
                        j += 1
                    break
                j += 1
            out.append(re.match(r'\s*', l).group(0) + 'STATECHANGED(%s);' % ','.join(sorted(offs)))
            i = j
            continue
        out.append(l)
        i += 1
    return '\n'.join(out)


def main():
    tu = sys.argv[1]
    want = re.compile(sys.argv[2]) if len(sys.argv) > 2 else None
    text = open(os.path.join(DEC, os.path.basename(tu).replace('.cpp', '') + '.c')).read()
    for chunk in re.split(r'\n(?=// ==== )', text):
        head = chunk.split('\n', 1)[0]
        if not head.startswith('// ===='):
            continue
        name = head.split()[-1]
        if SKIP.search(name) or (want and not want.search(name)):
            continue
        body = chunk.split('\n', 1)[1] if '\n' in chunk else ''
        body = CVAR.sub(lambda m: '%s = %s.GetFloat();' % (m.group(2), m.group(1)), body)
        body = PRED.sub(lambda m: 'PREDICTION_FILTER(%s);' % ('off' if m.group(1) == '1' else 'on'), body)
        body = collapse_statechange(body)
        keep = []
        for l in body.split('\n'):
            s = l.rstrip()
            if not s.strip() or 'WARNING' in s or DECL.match(s) or 'puStack_14 = ' in s:
                continue
            keep.append(s)
        print('== ' + name)
        print('\n'.join(keep))


if __name__ == '__main__':
    main()

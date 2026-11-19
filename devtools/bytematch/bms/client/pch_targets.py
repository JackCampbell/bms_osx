#!/usr/bin/env python3
"""Emit make lines that force-include the VPC precompiled header per object.

usage: pch_targets.py <makefile> <vpc> [...]   (prints to stdout; append to the makefile)

The leak's VPC generator compiles every "Use Precompiled Header" TU with `-include <pch>`;
the SDK vpc_linux drops that. The client project uses cbase.h project-wide, so every object
gets `-include cbase.h` except files a VPC marks "Not Using Precompiled Headers" (a $File
statement, possibly a continued list, followed by a block with that setting) and the empty
Crowbar stubs. ENV_CXXFLAGS is part of the recursive CXXFLAGS and not set on the command line,
so a target-specific append reaches only that object.
"""
import os, re, sys

PCH = '/workspace/src/game/client/cbase.h'


def no_pch_files(vpc):
    text = open(vpc, errors='replace').read()
    out = set()
    for m in re.finditer(r'\$File((?:\s*"[^"]+"\s*(?:\[[^\]]*\])?\s*\\?)+)\s*\{', text):
        depth, i = 1, m.end()
        while depth and i < len(text):
            depth += {'{': 1, '}': -1}.get(text[i], 0)
            i += 1
        if 'Not Using Precompiled Headers' in text[m.end():i]:
            for f in re.findall(r'"([^"]+)"', m.group(1)):
                out.add(os.path.basename(f.replace('\\', '/')).lower())
    return out


def main():
    mak, vpcs = sys.argv[1], sys.argv[2:]
    skip = set()
    for v in vpcs:
        skip |= no_pch_files(v)
    for line in open(mak):
        if not (line.startswith('$(OBJ_DIR)/') and '.o : ' in line):
            continue
        obj = line.split()[0]
        src = line.split()[2]
        base = os.path.basename(src).lower()
        if base in skip or not base.endswith('.cpp') or '/bms/init_' in src:
            continue
        print(f'{obj}: ENV_CXXFLAGS += -include {PCH}')


if __name__ == '__main__':
    main()

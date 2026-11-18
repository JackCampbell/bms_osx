#!/usr/bin/env python3
"""Move each `#ifndef WIN32 / #pragma implementation ... / #endif` block of the ivp sources above
the first #include that precedes it, so the pragma takes effect even when the fork's extra
header includes (ivp_real_object.hxx -> ivp_actuator.hxx, ivp_controller.hxx ->
ivp_environment.hxx, hk_physics) pull the named header in through ivp_physics.hxx.
The lines in between only shift down by the block size; nothing after the block moves.

usage: hoist_pragmas.py <file.cxx|dir> [...]   (prints the files it changed)
"""
import sys, os, re

BLOCK = re.compile(r'^#ifndef WIN32\n(?:#\s*pragma implementation[^\n]*\n)+#endif[^\n]*\n', re.M)


def fix(p):
    raw = open(p, 'rb').read().decode('latin1')
    crlf = '\r\n' in raw
    s = raw.replace('\r\n', '\n')
    m = BLOCK.search(s)
    if not m:
        return
    inc = re.search(r'^#\s*include\b', s, re.M)
    if not inc or inc.start() > m.start():
        return
    blk = m.group(0)
    s = s[:inc.start()] + blk + s[inc.start():m.start()] + s[m.end():]
    if crlf:
        s = s.replace('\n', '\r\n')
    open(p, 'wb').write(s.encode('latin1'))
    print(p)


for a in sys.argv[1:]:
    if os.path.isdir(a):
        for d, _, fs in os.walk(a):
            for f in sorted(fs):
                if f.endswith(('.cxx', '.cpp')):
                    fix(os.path.join(d, f))
    else:
        fix(a)

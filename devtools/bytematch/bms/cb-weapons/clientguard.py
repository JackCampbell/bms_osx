#!/usr/bin/env python3
# Make a server-only shared TU compile with CLIENT_DLL: the includes after cbase.h and the
# code after memdbgon.h go under #ifndef CLIENT_DLL. Blank lines are reused where possible so
# that __LINE__ values stay as they were.
# usage: clientguard.py <file.cpp>...
import sys

for path in sys.argv[1:]:
    L = open(path).read().split('\n')
    cb = next(i for i, l in enumerate(L) if l.startswith('#include "cbase.h"'))
    mc = next(i for i, l in enumerate(L) if l.startswith('// memdbgon'))
    mi = next(i for i, l in enumerate(L) if 'tier0/memdbgon.h' in l)
    out = L[:cb + 1]
    inc = L[cb + 1:mc]
    if any(l.strip() for l in inc):
        out.append('#ifndef CLIENT_DLL')
        if inc and inc[-1] == '':
            inc = inc[:-1] + ['#endif']
        else:
            inc = inc + ['#endif']
        if inc[0] == '':
            inc = inc[1:]
    out += inc + L[mc:mi + 1]
    rest = L[mi + 1:]
    while rest and rest[-1] == '':
        rest.pop()
    if rest and rest[0] == '':
        rest[0] = '#ifndef CLIENT_DLL'
    else:
        rest.insert(0, '#ifndef CLIENT_DLL')
    out += rest + ['#endif // !CLIENT_DLL', '']
    open(path, 'w').write('\n'.join(out))

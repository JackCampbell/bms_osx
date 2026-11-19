#!/usr/bin/env python3
"""Name the (engine button code, Qt key) pairs recovered from retail initializeSourceEngineKeyCodesMapping
(ghidra/keypairs.json, parsed from the decompile) through Qt's Key/MouseButton enums and the engine client's
KeyCode enum; writes the map-insert lines used in blackmesaui/BlackMesaEngineKeyCodes.cpp to /tmp/keylines.json."""
import re,json
qn=open('/Volumes/Expansion/mac-ports/blackmesa-work/ui-r2/qt-5.9.9/qtbase-opensource-src-5.9.9/src/corelib/global/qnamespace.h').read()
def enum(name):
    i=qn.index('enum %s {'%name); j=qn.index('};',i); d={}
    for m in re.finditer(r'^\s*(\w+)\s*=\s*(0x[0-9a-fA-F]+|\d+)',qn[i:j],re.M):
        d.setdefault(int(m.group(2),0),m.group(1))
    return d
qt=enum('Key'); mb=enum('MouseButton')
h=open('blackmesaui/BlackMesaUIEngineClient.h').read()
i=h.index('enum KeyCode'); j=h.index('};',i)
kc={}
for m in re.finditer(r'^\s*(\w+)\s*=\s*(-?\d+)',h[i:j],re.M):
    n,v=m.group(1),int(m.group(2))
    if re.search(r'_(FIRST|LAST|COUNT)$|^BUTTON_CODE|NONE$',n): continue
    kc.setdefault(v,n)
pairs=json.load(open('/Volumes/Expansion/mac-ports/blackmesa-work/ui-r2/ghidra/keypairs.json'))
lines=[]
for k,v in pairs:
    kn=kc.get(k)
    qnm=mb.get(v) if kn.startswith('MOUSE_') else qt.get(v)
    if not qnm: print('MISSING',k,v,kn); continue
    lines.append('\ts_sourceEngineKeyCodesMapping[BlackMesaUIEngineClient::%s] = Qt::%s;' % (kn,qnm))
print(len(lines))
json.dump(lines,open('/tmp/keylines.json','w'))

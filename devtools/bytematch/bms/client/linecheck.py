#!/usr/bin/env python3
"""Check that edited files keep Valve's line numbering: for each file (path relative to the git
repo in the current directory), compare the logical line (after #line directives) of every unique,
non-trivial line in HEAD with the edited file and list the ones that moved.
usage: linecheck.py <file> ..."""
import re,subprocess,sys
def logical(text):
    out={}; ln=1
    for line in text.split('\n'):
        m=re.match(r'#line (\d+)',line)
        if m: ln=int(m.group(1)); continue
        out.setdefault(line,[]).append(ln); ln+=1
    return out
for f in sys.argv[1:]:
    base=subprocess.run(['git','show','HEAD:'+f],capture_output=True,text=True).stdout
    b=logical(base); n=logical(open(f).read()); bad=[]
    for k,v in b.items():
        if len(v)==1 and k in n and len(n[k])==1 and len(k.strip())>25 and v!=n[k]: bad.append((v,n[k],k.strip()[:60]))
    print(f,'mismatched unique lines:',len(bad)); [print(' ',x) for x in bad[:6]]

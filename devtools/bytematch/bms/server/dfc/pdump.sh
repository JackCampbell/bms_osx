#!/bin/bash
# pdump.sh NAME : profile_estimate dump of SetDamageForce for variant vNAME.txt -> dump/NAME.pe
cd "$(dirname "$0")"
python3 - "$1" <<'PY'
import sys
n=sys.argv[1]
t=open('tdi2.ii').read()
s=t.index('inline void CTakeDamageInfo::SetDamageForce( const Vector &damageForce )\n{')
e=t.index('\n}\n',s)+3
body=open(f'v{n}.txt').read(); pre=''
if '//PRE\n' in body: pre,body=body.split('//PRE\n',1)
t=t[:s]+body+'\n'+t[e:]
if pre:
    k=t.index('class CTakeDamageInfo\n'); t=t[:k]+pre+'\n'+t[k:]
open(f'dump/p_{n}.ii','w').write(t)
PY
docker exec sr2-dfc bash -c "cd /workspace/src/obj_logs/dfc/dump && g++-4.8 \$(cat ../flags.txt) -fdump-tree-profile_estimate-details -c -o /dev/null p_$1.ii"
f=dump/p_$1.ii.034t.profile_estimate
awk '/^;; Function .*SetDamageForce|^;; Function .*ClampDamageForce/{p=1} p&&/^;; Function/&&!/SetDamageForce|ClampDamageForce/{p=0} p' $f > dump/$1.pe
rm -f dump/p_$1.ii dump/p_$1.ii.*

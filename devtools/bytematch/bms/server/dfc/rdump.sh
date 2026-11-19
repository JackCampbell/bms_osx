#!/bin/bash
# rdump.sh NAME PASS FUNCREGEX : RTL/tree dump of one function for variant vNAME.txt -> dump/NAME.PASS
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
open(f'dump/r_{n}.ii','w').write(t)
PY
docker exec sr2-dfc bash -c "cd /workspace/src/obj_logs/dfc/dump && g++-4.8 \$(cat ../flags.txt) -fdump-$2 -c -o /dev/null r_$1.ii"
f=$(ls dump/r_$1.ii.* | head -1)
awk -v re="$3" '/^;; Function/{p=($0 ~ re)} p' $f > dump/$1.$(echo $2 | cut -d- -f2)
rm -f dump/r_$1.ii dump/r_$1.ii.*

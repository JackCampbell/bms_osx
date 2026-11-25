import json,sys
old,new,mod=sys.argv[1:4]
def load(p):
    rows=json.load(open(p)); return {r['name']:r for r in rows if r['status']!='unnamed'}
o=load(f'{old}/{mod}.json'); n=load(f'{new}/{mod}.json')
for k,r in o.items():
    if r['status']=='exact' and (k not in n or n[k]['status']!='exact'):
        print(mod, r['obj'], r['size'], k[:90], '->', (n.get(k) or {}).get('status','MISSING'), (n.get(k) or {}).get('cls'))

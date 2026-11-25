import json,sys,collections
old,new,mod=sys.argv[1:4]; objs=set(sys.argv[4:])
def load(p):
    rows=json.load(open(p)); return {(r['obj'],r['name']):r for r in rows if r['status']!='unnamed'}
o=load(f'{old}/{mod}.json'); n=load(f'{new}/{mod}.json')
for ob in objs:
    g=[(k[1][:70],r['size']) for k,r in n.items() if k[0]==ob and r['status']=='exact' and not (k in o and o[k]['status']=='exact')]
    l=[(k[1][:70],r['size']) for k,r in o.items() if k[0]==ob and r['status']=='exact' and not (k in n and n[k]['status']=='exact')]
    tot_o=sum(1 for k,r in o.items() if k[0]==ob); tot_n=sum(1 for k,r in n.items() if k[0]==ob)
    print(mod,ob,'old exact',sum(1 for k,r in o.items() if k[0]==ob and r['status']=='exact'),'/',tot_o,'new exact',sum(1 for k,r in n.items() if k[0]==ob and r['status']=='exact'),'/',tot_n,'gained',g,'lost',l)

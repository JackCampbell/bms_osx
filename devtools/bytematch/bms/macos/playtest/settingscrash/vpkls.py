#!/usr/bin/env python3
"""List or extract files from a VPK (v1/v2 directory tree): vpkls.py ls <x_dir.vpk> | vpkls.py x <x_dir.vpk> <prefix> <outdir>."""
import struct,sys,os
def entries(path):
    f=open(path,'rb'); sig,ver,treesize=struct.unpack('<III',f.read(12))
    hdr=12 if ver==1 else 28
    f.seek(hdr); tree=f.read(treesize)
    p=0
    def rs():
        nonlocal p
        e=tree.index(b'\0',p); s=tree[p:e].decode('latin1'); p=e+1; return s
    while True:
        ext=rs()
        if not ext: break
        while True:
            d=rs()
            if not d: break
            while True:
                n=rs()
                if not n: break
                crc,pre,arc,off,ln,term=struct.unpack('<IHHIIH',tree[p:p+18]); p+=18
                predata=tree[p:p+pre]; p+=pre
                yield f"{d}/{n}.{ext}",arc,off,ln,predata,hdr+treesize
def extract(dirpath,want,out):
    base=dirpath[:-len('_dir.vpk')]
    for name,arc,off,ln,pre,dataoff in entries(dirpath):
        if want(name):
            if arc==0x7fff: data=pre+open(dirpath,'rb').read()[dataoff+off:dataoff+off+ln]
            else:
                with open(f"{base}_{arc:03d}.vpk",'rb') as g: g.seek(off); data=pre+g.read(ln)
            dst=os.path.join(out,name); os.makedirs(os.path.dirname(dst),exist_ok=True); open(dst,'wb').write(data)
if __name__=='__main__':
    if sys.argv[1]=='ls':
        for e in entries(sys.argv[2]): print(e[0])
    else:
        extract(sys.argv[2],lambda n: n.startswith(sys.argv[3]),sys.argv[4])

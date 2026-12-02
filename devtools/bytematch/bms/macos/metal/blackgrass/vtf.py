import struct, sys, io
from PIL import Image
def dds(w,h,fourcc,data):
    hdr=struct.pack('<4sIIIIIII44xII4sIIIII5I', b'DDS ',124,0x1007|0x80000,h,w,len(data),0,1, 32,4,fourcc,0,0,0,0,0, 0x1000,0,0,0,0)
    return hdr+data
b=open(sys.argv[1],'rb').read()
w,h=struct.unpack_from('<HH',b,16); fmt,mips,lfmt,lw,lh=struct.unpack_from('<iBiBB',b,0x34); hs=struct.unpack_from('<I',b,12)[0]
off=hs+ ((max(lw,4)*max(lh,4))//2 if lfmt==13 else 0)
bs={13:8,15:16,14:16}[fmt]; cc={13:b'DXT1',14:b'DXT3',15:b'DXT5'}[fmt]
sizes=[]
for m in range(mips-1,-1,-1):
    mw,mh=max(w>>m,1),max(h>>m,1); sizes.append((m,mw,mh,((mw+3)//4)*((mh+3)//4)*bs))
for m,mw,mh,sz in sizes:
    data=b[off:off+sz]; off+=sz
    if m in [int(x) for x in sys.argv[3].split(',')]:
        im=Image.open(io.BytesIO(dds(mw,mh,cc,data))); im.load(); im=im.convert('RGBA')
        a=im.getchannel('A'); import statistics
        px=list(a.getdata()); print('mip',m,mw,mh,'alpha>=0.7*255:', sum(1 for p in px if p>=179)/len(px), 'mean', sum(px)/len(px))
        rgb=im.convert('RGB').resize((256,256),Image.NEAREST); al=a.resize((256,256),Image.NEAREST).convert('RGB')
        S=Image.new('RGB',(512,256)); S.paste(rgb,(0,0)); S.paste(al,(256,0)); S.save('%s-mip%d.png'%(sys.argv[2],m))

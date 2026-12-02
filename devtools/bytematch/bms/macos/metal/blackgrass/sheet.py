import sys; from PIL import Image, ImageDraw
# usage: sheet.py out.jpg label=img ... (2 columns)
out=sys.argv[1]; items=[a.split('=',1) for a in sys.argv[2:]]
w,h=960,600; cols=2; rows=(len(items)+cols-1)//cols
S=Image.new('RGB',(w*cols,h*rows))
for i,(lab,f) in enumerate(items):
    im=Image.open(f).convert('RGB').resize((w,h)); d=ImageDraw.Draw(im); d.rectangle((0,0,len(lab)*7+10,16),fill=(0,0,0)); d.text((4,2),lab,fill=(255,255,0))
    S.paste(im,((i%cols)*w,(i//cols)*h))
S.save(out,quality=90)

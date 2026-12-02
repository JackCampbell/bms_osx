import sys, glob
from PIL import Image, ImageDraw
# usage: sheet.py out.png crop(x0,y0,x1,y1) cols run1 [run2 ...]  -> runs side by side, one row per frame index
out, crop, cols = sys.argv[1], tuple(int(v) for v in sys.argv[2].split(',')), int(sys.argv[3])
runs = sys.argv[4:]
files = [sorted(glob.glob(r + '/0*.jpg')) for r in runs]
n = max(len(f) for f in files)
w, h = crop[2] - crop[0], crop[3] - crop[1]
scale = 0.5
W, H = int(w * scale), int(h * scale)
rows = (n + cols - 1) // cols
s = Image.new('RGB', (W * cols * len(runs) + 10 * (len(runs) - 1), H * rows), 'black')
for ri, fs in enumerate(files):
    for k, f in enumerate(fs):
        im = Image.open(f).crop(crop).resize((W, H))
        d = ImageDraw.Draw(im); d.text((3, 3), '%s %d' % (runs[ri][-8:], k), fill=(255, 255, 0))
        s.paste(im, (ri * (W * cols + 10) + (k % cols) * W, (k // cols) * H))
s.save(out)

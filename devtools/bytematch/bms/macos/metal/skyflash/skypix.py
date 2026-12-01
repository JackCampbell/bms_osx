#!/usr/bin/env python3
"""Lane bms-r12-skyflash: count sky-coloured pixels per recorded frame (bm_c2a3c's 3D sky).

usage: skypix.py <run dir> [--min N] [--sheet out.png]
Reads <run>/rec/f*.ppm (480x300) or <run>/shots/*.jpg (scaled to 480x300). Prints frames with at least N (default 40)
sky pixels, and the 8 frames with the most, next to their neighbours, as a sheet (the sky pixels marked green).
"""
import subprocess
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from holes import read_jpg, read_ppm  # noqa: E402


def sky_mask(img):
    """bm_c2a3c's 3D sky as the tunnels' exposure shows it: near-white yellow and orange (the sun side), or the dusk
    mauve higher up (about 150 126 126)."""
    r, g, b = img[..., 0], img[..., 1], img[..., 2]
    bright = (r >= 200) & (g >= 170) & (r >= b + 15)
    orange = (r >= 200) & (g >= 100) & (g <= 200) & (b <= 0.55 * g) & (r - g >= 40)
    return bright | orange | mauve(r, g, b)


def mauve(r, g, b):
    return (r >= 125) & (r <= 185) & (g >= 98) & (g <= 160) & (b >= 98) & (b <= 165) & \
        (r - g >= 14) & (r - g <= 42) & (np.abs(b - g) <= 12)


def main():
    run = Path(sys.argv[1])
    minimum = int(sys.argv[sys.argv.index('--min') + 1]) if '--min' in sys.argv else 40
    files = sorted((run / 'rec').glob('f*.ppm'))
    reader = read_ppm
    if not files:
        files, reader = sorted((run / 'shots').glob('*.jpg')), read_jpg
    counts = []
    for f in files:
        img = reader(f)
        counts.append(int(sky_mask(img).sum()))
    (run / 'skypix.tsv').write_text(''.join('%s\t%d\n' % (f.name, c) for f, c in zip(files, counts)))
    hits = [(f.name, c) for f, c in zip(files, counts) if c >= minimum]
    print('%d frames, %d with >= %d sky pixels' % (len(files), len(hits), minimum))
    for name, c in hits:
        print(name, c)
    if '--sheet' in sys.argv and hits:
        top = sorted(range(len(files)), key=lambda i: -counts[i])[:8]
        rows = []
        for i in sorted(top):
            tiles = []
            for j in (i - 1, i, i + 1):
                if 0 <= j < len(files):
                    img = reader(files[j]).copy()
                    if j == i:
                        img[sky_mask(img)] = (0, 255, 0)
                else:
                    img = np.zeros((300, 480, 3), np.float32)
                tiles.append(img)
            rows.append(np.concatenate(tiles, axis=1))
        img = np.concatenate(rows, axis=0).astype(np.uint8)
        h, w, _ = img.shape
        ppm = b'P6\n%d %d\n255\n' % (w, h) + img.tobytes()
        sheet = sys.argv[sys.argv.index('--sheet') + 1]
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-c:v', 'ppm', '-i', '-', sheet], input=ppm, check=True)


if __name__ == '__main__':
    main()

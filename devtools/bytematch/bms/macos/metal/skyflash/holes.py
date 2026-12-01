#!/usr/bin/env python3
"""Lane bms-r12-skyflash: find frames of a recorded turn that miss geometry.

usage: holes.py <run dir> [--top N] [--sheet out.png]

Reads <run>/rec/f*.ppm (or <run>/shots/*.jpg via ffmpeg for GL runs). Settled frames (nearly equal to the next frame)
are the references. Every frame is compared with the reference it matches best (smallest mean difference, excluding
itself and its two neighbours on each side); the difference is then taken per 20x20 block. A frame that left out a
wall shows one or more blocks far brighter or darker than the rest (the sky or the clear colour where the wall
should be). Prints, per frame: the best reference, mean difference, the worst block's difference and position.
"""
import subprocess
import sys
from pathlib import Path

import numpy as np


def read_ppm(path):
    data = path.read_bytes()
    parts = data.split(b'\n', 3)
    w, h = map(int, parts[1].split())
    return np.frombuffer(parts[3], dtype=np.uint8).reshape(h, w, 3).astype(np.float32)


def read_jpg(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-vf', 'scale=480:300:flags=area', '-f', 'rawvideo',
                          '-pix_fmt', 'rgb24', '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.uint8).reshape(300, 480, 3).astype(np.float32)


def blocks(diff, b=20):
    h, w = diff.shape
    return diff[:h // b * b, :w // b * b].reshape(h // b, b, w // b, b).mean(axis=(1, 3))


def main():
    run = Path(sys.argv[1])
    top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 15
    files = sorted((run / 'rec').glob('f*.ppm'))
    if files:
        frames = [read_ppm(f) for f in files]
        names = [int(f.stem[1:]) for f in files]
    else:
        files = sorted((run / 'shots').glob('*.jpg'))
        frames = [read_jpg(f) for f in files]
        names = list(range(len(files)))
    gray = [f.mean(axis=2) for f in frames]
    n = len(frames)
    settled = [i for i in range(n - 1) if names[i + 1] == names[i] + 1 and np.abs(gray[i] - gray[i + 1]).mean() < 1.0]
    refs = np.stack([gray[i] for i in settled]) if settled else None
    rows = []
    for i in range(n):
        if refs is None:
            break
        d = np.abs(refs - gray[i][None]).mean(axis=(1, 2))
        for k, j in enumerate(settled):
            if abs(names[j] - names[i]) <= 2:
                d[k] = 1e9
        k = int(d.argmin())
        j = settled[k]
        bl = blocks(np.abs(gray[i] - gray[j]))
        y, x = np.unravel_index(bl.argmax(), bl.shape)
        # signed: the moving frame minus the reference in the worst block
        signed = float((gray[i] - gray[j])[y * 20:(y + 1) * 20, x * 20:(x + 1) * 20].mean())
        rows.append((names[i], names[j], float(d[k]), float(bl.max()), int(x), int(y), signed, i in settled))
    print('frames %d, settled references %d' % (n, len(settled)))
    worst = sorted(rows, key=lambda r: -r[3])[:top]
    print('frame  ref   mean  worstblock  at(x,y)  signed  settled')
    for r in worst:
        print('%6d %6d %6.2f %8.1f   (%2d,%2d) %7.1f  %s' % r)
    out = run / 'holes.tsv'
    out.write_text(''.join('%d\t%d\t%.2f\t%.1f\t%d\t%d\t%.1f\t%d\n' % (r[:7] + (int(r[7]),)) for r in rows))
    if '--sheet' in sys.argv:
        sheet = Path(sys.argv[sys.argv.index('--sheet') + 1])
        idx = {nm: k for k, nm in enumerate(names)}
        tiles = []
        for r in worst[:8]:
            a, b = frames[idx[r[0]]], frames[idx[r[1]]]
            diff = np.clip(np.abs(a - b) * 3, 0, 255)
            tiles.append(np.concatenate([a, b, diff], axis=1))
        img = np.concatenate(tiles, axis=0).astype(np.uint8)
        h, w, _ = img.shape
        ppm = b'P6\n%d %d\n255\n' % (w, h) + img.tobytes()
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-c:v', 'ppm', '-i', '-', str(sheet)], input=ppm, check=True)


if __name__ == '__main__':
    main()

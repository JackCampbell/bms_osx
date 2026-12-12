#!/usr/bin/env python3
"""Lane bms-r13-zeropop: pop-in frames of the bm_c2a4e soda machines from tometal's frame recorder.

The route (routes/popin.json) starts a recording ("echo REC_<name>; mtl_test_record N", launch option
-mtl_test_record <dir>) at each move: a jump out from behind the pillar, a walk out, and a fast 180-degree turn after
backing out of cover facing away. The recorder writes every frame as <dir>/f<frame>.ppm (480x300), so a recording is
a run of consecutive frame numbers; runs are matched in order to the REC names in console.log.

The two machines are the only strongly orange and purple things in view: per frame we count orange pixels
(R>150, G<140, R-B>90) and purple pixels (R>120, B>150, G<90); a machine is drawn when its count reaches half of its
count in the run's settled last frame. Compared run by run with a recording of the same route with the tracker off
(the second argument pair), which draws each machine as soon as its spot is in view:
  delay   = first frame (from the recording's start) from which both machines stay drawn;
  missing = frames in which a machine is missing in this recording but drawn in the tracker-off recording's frame
            with the same index (the two runs start each recording at the same command; frame pacing differs a
            little, so the reference recording's delay is also given);
  gaps    = frames after a machine was first drawn in which it is missing again.
usage: rec.py <rec dir> <console.log> [<reference rec dir> <reference console.log>] [--montage <out dir>]"""
import re
import sys
from pathlib import Path

import numpy as np
from PIL import Image


def load(p):
    data = p.read_bytes()
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+(\d+)\s', data)
    w, h = int(m.group(1)), int(m.group(2))
    return np.frombuffer(data[m.end():m.end() + w * h * 3], np.uint8).reshape(h, w, 3)


def recordings(rec, log):
    names = re.findall(r'REC_(\w+)', Path(log).read_text(errors='replace'))
    frames = sorted(int(p.stem[1:]) for p in Path(rec).glob('f*.ppm'))
    runs, cur = [], []
    for f in frames:
        if cur and f != cur[-1] + 1:
            runs.append(cur)
            cur = []
        cur.append(f)
    if cur:
        runs.append(cur)
    return [(names[k] if k < len(names) else 'run%d' % k, [Path(rec) / ('f%06d.ppm' % f) for f in run])
            for k, run in enumerate(runs)]


def drawn(paths):
    """-> list of (orange drawn, purple drawn) per frame."""
    counts = []
    for p in paths:
        im = load(p).astype(np.int16)
        r, g, b = im[..., 0], im[..., 1], im[..., 2]
        counts.append((int(((r > 150) & (g < 140) & (r - b > 90)).sum()), int(((r > 120) & (b > 150) & (g < 90)).sum())))
    full = counts[-1]
    return [(o >= max(1, full[0] // 2), p >= max(1, full[1] // 2)) for o, p in counts]


def delay(d):
    for j in range(len(d)):
        if all(a and b for a, b in d[j:]):
            return j
    return None


def gaps(d):
    n = 0
    for m in range(2):
        seen = False
        for f in d:
            if f[m]:
                seen = True
            elif seen:
                n += 1
    return n


def montage(paths, out, n=12):
    tiles = [Image.fromarray(np.clip(np.sqrt(load(p) / 255.0) * 330, 0, 255).astype(np.uint8)) for p in paths[:n]]
    sheet = Image.new('RGB', (240 * len(tiles), 150))
    for t, im in enumerate(tiles):
        sheet.paste(im.resize((240, 150)), (240 * t, 0))
    sheet.save(out)


def main():
    args = sys.argv[1:]
    out = None
    if '--montage' in args:
        out = Path(args[args.index('--montage') + 1])
        out.mkdir(parents=True, exist_ok=True)
        del args[args.index('--montage'):args.index('--montage') + 2]
    runs = recordings(args[0], args[1])
    refs = dict((name, drawn(paths)) for name, paths in recordings(args[2], args[3])) if len(args) >= 4 else {}
    total = {}
    for k, (name, paths) in enumerate(runs):
        d = drawn(paths)
        ref = refs.get(name)
        miss = None
        if ref:
            miss = sum(1 for j in range(min(len(d), len(ref))) for m in range(2) if ref[j][m] and not d[j][m])
        line = '%-6s %2d frames  delay %s' % (name, len(d), delay(d))
        if ref:
            line += ' (tracker off: %s)  missing machine-frames vs tracker off %d' % (delay(ref), miss)
        line += '  gaps %d  drawn: %s' % (gaps(d), ' '.join('%d%d' % f for f in d[:16]))
        print(line)
        kind = re.sub(r'\d+$', '', name)
        t = total.setdefault(kind, [[], [], [], []])
        t[0].append(delay(d))
        if ref:
            t[1].append(delay(ref))
            t[2].append(miss)
        t[3].append(gaps(d))
        if out:
            montage(paths, out / ('%02d-%s.png' % (k, name)))
    for kind, (dl, rdl, miss, gp) in total.items():
        print('%-5s delays %s%s, gaps %s' % (kind, dl, ('; tracker off %s; missing machine-frames %s' % (rdl, miss)) if rdl else '', gp))


if __name__ == '__main__':
    main()

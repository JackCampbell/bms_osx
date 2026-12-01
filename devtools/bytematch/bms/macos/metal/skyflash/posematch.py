#!/usr/bin/env python3
"""Lane bms-r12-skyflash: rank a run's jpegs by how well they match a frame of the user's clip.

usage: posematch.py <frame.png> <run dir> [--top N]
Both images go to 192x120 grayscale, each normalised (zero mean, unit variance) so exposure differences matter less;
the HUD (bottom 12%) and the right-hand viewmodel strip (x > 62%) are left out. Prints the best matches with the pose
names from the run's script.json.
"""
import json
import subprocess
import sys
from pathlib import Path

import numpy as np


def gray(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-vf', 'scale=192:120:flags=area,format=gray',
                          '-f', 'rawvideo', '-'], capture_output=True, check=True).stdout
    a = np.frombuffer(raw, np.uint8).reshape(120, 192).astype(np.float32)[:106, :119]
    return (a - a.mean()) / (a.std() + 1e-6)


def main():
    ref = gray(sys.argv[1])
    run = Path(sys.argv[2])
    top = int(sys.argv[sys.argv.index('--top') + 1]) if '--top' in sys.argv else 8
    names = [s.get('pose') for s in json.loads((run / 'script.json').read_text()) if s.get('shot', True) and 'pose' in s]
    shots = sorted((run / 'shots').glob('*.jpg'))
    scores = []
    for k, f in enumerate(shots):
        scores.append((float((gray(f) * ref).mean()), f.name, names[k] if k < len(names) else '?'))
    for s in sorted(scores, reverse=True)[:top]:
        print('%.3f %s %s' % s)


if __name__ == '__main__':
    main()

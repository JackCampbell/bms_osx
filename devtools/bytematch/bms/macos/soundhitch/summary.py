#!/usr/bin/env python3
"""Lane bms-r13-soundhitch: per-explosion summary of a boom.py run.

usage: summary.py <run-dir>

For each phase (load, then each SH_BOOM_k, SH_FIRE) of console.log: the worst main-thread frame and its sound
segment from the engine's [frame] hitch lines (host_hitch_ms 40), the number of frames whose sound segment
exceeded 20 ms (in frames over 40 ms), and the forced async sound reads (snd_async_spew_blocking 2: "Async I/O Force <file> (<wait> msec
/ <total> msec ...)"). Then mix.wav: length against the game's run time (the mixer ran in real time) and the loud
bursts in it (the explosions are audible in the mix).
"""
import re
import struct
import sys
from pathlib import Path

run = Path(sys.argv[1])
lines = (run / 'console.log').read_text(errors='replace').splitlines()
HITCH = re.compile(r'\[frame\] hitch ([\d.]+) ms .*? sound ([\d.]+),')
SND = re.compile(r'\[sound\] hitch ([\d.]+) ms .*?device ([\d.]+) \(stop ([\d.]+), \d+ buffers queued ([\d.]+), start ([\d.]+)\); (\d+) buffers were in flight(, the queue had run dry)?( \(stopped and restarted\))?')
FORCE = re.compile(r'(BCD|BlockingGetDataPointer):\s+Async I/O Force (\S+) \(\s*([\d.]+) msec /\s*([\d.-]+) msec')
phases, cur = [], {'name': 'load', 'frames': [], 'force': [], 'snd': []}
for line in lines:
    m = re.search(r'\b(SH_BOOM_\d+_\w+|SH_FIRE|SH_FIREEND|SH_END)\b', line)
    if m and 'echo' not in line and 'alias' not in line:
        phases.append(cur)
        cur = {'name': m.group(1), 'frames': [], 'force': [], 'snd': []}
        continue
    h = HITCH.search(line)
    if h:
        cur['frames'].append((float(h.group(1)), float(h.group(2))))
    s = SND.search(line)
    if s:
        cur['snd'].append((float(s.group(1)), float(s.group(3)) + float(s.group(5)), bool(s.group(7)), bool(s.group(8))))
    f = FORCE.search(line)
    if f:
        cur['force'].append((f.group(2), float(f.group(3)), float(f.group(4))))
phases.append(cur)
print('%-18s %10s %10s %10s %8s %22s  %s' % ('phase', 'worst ms', 'max sound', 'its frame', 'snd>20',
                                             '[sound] n/dry/restart/s+s', 'forced sound reads (wait ms)'))
for ph in phases:
    fr = ph['frames']
    worst = max(fr, default=(0.0, 0.0))
    wsnd = max(fr, key=lambda f: f[1], default=(0.0, 0.0))
    nsound = sum(1 for _, s in fr if s > 20)
    forced = ', '.join('%s %.0f' % (Path(n).name, w) for n, w, _ in ph['force'][:6])
    if len(ph['force']) > 6:
        forced += ', ... (%d)' % len(ph['force'])
    sl = ph['snd']
    sndcol = '%d/%d/%d/%.0f' % (len(sl), sum(1 for x in sl if x[2]), sum(1 for x in sl if x[3]),
                                max((x[1] for x in sl), default=0.0))
    print('%-18s %10.1f %10.1f %10.1f %8d %22s  %s' % (ph['name'], worst[0], wsnd[1], wsnd[0], nsound, sndcol, forced))

for line in lines:
    if '[sound] AudioQueue ran dry' in line:
        print(line.split(': ', 1)[-1] if ' - ' in line[:25] else line)
wav = run / 'mix.wav'
if wav.exists() and wav.stat().st_size > 44:
    data = wav.read_bytes()[44:]
    n = len(data) // 4
    secs = n / 44100.0
    # 50 ms windows: peak level; a burst = a window above 8000 after one below 2000
    win = 2205
    peaks = []
    for w in range(0, n - win, win):
        chunk = struct.unpack_from('<%dh' % (win * 2), data, w * 4)
        peaks.append(max(abs(min(chunk)), max(chunk)))
    bursts = [i * 0.05 for i in range(1, len(peaks)) if peaks[i] > 8000 and peaks[i - 1] < 2000]
    loud = sum(1 for pk in peaks if pk > 500) * 0.05
    print('mix.wav: %.1f s of audio, %.1f s above -36 dBFS, %d bursts at %s s' % (
        secs, loud, len(bursts), ', '.join('%.1f' % b for b in bursts[:20])))
else:
    print('mix.wav: none')

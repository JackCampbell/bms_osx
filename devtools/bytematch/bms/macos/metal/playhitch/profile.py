#!/usr/bin/env python3
"""Summarise a route.py RT_XCTRACE Time Profiler trace per thread (lane bms-r12-playhitch).

usage: profile.py <trace.trace> [--thread SUBSTR] [--under FUNC] [--top N] [--window T0 T1] [--slow MS]

Exports the time-profile table (xctrace export) and prints, per thread, the functions with the most samples (inclusive:
a function counts once per sample it is on the stack of) and their own samples (leaf). --under keeps samples whose stack
holds FUNC (substring). --window keeps samples between T0 and T1 seconds from the trace start. --slow MS keeps the
main thread's samples inside host frames longer than MS (frames found from the main thread's own samples of
CFrameTimer::MarkFrame / Host_Speeds is not possible from samples alone, so it uses gaps: see --window instead).
"""
import collections
import subprocess
import sys
import xml.etree.ElementTree as ET

args = sys.argv[1:]
trace = args[0]
def opt(name, default=None, n=1):
    if name in args:
        i = args.index(name)
        return args[i + 1:i + 1 + n] if n > 1 else args[i + 1]
    return default
thread_filter = opt("--thread")
under = opt("--under")
top = int(opt("--top", "25"))
window = opt("--window", None, 2)

xml = subprocess.run(["xcrun", "xctrace", "export", "--input", trace, "--xpath",
                      '/trace-toc/run[@number="1"]/data/table[@schema="time-profile"]'], capture_output=True, text=True).stdout
root = ET.fromstring(xml)
ids = {}


def resolve(e):
    r = e.get("ref")
    if r is not None:
        return ids[r]
    i = e.get("id")
    if i is not None:
        ids[i] = e
    for c in e:
        resolve(c)
    return e


inclusive = collections.defaultdict(collections.Counter)
leaf = collections.defaultdict(collections.Counter)
total = collections.Counter()
for row in root.iter("row"):
    t = thread = bt = None
    for c in row:
        c = resolve(c)
        if c.tag == "sample-time":
            t = int(c.text) / 1e9
        elif c.tag == "thread":
            thread = c.get("fmt", "?")
        elif c.tag == "backtrace":
            bt = c
    if bt is None or thread is None:
        continue
    if thread_filter and thread_filter not in thread:
        continue
    if window and not (float(window[0]) <= t <= float(window[1])):
        continue
    names = []
    for f in bt:
        f = resolve(f)
        if f.tag == "frame":
            names.append(f.get("name", "?"))
    if under and not any(under in n for n in names):
        continue
    total[thread] += 1
    for n in set(names):
        inclusive[thread][n] += 1
    if names:
        leaf[thread][names[0]] += 1
for thread, n in total.most_common(6):
    print(f"== {thread}: {n} samples")
    print("  inclusive:")
    for name, k in inclusive[thread].most_common(top):
        print(f"    {k:6d} {100.0 * k / n:5.1f}%  {name[:150]}")
    print("  leaf:")
    for name, k in leaf[thread].most_common(12):
        print(f"    {k:6d} {100.0 * k / n:5.1f}%  {name[:150]}")

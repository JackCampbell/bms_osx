#!/usr/bin/env python3
"""Summarise an xctrace Time Profiler recording (running samples only).

usage: traceread.py <time.trace> [--thread NAME] [--top N] [--inclusive PREFIX]
Prints per thread its CPU time, then for the busiest threads (or --thread) the self time by binary and by function,
and with --inclusive the functions of binaries starting with PREFIX by inclusive time. Times are the profiler's
sample weights.
"""
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict


def load(trace):
    xml = trace.rstrip('/') + '.time-profile.xml'
    try:
        open(xml).close()
    except OSError:
        with open(xml, 'w') as out:
            subprocess.run(['xcrun', 'xctrace', 'export', '--input', trace, '--xpath',
                            '/trace-toc/run[@number="1"]/data/table[@schema="time-profile"]'], stdout=out, check=True)
    ids = {}
    rows = []

    def resolve(e):
        if 'ref' in e.attrib:
            return ids[e.attrib['ref']]
        return e

    def remember(e):
        for x in e.iter():
            if 'id' in x.attrib:
                ids[x.attrib['id']] = x

    for event, row in ET.iterparse(xml):
        if row.tag != 'row':
            continue
        remember(row)
        thread = weight = stack = None
        for child in row:
            if child.tag == 'thread':
                thread = resolve(child).attrib.get('fmt', '?')
            elif child.tag == 'weight':
                weight = int(resolve(child).text)
            elif child.tag in ('backtrace', 'tagged-backtrace'):
                node = resolve(child)
                if node.tag == 'tagged-backtrace':
                    node = resolve(node.find('backtrace'))
                frames = []
                for f in node.findall('frame'):
                    f = resolve(f)
                    b = f.find('binary')
                    binary = resolve(b).attrib.get('name', '?') if b is not None else '?'
                    frames.append((binary, f.attrib.get('name', '?')))
                stack = frames
        if thread and weight and stack:
            rows.append((thread, weight / 1e6, stack))
    return rows


def main():
    argv = sys.argv[1:]

    def option(name, default):
        if name in argv:
            at = argv.index(name)
            value = argv[at + 1]
            del argv[at:at + 2]
            return value
        return default
    only = option('--thread', None)
    top = int(option('--top', '25'))
    inclusive = option('--inclusive', None)
    rows = load(argv[0])
    per = defaultdict(float)
    for thread, ms, _ in rows:
        per[thread] += ms
    print('threads by CPU ms (all samples %.0f ms):' % sum(per.values()))
    busiest = sorted(per, key=per.get, reverse=True)
    for t in busiest[:10]:
        print('  %9.0f  %s' % (per[t], t[:90]))
    for t in [x for x in busiest if only and only in x] or busiest[:3]:
        binaries, functions, incl = defaultdict(float), defaultdict(float), defaultdict(float)
        for thread, ms, stack in rows:
            if thread != t:
                continue
            binaries[stack[0][0]] += ms
            functions[stack[0]] += ms
            if inclusive:
                for frame in set(stack):
                    if frame[0].startswith(inclusive):
                        incl[frame] += ms
        print('\n== %s: %.0f ms' % (t[:90], per[t]))
        print(' self by binary:')
        for b in sorted(binaries, key=binaries.get, reverse=True)[:14]:
            print('  %8.0f %5.1f%%  %s' % (binaries[b], 100 * binaries[b] / per[t], b))
        print(' self by function:')
        for f in sorted(functions, key=functions.get, reverse=True)[:top]:
            print('  %8.0f %5.1f%%  %s  %s' % (functions[f], 100 * functions[f] / per[t], f[0], f[1][:130]))
        if inclusive:
            print(' inclusive, binaries %s*:' % inclusive)
            for f in sorted(incl, key=incl.get, reverse=True)[:top]:
                print('  %8.0f %5.1f%%  %s  %s' % (incl[f], 100 * incl[f] / per[t], f[0], f[1][:130]))


if __name__ == '__main__':
    main()

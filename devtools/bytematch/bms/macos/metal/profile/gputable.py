#!/usr/bin/env python3
"""Rows of an exported Metal System Trace table (xctrace export --xpath), refs resolved, as dicts.

usage as a module: for row in rows(path): row['duration'] (text), row['_fmt']['duration'] (formatted).
usage: gputable.py passes <metal-gpu-intervals.xml> [process substring]   GPU time per labelled encoder and channel
       gputable.py states <gpu-performance-state-intervals.xml>           time per performance state
"""
import re
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict


def rows(path):
    ids = {}
    columns = []
    for event, element in ET.iterparse(path):
        if element.tag == 'schema':
            columns = [c.findtext('mnemonic') for c in element.findall('col')]
        if element.tag != 'row':
            continue
        for x in element.iter():
            if 'id' in x.attrib:
                ids[x.attrib['id']] = x
        row = {'_fmt': {}}
        for name, child in zip(columns, list(element)):
            if 'ref' in child.attrib:
                child = ids.get(child.attrib['ref'], child)
            row[name] = (child.text or '').strip()
            row['_fmt'][name] = child.attrib.get('fmt', '')
        yield row


def passes(path, who='bms_osx'):
    per = defaultdict(lambda: [0.0, 0])
    total = defaultdict(float)
    others = defaultdict(float)
    frames = set()
    span = [None, None]
    busy = []
    drawn = defaultdict(int)
    for r in rows(path):
        ms = int(r['duration']) / 1e6
        channel = r['_fmt']['channel-name']
        process = r['_fmt'].get('process', '')
        if r['_fmt'].get('event-depth', '0') not in ('0', ''):
            continue
        start = int(r['start']) / 1e6
        if who not in process:
            others[process, channel] += ms
            continue
        label = r['_fmt']['event-label']
        # "<encoder label> ( bms_osx (pid) )  0x..." -> the encoder's label.
        label = re.sub(r'\s*\(\s*bms_osx.*$', '', label).strip() or '(unlabelled)'
        label = re.sub(r'^Command Buffer \d+:', '', label)
        draws = re.search(r' x(\d+) \| ', label)
        label = re.sub(r' x\d+ \| ', ' | ', re.sub(r'Blit Command \d+', 'Blit Command', label))
        if draws:
            drawn[label] += int(draws[1])
        per[label, channel][0] += ms
        per[label, channel][1] += 1
        total[channel] += ms
        frames.add(r['frame-number'])
        busy.append((start, start + ms))
        span[0] = start if span[0] is None else min(span[0], start)
        span[1] = start + ms if span[1] is None else max(span[1], start + ms)
    busy.sort()
    union, end = 0.0, None
    for a, b in busy:
        if end is None or a > end:
            union += b - a
            end = b
        elif b > end:
            union += b - end
            end = b
    presents = sum(n for (label, channel), (ms, n) in per.items() if label.startswith('backbuffer') and channel == 'Fragment')
    print('span %.0f ms, GPU busy (union of the game\'s intervals) %.0f ms = %.0f %%, frame numbers %d'
          % (span[1] - span[0], union, 100 * union / (span[1] - span[0]), len(frames)))
    print('channel totals ms: %s' % ', '.join('%s %.0f' % kv for kv in total.items()))
    print('other processes ms: %s' % ', '.join('%s/%s %.0f' % (p, c, v) for (p, c), v in sorted(others.items(), key=lambda kv: -kv[1])[:8]))
    # passes grouped by label, both channels
    grouped = defaultdict(lambda: defaultdict(float))
    count = defaultdict(int)
    for (label, channel), (ms, n) in per.items():
        grouped[label][channel] += ms
        count[label] = max(count[label], n)
    # A rendered frame starts with the G-buffer's clear; without labels, the GPU frame numbers (presented frames).
    rendered = sum(m for (label, channel), (_, m) in per.items()
                   if channel == 'Fragment' and re.search(r'^_rt_gbdepthrt .*zclear', label))
    n = max(rendered or len(frames), 1)
    print('GPU busy per rendered frame %.2f ms (%d rendered frames)' % (union / n, n))
    print('\nper rendered frame: fragment ms | vertex ms | other ms | encoders | draws | share | label')
    everything = sum(sum(v.values()) for v in grouped.values())
    for label in sorted(grouped, key=lambda k: -sum(grouped[k].values()))[:45]:
        v = grouped[label]
        other = sum(m for c, m in v.items() if c not in ('Fragment', 'Vertex'))
        print('%7.3f %7.3f %7.3f  %5.2f %6.1f %4.1f%%  %s' % (v.get('Fragment', 0) / n, v.get('Vertex', 0) / n, other / n,
                                                             count[label] / n,
                                                             drawn[label] / 2 / n, 100 * sum(v.values()) / everything, label))


def states(path):
    per = defaultdict(float)
    for r in rows(path):
        per[r['_fmt']['gpu-performance-state'], r['_fmt']['is-induced'], r['_fmt'].get('track-label', '')] += int(r['duration']) / 1e6
    for k, v in sorted(per.items(), key=lambda kv: -kv[1]):
        print('%9.0f ms  state=%s induced=%s %s' % (v, *k))


if __name__ == '__main__':
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    {'passes': passes, 'states': states}[sys.argv[1]](*sys.argv[2:])

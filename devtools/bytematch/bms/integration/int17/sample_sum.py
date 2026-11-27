#!/usr/bin/env python3
"""Samples under the Metal pipeline build and compiler frames of `sample` reports.

usage: sample_sum.py <evidence>/<label>/sample.txt ...
"""
import re, sys
for path in sys.argv[1:]:
    lines = open(path, errors='replace').read().splitlines()
    end = next(i for i, l in enumerate(lines) if l.startswith('Total number in stack') or l.startswith('Binary Images'))
    stack, totals, all_ = [], {}, 0
    for l in lines[:end]:
        m = re.match(r'^    (\d+) (Thread_\S+.*)$', l)
        if m:
            stack = []; all_ = max(all_, int(m.group(1))); continue
        m = re.match(r'^(    [+!:| ]*?)(\d+) (.*)$', l)
        if not m:
            continue
        depth, count, name = len(m.group(1)), int(m.group(2)), m.group(3)
        while stack and stack[-1][0] >= depth:
            stack.pop()
        for key, pattern in (('GLDContextRec::buildPipelineState', r'GLDContextRec::buildPipelineState'),
                             ('MTLCompilerScheduler (compile requests)', r'MTLCompilerScheduler::createBlockWithData')):
            if re.search(pattern, name) and not any(re.search(pattern, s[1]) for s in stack):
                totals[key] = totals.get(key, 0) + count
        stack.append((depth, name))
    print(path.split('/')[-2], 'samples per thread', all_, totals)

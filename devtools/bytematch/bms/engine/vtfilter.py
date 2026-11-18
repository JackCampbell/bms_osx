#!/usr/bin/env python3
"""Filter clang -fdump-vtable-layouts output to one class: "--- offset_to_top" headers and "slot name" lines."""
import sys, re

cls = sys.argv[1]
on, n = False, -1
for line in sys.stdin:
    if re.match(r"^Vtable for '(class |struct )?%s' \(" % re.escape(cls), line):
        on, n = True, -1
        continue
    if not on:
        continue
    if not line.strip():
        break
    m = re.match(r"^ +\d+ \| (.*)", line)
    if not m:
        continue
    e = m.group(1)
    if 'offset_to_top' in e:
        print('---', e)
        continue
    if 'RTTI' in e or 'vcall_offset' in e or 'vbase_offset' in e:
        continue
    n += 1
    print(n, re.sub(r' \[(pure|deleted)\]', '', e))

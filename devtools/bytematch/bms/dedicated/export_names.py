#!/usr/bin/env python3
"""Write `ADDR NAME SIZE` lines for retail functions proven byte-exact by a ded_report.py --bytes run.

usage: export_names.py <report.json> <out.map> [--new-only]
--new-only keeps only exact_bytes rows (functions the symbol-port map left unnamed or named
differently); otherwise every exact row is written. Compiler-generated suffix numbers
(.isra.N/.part.N/.constprop.N) are taken from our objects and may differ from retail's.
"""
import sys, json

rep = json.load(open(sys.argv[1]))
new_only = '--new-only' in sys.argv
rows = [r for r in rep['rows'] if r['status'] == 'exact_bytes' or (not new_only and r['status'] == 'exact')]
with open(sys.argv[2], 'w') as f:
    f.write(f"# byte-proven names ({'new only' if new_only else 'all exact'}) from {sys.argv[1].rsplit('/', 1)[-1]}\n")
    f.write("# ADDR NAME SIZE\n")
    for r in sorted(rows, key=lambda r: r['addr']):
        f.write(f"{r['addr']:#010x} {r['name']} {r['size']}\n")
print(f"{len(rows)} names -> {sys.argv[2]}")

"""Markdown tables for lane-symbols-r3.md from diff/summary.json and measure/*.json."""
import json, os
import r3env

HERE = r3env.HERE
s = json.load(open(os.path.join(HERE, 'diff', 'summary.json')))
order = [m for m in r3env.MODULES if m in s]

print('| module | own funcs | named (published → r3) | own bytes named % | high-tier bytes % | labels changed | wrong (byte-proven) | renamed, not proven | dropped |')
print('|---|---|---|---|---|---|---|---|---|')
for m in order:
    x = s[m]
    c = x['classes']
    print(f"| {m} | {x['own_funcs']} | {x['old_named']} → {x['new_named']} | {x['old_pct_bytes']} → {x['new_pct_bytes']} | "
          f"{x['old_pct_bytes_high']} → {x['new_pct_bytes_high']} | {x['changed']} | {x['wrong_proven']} | "
          f"{c.get('renamed', 0)} | {c.get('dropped', 0)} |")
print()
print('| module | published high tier: agree / wrong | medium | low |')
print('|---|---|---|---|')
for m in order:
    v = s[m]['old_label_check_vs_proven']
    cell = lambda t: (f"{v.get(t + ':agree', 0)} / {v.get(t + ':wrong', 0)} "
                      f"({100 * v.get(t + ':wrong', 0) / max(1, v.get(t + ':agree', 0) + v.get(t + ':wrong', 0)):.1f}% wrong)")
    print(f"| {m} | {cell('high')} | {cell('medium')} | {cell('low')} |")
print()
print('| module | lane functions | found anywhere | named exact, published map | named exact, r3 map | flipped to exact | lost exact | found but not named exact (published → r3) |')
print('|---|---|---|---|---|---|---|---|')
for m in order:
    p = os.path.join(HERE, 'measure', f'{m}.json')
    if not os.path.exists(p):
        continue
    c = json.load(open(p))['counts']
    print(f"| {m} | {c.get('funcs', 0)} | {c.get('found', 0)} | {c.get('old_exact', 0)} | {c.get('new_exact', 0)} | "
          f"{c.get('to_exact', 0)} | {c.get('lost_exact', 0)} | {c.get('old_found_not_named_exact', 0)} → "
          f"{c.get('new_found_not_named_exact', 0)} |")

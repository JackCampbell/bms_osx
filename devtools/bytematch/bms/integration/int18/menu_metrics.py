#!/usr/bin/env python3
"""Timings of menu_probe.py runs (lane bms-r9-stalls2's metrics plus the menu's warm-up budget).

usage: menu_metrics.py <evidence/label/stdout.log> [...]
first_menu_s: launch to the first present after the menu marker. request_to_first_map_present_s:
map command to the first present after client level initialization. The menu warms shaders in 3 ms
slices, one after each present, and checks the deadline between pairs, so in every menu frame the
warm-up draws before the last one must fit in 3 ms (menu_max_ms_before_last_draw).
"""
import json
import re
import statistics
import sys
from pathlib import Path

wall = re.compile(r'^\s*(\d+\.\d+)\s+(.*)')
presents = re.compile(r'GL_PRESENT (\d+\.\d+)')
links = re.compile(r'GL_LINK (\d+\.\d+) ')
draws = re.compile(r'GL_PRELOAD_DRAW ([\d.]+) (\d) ')


def read(log):
    rows = [(float(m[1]), m[2]) for line in log.read_text(errors='replace').splitlines() if (m := wall.match(line))]

    def marker(text, offset=0):
        return next(i for i in range(offset, len(rows)) if text in rows[i][1])

    def present_after(offset):
        return next(t for t, event in rows[offset:] if presents.search(event))

    a, b, c = marker('R9_MENU_BEGIN'), marker('R9_MAP_REQUEST'), marker('CNewPostProcess::LevelInitPostEntity')
    start, end = marker('R9_WALK_START'), marker('R9_WALK_END')
    frames = [float(m[1]) for _, event in rows[start:end] for m in presents.finditer(event)]
    walk = [(y - x) * 1000 for x, y in zip(frames, frames[1:])]
    link_times = [float(m[1]) for _, event in rows[start:end] for m in links.finditer(event)]

    # Menu frames: the warm-up draws between consecutive presents, with the frame intervals.
    slices, times, current = [], [], None
    for _, event in rows[a:b]:
        if m := presents.search(event):
            if current:
                slices.append(current)
            current = []
            times.append(float(m[1]))
        elif (m := draws.search(event)) and current is not None:
            current.append(float(m[1]))
    menu = [(y - x) * 1000 for x, y in zip(times, times[1:])]
    all_draws = [(i, float(m[1]), int(m[2])) for i, (_, event) in enumerate(rows) if (m := draws.search(event))]
    in_map = [d for d in all_draws if b <= d[0] < c]
    complete = next((t for t, e in rows if 'Loaded program cache file "glbaseshaders_osx.cfg"' in e), None)
    return dict(
        first_menu_s=present_after(a), map_request_s=rows[b][0],
        request_to_first_map_present_s=round(present_after(c) - rows[b][0], 3),
        request_to_level_init_s=round(rows[c][0] - rows[b][0], 3),
        menu_preload_draws=sum(len(s) for s in slices),
        menu_frames=len(menu), menu_frame_median_ms=round(statistics.median(menu), 2),
        menu_frames_over_50ms=sum(v > 50 for v in menu), menu_worst_ms=round(max(menu), 2),
        menu_max_ms_before_last_draw=round(max((sum(s[:-1]) for s in slices if s), default=0), 3),
        menu_longest_draw_ms=round(max((v for s in slices for v in s), default=0), 3),
        map_preload_draws=len(in_map),
        map_preload_span_s=round(rows[in_map[-1][0]][0] - rows[in_map[0][0]][0], 3) if in_map else None,
        map_last_preload_after_request_s=round(rows[in_map[-1][0]][0] - rows[b][0], 3) if in_map else None,
        total_preload_draws=len(all_draws), preload_not_drawn=sum(not d[2] for d in all_draws),
        factory_finished_s=complete,
        link_warnings=sum('Could not link OpenGL shaders' in e for _, e in rows),
        walk_frames=len(walk), walk_over_50=sum(v > 50 for v in walk), walk_worst_ms=round(max(walk), 2),
        walk_median_ms=round(statistics.median(walk), 2),
        walk_stalls_ms=[round(v, 2) for v in walk if v > 50], walk_links=len(link_times),
        exit=rows[-1][1])


results = {}
for name in sys.argv[1:]:
    path = Path(name)
    try:
        results[path.parent.name] = read(path)
    except StopIteration:
        results[path.parent.name] = {'incomplete': True}
print(json.dumps(results, indent=2))

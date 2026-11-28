#!/usr/bin/env python3
"""Timings of menu_probe.py runs (lane bms-r9-bgthrottle's metrics, for every probe mode).

usage: menu_metrics.py <evidence/label/stdout.log> [...]
menu_30s_*: the 30 s that start at the first present after the menu marker: frame intervals over
50 ms and warm-up draws that succeeded. request_to_first_map_present_s: map command to the first
present after client level initialization. walk_*: present intervals on the outdoor route.
load_*: during the map load, the longest gaps between output lines and the content disk's reads.
worker: the shader worker's start/stop lines with their times, and its failures.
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
noise = re.compile(r'GL_(PRESENT|PRELOAD|BGCOMPILE|LINK)')


def intervals(rows):
    times = [float(m[1]) for _, event in rows for m in presents.finditer(event)]
    return [(y - x) * 1000 for x, y in zip(times, times[1:])]


def read(log):
    rows = [(float(m[1]), m[2]) for line in log.read_text(errors='replace').splitlines() if (m := wall.match(line))]

    def find(text, offset=0):
        return next((i for i in range(offset, len(rows)) if text in rows[i][1]), None)

    def present_after(offset):
        return next((t for t, event in rows[offset:] if presents.search(event)), None)

    all_draws = [(i, float(m[1]), int(m[2])) for i, (_, event) in enumerate(rows) if (m := draws.search(event))]
    complete = next((t for t, e in rows if 'Loaded program cache file "glbaseshaders_osx.cfg"' in e), None)
    result = dict(
        exit=rows[-1][1],
        total_preload_draws=len(all_draws), preload_not_drawn=sum(not d[2] for d in all_draws),
        factory_finished_s=complete,
        factory_line=next((e.strip() for _, e in rows if 'Loaded program cache file "glbaseshaders_osx.cfg"' in e),
                          None),
        link_warnings=sum('Could not link OpenGL shaders' in e for _, e in rows),
        gl_error_lines=sorted({e.strip() for _, e in rows
                               if re.search(r'GL error 0x(?!0\b)|GL ERROR|GL_INVALID', e)})[:20],
        worker_rows=sum('GL_BGCOMPILE_ROW' in e for _, e in rows),
        worker_failures=sum('GL background preload failed ' in e or
                            "Couldn't check the shared shader preload fence" in e for _, e in rows),
        worker=[[t, e.strip()] for t, e in rows
                if re.search(r'(Started|Stopped) shared CGL shader preload|Could not start shared CGL|'
                             r'BGC_\w+|R9_MENU_BEGIN|R9_MAP_REQUEST', e) and not e.lstrip().startswith('alias')],
    )
    a = find('R9_MENU_BEGIN')
    if a is None:
        return result
    first = present_after(a)
    result['first_menu_s'] = first
    result['menu_rows_before_first_present'] = sum(d[2] for d in all_draws if rows[d[0]][0] <= first)
    b = find('R9_MAP_REQUEST')
    end_of_menu = b if b is not None else len(rows)
    cutoff = first + 30.0
    if rows[end_of_menu - 1][0] >= cutoff:
        window = intervals([(t, e) for t, e in rows[a:end_of_menu] if t <= cutoff])
        result.update(menu_30s_frames=len(window), menu_30s_over_50ms=sum(v > 50 for v in window),
                      menu_30s_worst_ms=round(max(window), 2),
                      menu_30s_rows_drawn=sum(bool(d[2]) for d in all_draws
                                              if a <= d[0] < end_of_menu and rows[d[0]][0] <= cutoff))
    c = find('CNewPostProcess::LevelInitPostEntity', b) if b is not None else None
    if c is not None:
        ready = present_after(c)
        request = rows[b][0]
        in_map = [d for d in all_draws if b <= d[0] < c]
        lines = [(t, e.strip()) for t, e in rows[b:c + 1] if not noise.search(e)]
        gaps = sorted(((y[0] - x[0], x[1][:90], y[1][:90]) for x, y in zip(lines, lines[1:])), reverse=True)[:5]
        result.update(map_request_s=request, request_to_first_map_present_s=round(ready - request, 3),
                      request_to_level_init_s=round(rows[c][0] - request, 3),
                      map_preload_draws=len(in_map),
                      load_longest_gaps=[dict(seconds=round(g, 2), after=x, before=y) for g, x, y in gaps])
        iostat = log.with_name('iostat.txt')
        if iostat.is_file():
            samples = []
            for line in iostat.read_text().splitlines():
                part = line.split()
                if len(part) == 4 and re.fullmatch(r'[\d.]+', part[1]):
                    samples.append((float(part[0]), float(part[1]), float(part[2]), float(part[3])))
            load = [s for s in samples if request <= s[0] <= ready]
            if load:
                result.update(load_disk_seconds_sampled=len(load),
                              load_disk_mb_read=round(sum(s[3] for s in load), 1),
                              load_disk_mean_tps=round(statistics.mean(s[2] for s in load), 1),
                              load_disk_seconds_over_20_tps=sum(s[2] > 20 for s in load))
    start, end = find('R9_WALK_START'), find('R9_WALK_END')
    if start is not None and end is not None:
        walk = intervals(rows[start:end])
        result.update(walk_frames=len(walk), walk_over_50=sum(v > 50 for v in walk),
                      walk_worst_ms=round(max(walk), 2), walk_median_ms=round(statistics.median(walk), 2),
                      walk_stalls_ms=[round(v, 2) for v in walk if v > 50],
                      walk_links=sum(bool(links.search(e)) for _, e in rows[start:end]))
    return result


results = {}
for name in sys.argv[1:]:
    path = Path(name)
    results[path.parent.name] = read(path)
print(json.dumps(results, indent=1))

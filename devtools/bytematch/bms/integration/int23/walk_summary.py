#!/usr/bin/env python3
"""One line per menu_probe.py run: menu warm-up, map load, walk, errors and machine load.

usage: walk_summary.py <evidence-dir> <label> [...]
"""
import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
METRICS = HERE.parents[1] / 'macos/metalcache/menu_metrics.py'

for label in sys.argv[2:]:
    run = Path(sys.argv[1]) / label
    data = json.loads(subprocess.check_output([sys.executable, str(METRICS), str(run / 'stdout.log')]))[label]
    busy = json.loads((run / 'busy.json').read_text())
    keys = ('exit', 'first_menu_s', 'menu_30s_frames', 'menu_30s_over_50ms', 'menu_30s_worst_ms',
            'menu_30s_rows_drawn', 'total_preload_draws', 'preload_not_drawn', 'worker_failures', 'link_warnings',
            'gl_error_lines', 'map_request_s', 'request_to_first_map_present_s', 'walk_frames', 'walk_over_50',
            'walk_worst_ms', 'walk_median_ms', 'walk_stalls_ms', 'walk_links')
    print(label, json.dumps({k: data.get(k) for k in keys}))
    for when, row in data.get('worker', []):
        if 'shared CGL' in row:
            print('  %8.3f %s' % (when, row))
    text = (run / 'stdout.log').read_text(errors='replace')
    print('  GL_DRAW_STATE lines %d; frontmost %d, suppressed %d, crash reports %d, jpegs %s' % (
        text.count('GL_DRAW_STATE'), len(busy['frontmost']), len(busy['suppressed']), len(busy['crash_reports']),
        busy['jpeg_sizes']))
    for key in ('before', 'after'):
        state = busy[key]
        print('  %s: load %s; over 20%% CPU: %s; containers %d' % (
            key, [round(v, 2) for v in state['load']],
            [' '.join([p.split(None, 2)[1], p.split(None, 2)[2].rsplit('/', 1)[-1]])
             for p in state['over_20_percent_cpu']], len(state['containers'])))

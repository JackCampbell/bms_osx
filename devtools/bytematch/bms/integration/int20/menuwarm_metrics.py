#!/usr/bin/env python3
"""Lane bms-r9-menuwarm's metrics (integration 20 copy, unchanged below this docstring).

usage: menuwarm_metrics.py <evidence/label> [...]
"""
import json
import re
import statistics
import sys
from pathlib import Path


def analyze(path):
    lines = path.read_text(errors='replace').splitlines()
    def marker(text, default):
        return next((i for i, line in enumerate(lines) if text in line), default)
    start = marker('R9_MENU_BEGIN', 0)
    request = marker('R9_MAP_REQUEST', len(lines))
    menu = lines[start:request]

    def phases(source, label):
        prefix = ' ' + label + ' '
        return [(i, [float(n) for n in line.split(prefix, 1)[1].split()])
                for i, line in enumerate(source) if prefix in line]

    presents = [(i, row[0]) for i, row in phases(menu, 'GL_PRESENT')]
    if not presents:
        return {'exit': lines[-1], 'menu_presents': 0}
    begin = presents[0][1]
    cutoff = begin + 30.0
    window = [t for _, t in presents if t <= cutoff]
    frames = list(zip(window, window[1:]))
    misses = [(a, b) for a, b in frames if b - a > .050]
    end_index = next((i for i, t in presents if t > cutoff), len(menu))
    worker = [row for _, row in phases(menu, 'GL_BGCOMPILE_ROW')]
    draw_traces = [(i, line.split(' GL_PRELOAD_DRAW ', 1)[1].split()[1])
                   for i, line in enumerate(menu) if ' GL_PRELOAD_DRAW ' in line]
    host = [row for _, row in phases(menu, 'GL_MENU_FRAME') if begin <= row[0] <= cutoff]
    swaps = [row for _, row in phases(menu, 'GL_PRESENT_PHASE') if begin < row[1] <= cutoff]
    qml_samples = phases(menu[:end_index], 'GL_MENU_QML')
    qml = [row[0] for _, row in qml_samples]
    qml_late = []
    qml_cursor = 0
    for (i, a), (j, b) in zip(presents, presents[1:]):
        if b > cutoff:
            break
        while qml_cursor < len(qml_samples) and qml_samples[qml_cursor][0] < j:
            k, values = qml_samples[qml_cursor]
            if i < k and b - a > .05:
                qml_late.extend(values)
            qml_cursor += 1
    after_render = [(row[2], row[3]) for row in host]
    render = [(row[1], row[2]) for row in host]
    simulate = [(row[0], row[1]) for row in host]
    draw = [(row[2], row[3]) for row in worker]
    link = [(row[1], row[2]) for row in worker]
    compile_stage = [(row[0], row[1]) for row in worker]

    def overlap(phases, threshold):
        return sum(any(p < b and a < q and q - p >= threshold for p, q in phases) for a, b in misses)

    def summary(values):
        if not values:
            return None
        values = sorted(values)
        return {k: round(v, 3) for k, v in
                dict(median=statistics.median(values), p95=values[int(.95 * (len(values) - 1))],
                     max=values[-1], above_50=sum(v > 50 for v in values)).items()}
    def durations(phases):
        return [(b - a) * 1000 for a, b in phases]

    level = marker('CNewPostProcess::LevelInitPostEntity', len(lines))
    first_map = next((float(line.split()[0]) for line in lines[level:] if ' GL_PRESENT ' in line), None)
    load_time = first_map - float(lines[request].split()[0]) if first_map is not None else None
    disk_samples = []
    map_rows = 0
    if first_map is not None:
        requested_at = float(lines[request].split()[0])
        for line in path.with_name('iostat.txt').read_text().splitlines():
            fields = line.split()
            if len(fields) == 4 and fields[1].replace('.', '').isdigit():
                stamp, _, _, mb = map(float, fields)
                if requested_at <= stamp - 1.01 <= first_map:
                    disk_samples.append(mb)
        map_rows = sum(' GL_PRELOAD_DRAW ' in line and
                       line.split(' GL_PRELOAD_DRAW ', 1)[1].split()[1] == '1'
                       for line in lines[request:level])
    cache = json.loads(path.with_name('diagnostics.json').read_text())
    disk = cache.get('load_brought_into_cache', {}).get('bytes')
    exit_status = json.loads(path.with_name('busy.json').read_text())
    return dict(
        exit=exit_status['exit'], frontmost=exit_status['frontmost'], suppressed=exit_status['suppressed'],
        menu_duration=round(presents[-1][1] - begin, 3), frames_30s=len(frames), above_50=len(misses),
        frame_ms=summary(durations(frames)), rows_30s=sum(i < end_index and drew == '1' for i, drew in draw_traces),
        rows_at_request=sum(drew == '1' for _, drew in draw_traces),
        load_seconds=round(load_time, 3) if load_time is not None else None, load_bytes_entering_cache=disk,
        disk_mib_during_load=round(sum(disk_samples), 2) if disk_samples else None, rows_during_load=map_rows,
        prep_collect_ms=summary(durations([(row[0], row[1]) for _, row in phases(menu, 'GL_PRELOAD_PREP')
                                           if row[2] <= cutoff])),
        prep_feed_ms=summary(durations([(row[1], row[2]) for _, row in phases(menu, 'GL_PRELOAD_PREP')
                                        if row[2] <= cutoff])),
        worker_draw_pacing_ms=summary(durations([(a, b) for a, b in draw if b <= cutoff])),
        draw_call_ms=summary(durations([row for _, row in phases(menu, 'GL_PRELOAD_DRAW_CALL')
                                        if row[1] <= cutoff])),
        qml_on_late_frames_ms=summary(qml_late),
        all_frames_overlapping_10ms_draw=sum(any(p < b and a < q and q-p >= .010 for p, q in draw)
                                                 for a, b in frames),
        present_ms=summary(durations([(p, q) for p, q, _ in swaps])),
        swap_ms=summary([swap for _, _, swap in swaps]), qml_ms=summary(qml),
        main_simulate_ms=summary(durations(simulate)), main_render_ms=summary(durations(render)),
        main_end_frame_ms=summary(durations(after_render)),
        late_frame_overlaps={
            name: {str(ms): overlap(spans, ms / 1000.0) for ms in (10, 25, 40)}
            for name, spans in dict(draw=draw, link=link, compile=compile_stage, simulate=simulate,
                                    render=render, main_end_frame=after_render,
                                    swap=[(end - t / 1000.0, end) for _, end, t in swaps]).items()},
    )


for name in sys.argv[1:]:
    root = Path(name)
    result = analyze(root / 'stdout.log')
    (root / 'menuwarm-metrics.json').write_text(json.dumps(result, indent=2) + '\n')
    print(root.name, json.dumps(result))

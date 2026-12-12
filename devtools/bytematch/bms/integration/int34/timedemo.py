#!/usr/bin/env python3
"""Integration 34 (lane bms-r12-occrace): the walk1 timedemo on the staged game against integration 33's
materialsystem, Metal, at the user's settings (8x MSAA, vsync off, 1920x1200, invisible window) in the queued mode
(mat_queue_mode 2, the mode the fix touches; the user's own config now says 0).

usage: timedemo.py <int34-dir> <user bms folder (read)> <integration 33 materialsystem.dylib (read)> <demo.dem>
                   [--pairs 1]
Stages <int34-dir>/bench/s-new (the staged game) and s-old (the same with integration 33's materialsystem.dylib).
One uncounted warm-up run per stage, then the pairs back to back. Each run is bench.py's `play` (timedemo_runcount 2;
the second run counts). Before a run the script waits up to 10 minutes for other games to end; games seen during a run
are counted next to its load. Results: <int34-dir>/bench/ev/<run>/ and bench/table.json. Stages removed afterwards.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
PY = [sys.executable, '-I']


def games(own=None):
    out = subprocess.run(['ps', '-axo', 'pid=,comm='], capture_output=True, text=True).stdout
    found = []
    for line in out.splitlines():
        pid, _, executable = line.strip().partition(' ')
        if os.path.basename(executable.strip()) in ('bms_osx', 'srcds_osx') and not (
                own and executable.strip().startswith(str(own) + '/')):
            found.append(pid)
    return found


def main():
    argv = sys.argv[1:]
    pairs = 1
    if '--pairs' in argv:
        at = argv.index('--pairs')
        pairs = int(argv[at + 1])
        del argv[at:at + 2]
    if len(argv) != 4:
        sys.exit(__doc__)
    root, user, old, demo = (Path(a).resolve() for a in argv)
    work = root / 'bench'
    (work / 'demos').mkdir(parents=True, exist_ok=True)
    shutil.copy2(demo, work / 'demos' / demo.name)
    os.environ['BENCH_SOURCE'] = str(root / 'staging-game/game')
    bench = PY + [str(HERE / 'bench.py'), str(work), str(user)]
    for name in ('new', 'old'):
        if not (work / ('s-' + name)).exists():
            subprocess.run(bench + ['stage', name], check=True)
        config = work / ('s-' + name) / 'bms/cfg/config.cfg'
        text = config.read_text(errors='surrogateescape')
        text = re.sub(r'^mat_queue_mode .*$', 'mat_queue_mode "2"', text, flags=re.M)
        if 'mat_queue_mode' not in text:
            text += 'mat_queue_mode "2"\n'
        config.write_text(text, errors='surrogateescape')
    target = work / 's-old/bin/materialsystem.dylib'
    target.unlink()
    shutil.copy2(old, target)
    configs = (('int34', 'new', 'metal'), ('int33', 'old', 'metal'))
    table = []

    def run(label, stage, renderer, counted):
        for _ in range(120):
            if not games():
                break
            time.sleep(5)
        seen, stop = set(), threading.Event()

        def watch():
            while not stop.wait(3):
                seen.update(games(work / ('s-' + stage)))

        watcher = threading.Thread(target=watch)
        watcher.start()
        try:
            with open(work / (label + '.log'), 'w') as log:
                subprocess.run(bench + ['play', stage, renderer, demo.stem, label], stdout=log,
                               stderr=subprocess.STDOUT, check=True, timeout=2400)
        finally:
            stop.set()
            watcher.join()
        result = json.loads((work / 'ev' / label / 'result.json').read_text())
        last = result['results'][-1] if len(result['results']) == 2 else None
        row = dict(run=label, counted=counted, renderer=renderer, exit=result['exit'], load=result['load'][0],
                   load_end=result['load_end'], other_games=len(seen), runs_finished=len(result['results']),
                   renderer_lines=result['renderer_lines'])
        if last:
            row.update({k: last['frames'][k] for k in ('frames', 'fps', 'median_ms', 'p99_ms', 'over_50', 'over_100')})
        table.append(row)
        (work / 'table.json').write_text(json.dumps(table, indent=1))
        print(row, flush=True)

    for label, stage, renderer in configs:
        run('warm-' + label, stage, renderer, False)
    for pair in range(1, pairs + 1):
        for label, stage, renderer in configs:
            run('pair%d-%s' % (pair, label), stage, renderer, True)
    for name in ('new', 'old'):
        shutil.rmtree(work / ('s-' + name))


if __name__ == '__main__':
    main()

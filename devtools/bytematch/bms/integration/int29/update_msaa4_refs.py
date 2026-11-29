#!/usr/bin/env python3
"""Integration 29: lane bms-r12-msaa's 4x msaa4 references become the shared parity references.

usage: update_msaa4_refs.py <shared refs/gl> <lane refs/gl>
The shared 1x msaa4 images, run folders and records move to <shared>/msaa4.1x-old/ (compare.py reads only run*
folders, so they are not judged), with a copy of the floor table as it was. The lane's three runs take their
place, each record noting where it came from; floor.md and floor.json get the new msaa4 floor, computed by
macos/parity/compare.py. Refuses when msaa4.1x-old exists or a lane run did not have 4 samples.
"""
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

COMPARE = Path(__file__).resolve().parents[2] / 'macos/parity/compare.py'
RUNS = ('run1', 'run2', 'run3')
NOTE = ('4x MSAA reference from lane bms-r12-msaa (integration 29); the 1x one is in msaa4.1x-old/. A "fail" status '
        'in runs 1 and 2 is the harness not searching stdout for the sample-count line then (fixed in 2d8ff847f): '
        'every run logged "4 in use".')


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    shared, lane = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    old = shared / 'msaa4.1x-old'
    if old.exists():
        sys.exit('%s exists' % old)
    for run in RUNS:
        logs = (lane / run / 'msaa4/stdout.log').read_text(errors='replace')
        if 'MSAA: 4 samples requested, 4 in use' not in logs:
            sys.exit('%s: no "4 in use" in the lane run' % run)
        assert (lane / run / 'msaa4.png').is_file() and (shared / run / 'msaa4.png').is_file()
    old.mkdir()
    for name in ('floor.md', 'floor.json'):
        shutil.copy2(shared / name, old / name)
    for run in RUNS:
        target, previous = shared / run, old / run
        previous.mkdir()
        (target / 'msaa4.png').rename(previous / 'msaa4.png')
        (target / 'msaa4').rename(previous / 'msaa4')
        shutil.copy2(lane / run / 'msaa4.png', target / 'msaa4.png')
        shutil.copytree(lane / run / 'msaa4', target / 'msaa4')
        stats = json.loads((target / 'stats.json').read_text())
        (previous / 'stats.json').write_text(json.dumps(dict(stats, scenes={'msaa4': stats['scenes']['msaa4']}), indent=1))
        record = json.loads((lane / run / 'stats.json').read_text())['scenes']['msaa4']
        stats['scenes']['msaa4'] = dict(record, note=NOTE)
        (target / 'stats.json').write_text(json.dumps(stats, indent=1))
        table = (target / 'stats.md').read_text().splitlines()
        row = [l for l in (lane / run / 'stats.md').read_text().splitlines() if l.startswith('| msaa4 |')]
        assert len(row) == 1 and sum(l.startswith('| msaa4 |') for l in table) == 1
        table = [l for l in table if not l.startswith('| msaa4 |')]
        # The older table has no "shown" columns: the new row goes in its own small table under a note.
        header = [l for l in (lane / run / 'stats.md').read_text().splitlines() if l.startswith(('| scene |', '|---'))]
        table += ['', 'msaa4: ' + NOTE, '', *header, row[0]]
        (target / 'stats.md').write_text('\n'.join(table) + '\n')
    with tempfile.TemporaryDirectory(dir=old) as scratch:
        subprocess.run([sys.executable, str(COMPARE), str(shared), '--scenes', 'msaa4', '--out', scratch], check=True)
        new_row = [l for l in (Path(scratch) / 'floor.md').read_text().splitlines() if l.startswith('| msaa4 |')]
        new_floor = json.loads((Path(scratch) / 'floor.json').read_text())['msaa4']
    floors = json.loads((shared / 'floor.json').read_text())
    floors['msaa4'] = new_floor
    (shared / 'floor.json').write_text(json.dumps(floors, indent=1) + '\n')
    lines = (shared / 'floor.md').read_text().splitlines()
    assert len(new_row) == 1 and sum(l.startswith('| msaa4 |') for l in lines) == 1
    lines = [new_row[0] if l.startswith('| msaa4 |') else l for l in lines]
    lines += ['', 'msaa4: 4x MSAA references since integration 29 (lane bms-r12-msaa); the 1x ones are in msaa4.1x-old/.']
    (shared / 'floor.md').write_text('\n'.join(lines) + '\n')
    print(new_row[0])


if __name__ == '__main__':
    main()

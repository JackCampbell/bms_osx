#!/usr/bin/env python3
"""Extract the Linux gameplay modules and first-party ConVar-bearing ELF modules."""

import argparse
import concurrent.futures
import csv
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
CORE = {'client', 'server', 'server_srv', 'engine', 'engine_srv'}
RTTI_NAMES = (b'14ConCommandBase\0', b'6ConVar\0', b'10ConCommand\0')
EXTRA = ('GameUI2', 'BlackMesaUI', 'vaudio_vorbis', 'crashhandler')


def modules(manifest):
    seen = set()
    with manifest.open() as entries:
        for line in csv.reader(entries, delimiter='\t'):
            if line and not line[0].startswith('#') and line[1].endswith('.so'):
                seen.add(line[0])
                yield line[0], line[1]
    for name in EXTRA:
        if name not in seen:
            yield name, f'bin/{name}.so'


def run(job):
    name, module, output = job
    with (output / (name + '.log')).open('w') as log:
        result = subprocess.run(
            [sys.executable, str(HERE / 'extract.py'), str(module), str(output / (name + '.json'))],
            stdout=log, stderr=log)
    return name, result.returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path, help='Linux retail depot or linked game directory')
    parser.add_argument('output', type=Path)
    parser.add_argument('--modules', type=Path, default=HERE.parent / 'linux/modules.tsv')
    parser.add_argument('--jobs', type=int, default=2)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    jobs = []
    for name, relative in modules(args.modules):
        path = args.root / relative
        if not path.is_file():
            print(f'{name}: absent', flush=True)
        elif name in CORE or any(marker in path.read_bytes() for marker in RTTI_NAMES):
            jobs.append((name, path, args.output))
    failed = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as workers:
        for name, status in workers.map(run, jobs):
            print(f"{name}: {'failed' if status else 'extracted'}", flush=True)
            if status:
                failed.append(name)
    return bool(failed)


if __name__ == '__main__':
    sys.exit(main())

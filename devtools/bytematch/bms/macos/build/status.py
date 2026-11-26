#!/usr/bin/env python3
"""Summarize a completed Waf sweep and write a first-error row for each failed task."""
import argparse
import csv
import json
from pathlib import Path
import re

ERROR = re.compile(r'(?:fatal )?error:|^ld:|^Undefined symbols|^ar:')
PROJECTS = Path(__file__).with_name('projects.json')
PREFIXES = {
    'bms-m1-core': ('tier0/', 'tier1/', 'tier2/', 'tier3/', 'vstdlib/', 'mathlib/',
                    'common/', 'interfaces/', 'unicode/', 'bitmap/', 'vtf/', 'vpklib/',
                    'filesystem/', 'datacache/', 'public/'),
    'bms-m1-engine': ('engine/', 'dedicated/', 'video/', 'vphysics/', 'ivp/', 'studiorender/',
                      'scenefilecache/', 'soundemittersystem/', 'soundsystem/', 'replay/',
                      'launcher/', 'appframework/', 'vaudio_', 'public/engine/', 'common/curl/'),
    'bms-m1-render': ('togl/', 'materialsystem/', 'public/togl/', 'public/materialsystem/',
                      'public/shaderapi/', 'public/shaderlib/', 'appframework/sdlmgr.cpp',
                      'appframework/glm', 'appframework/displaysync', 'appframework/cocoamgr'),
    'bms-m1-game': ('game/', 'public/CharacterFile.'),
    'bms-m1-ui': ('vgui2/', 'vguimatsurface/', 'gameui/', 'gameui2/', 'blackmesaui/',
                  'serverbrowser/', 'inputsystem/', 'public/vgui', 'public/steam/',
                  'public/inputsystem/', 'stub_steam/', 'tracker/', 'common/vgui_surfacelib/'),
    'bms-m1-build': ('launcher_main/', 'dedicated_main/', 'devtools/bytematch/bms/macos/build/'),
}


def owner(path):
    matches = [(len(prefix), lane) for lane, prefixes in PREFIXES.items()
               for prefix in prefixes if path.startswith(prefix)]
    return max(matches)[1] if matches else 'unassigned'


def report(build, failures):
    source = PROJECTS.resolve().parents[5]
    projects = json.loads(PROJECTS.read_text())
    yield '| Project | Passed | Failed | Unattempted | Link |'
    yield '|---|---:|---:|---:|---|'
    for name, project in projects.items():
        directory = source / project['dir']
        expected = len(project['sources'])
        expected += sum((directory / path).is_file() for path in project.get('darwin_additions', []))
        passed = failed = 0
        link = 'blocked'
        logs = {}
        for log in sorted((build / 'task-logs' / name).glob('*.log')):
            lines = log.read_text(errors='replace').splitlines()
            task = json.loads(lines[0])
            is_compile = Path(task['output']).suffix == '.o'
            key = task['inputs'][0] if is_compile else ''
            if key not in logs or log.stat().st_mtime_ns > logs[key][0].stat().st_mtime_ns:
                logs[key] = (log, lines, is_compile, task)
        for log, lines, is_compile, task in logs.values():
            if lines[-1] == 'Exit status: 0':
                if is_compile:
                    passed += 1
                else:
                    link = 'pass'
                continue
            if is_compile:
                failed += 1
            else:
                link = 'fail'
            diagnostic = next((line for line in lines[1:] if ERROR.search(line)), lines[-1])
            diagnostic = diagnostic.replace(str(source) + '/', '')
            filename = str(task['inputs'][0]).removeprefix(str(source) + '/') if is_compile else ''
            lane = owner(diagnostic.split(':', 1)[0])
            if lane == 'unassigned':
                lane = owner(filename)
            failures.writerow([name, filename, lane, diagnostic, str(log)])
        if project.get('pending_source') and not (directory / project['pending_source']).is_file():
            link = 'missing source'
        yield f'| {name} | {passed} | {failed} | {expected - passed - failed} | {link} |'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    args = parser.parse_args()
    build = args.build.resolve()
    with (build / 'first-errors.tsv').open('w') as stream:
        failures = csv.writer(stream, dialect='excel-tab', lineterminator='\n')
        failures.writerow(['project', 'translation unit', 'owner', 'first error', 'log'])
        for line in report(build, failures):
            print(line)


if __name__ == '__main__':
    main()

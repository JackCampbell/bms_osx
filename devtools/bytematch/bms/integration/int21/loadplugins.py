#!/usr/bin/env python3
"""Load every other staged dylib (Qt plugins and QML modules) with the load-test tool.

usage: loadplugins.py <staged game dir> <loadtest-binary> <out.json>
"""
import json
import os
import subprocess
import sys
from pathlib import Path

game, tool, out = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), Path(sys.argv[3])
qt = game / 'bin/thirdparty/qt5'
env = dict(os.environ, DYLD_LIBRARY_PATH=str(game / 'bin'), DYLD_FRAMEWORK_PATH=str(qt / 'lib'))
result = {}
for path in sorted(p for d in ('plugins', 'qml') for p in (qt / d).rglob('*.dylib')):
    run = subprocess.run([str(tool), str(path), '0'], cwd=game, env=env, capture_output=True, text=True)
    text = run.stdout + run.stderr
    result[str(path.relative_to(game))] = dict(status=run.returncode, loaded='LOADED' in text.splitlines(),
                                               out=text[-400:])
out.write_text(json.dumps(result, indent=1, sort_keys=True))
failed = sorted(n for n, r in result.items() if not r['loaded'] or r['status'])
print('%d plugin dylibs, %d failed to load' % (len(result), len(failed)))
print('\n'.join(failed))

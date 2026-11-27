#!/usr/bin/env python3
"""A private stage with a new embedded bundle identifier, so Apple's per-application Metal cache
starts empty (the last letter of com.crowbarcollective.blackmesa is replaced).

usage: coldmetal_stage.py <source game> <stage> <one letter> <entitlements>
Delete $(getconf DARWIN_USER_CACHE_DIR)com.crowbarcollective.blackmes<letter> afterwards.
"""
import subprocess, sys
from pathlib import Path
source, stage, letter, entitlements = sys.argv[1], Path(sys.argv[2]), sys.argv[3], sys.argv[4]
subprocess.run(['cp', '-c', '-R', source, str(stage)], check=True)
exe = stage / 'bms_osx'
old = b'com.crowbarcollective.blackmesa'
data = exe.read_bytes()
assert data.count(old) >= 1
exe.write_bytes(data.replace(old, old[:-1] + letter.encode()))
subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements', entitlements, str(exe)], check=True)
print(exe.read_bytes().count(old[:-1] + letter.encode()), 'identifiers patched')

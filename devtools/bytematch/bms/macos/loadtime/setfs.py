#!/usr/bin/env python3
"""Lane bms-r13-loadtime: put a dylib (ad-hoc signed) into a lane stage.
usage: setfs.py <stage> <dylib> [path in the stage, default bin/filesystem_stdio.dylib; e.g. bms/bin/client.dylib]"""
import shutil, subprocess, sys
from pathlib import Path
stage, lib = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
assert '/bms-r13-loadtime/stages/' in str(stage)
dst = stage / (sys.argv[3] if len(sys.argv) > 3 else 'bin/filesystem_stdio.dylib')
dst.unlink()
shutil.copyfile(lib, dst)
dst.chmod(0o755)
subprocess.run(['codesign', '--force', '--sign', '-', str(dst)], check=True, capture_output=True)
print('%s <- %s' % (dst, lib))

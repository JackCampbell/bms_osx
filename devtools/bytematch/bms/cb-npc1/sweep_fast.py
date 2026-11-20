#!/usr/bin/env python3
"""FASTAS=1 wrapper around cb-weapons3/model/sweep.py: mounts /i386as and sets COMPILER_PATH=/i386as
so amd64 scout gcc emits assembly that the i386 scout image's as 2.22 assembles identically to retail.
Also cleans up v_*.{o,cpp,err} after each job (keeping best.cpp/best.diff) to save disk space."""
import glob
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MODEL = os.path.join(HERE, '..', 'cb-weapons3', 'model')
sys.path.insert(0, MODEL)
import sweep  # noqa: E402

os.environ.setdefault('SWEEP_LANE', 'cb-npc1')
os.environ.setdefault('CPUS', '2')
os.environ.setdefault('JOBS', '2')

if os.environ.get('FASTAS', '1') == '1':
    i386as = os.environ.get('I386AS', '/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as')
    _orig_run = subprocess.run

    def _fastas_run(cmd, *args, **kwargs):
        if isinstance(cmd, list) and len(cmd) >= 2 and cmd[0] == 'docker' and cmd[1] == 'run':
            idx = cmd.index('-v')
            cmd = (cmd[:idx] +
                   ['-v', f'{i386as}:/i386as:ro', '-e', 'COMPILER_PATH=/i386as'] +
                   cmd[idx:])
        return _orig_run(cmd, *args, **kwargs)

    sweep.subprocess.run = _fastas_run

_orig_run_job = sweep.run_job


def _clean_run_job(src, targets, spec, scorer, tree, a, log):
    try:
        return _orig_run_job(src, targets, spec, scorer, tree, a, log)
    finally:
        import re
        jobdir = os.path.join(a.out, '%s__%s' % (os.path.basename(src)[:-4], re.sub(r'\W', '_', spec)[-60:]))
        for pat in ('v_*.o', 'v_*.cpp', 'v_*.err'):
            for p in glob.glob(os.path.join(jobdir, pat)):
                try:
                    os.remove(p)
                except OSError:
                    pass


sweep.run_job = _clean_run_job

if __name__ == '__main__':
    sweep.main()

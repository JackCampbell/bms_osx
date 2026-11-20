#!/usr/bin/env python3
"""FASTAS=1 wrapper around cb-weapons3/model/sweep.py for bms-cb-npc3.

Compiles PCH and variant .cpp -> .s in the amd64 scout image (Rosetta) and assembles
.s -> .o with the i386 scout image's `as --32` (exact retail relaxation, ~3x faster).
Defaults: --lane cb-npc3, --cmd cb-npc3/compile_cmd.txt, FASTAS=1, CPUS=2, JOBS=2.
"""
import hashlib
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
W3_MODEL = os.path.abspath(os.path.join(HERE, '..', 'cb-weapons3', 'model'))
sys.path.insert(0, W3_MODEL)
import sweep  # noqa: E402

IMAGE_AMD64 = os.environ.get('IMAGE_AMD64', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0')
IMAGE_I386 = os.environ.get('IMAGE_I386', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0')
I386AS = os.environ.get('I386AS', '/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as')
FASTAS = os.environ.get('FASTAS', '1') != '0'
USE_I386AS = FASTAS and os.access(os.path.join(I386AS, 'as'), os.X_OK)
MOUNT = sweep.MOUNT


def compile_all_fastas(files, tree, cmdfile, a):
    cmd = open(cmdfile).read().strip()
    cmd = cmd.replace('-gdwarf-4 -g2', '').replace('-fvar-tracking-assignments', '')
    logdir = os.path.join(a.out, '_scripts')
    os.makedirs(logdir, exist_ok=True)
    stamp = '%d_%d' % (os.getpid(), int(time.time() * 1000))
    script = os.path.join(logdir, 'c%s.lst' % stamp)
    driver = os.path.join(logdir, 'c%s.sh' % stamp)
    pre = []
    hdr = None if a.no_pch else sweep.first_header(files[0][1], cmd, tree)
    if hdr:
        key = hashlib.md5((cmd + hdr[0] + ('fastas' if FASTAS else 'i386')).encode()).hexdigest()[:10]
        pch = '%s/%s/%s.gch' % (os.path.relpath(a.out, tree), '_pch/' + key, hdr[1])
        c = re.sub(r'\s-o\s+@OBJ@', ' ', cmd).replace('-c @SRC@', '').replace('@SRC@', '')
        c += ' -x c++-header %s -o %s/%s.tmp' % (hdr[0], MOUNT, pch)
        pre.append('mkdir -p %s/%s' % (MOUNT, os.path.dirname(pch)))
        pre.append('[ -s %s/%s ] || { %s > %s/%s.err 2>&1 && mv %s/%s.tmp %s/%s; }' % (
            MOUNT, pch, c, MOUNT, pch, MOUNT, pch, MOUNT, pch))
        for jd in sorted({os.path.dirname(p) for p, _ in files}):
            src_, dst = '%s/%s' % (MOUNT, pch), '%s/%s/%s.gch' % (MOUNT, os.path.relpath(jd, tree), hdr[1])
            pre.append('[ -s %s ] && { ln -f %s %s 2>/dev/null || cp %s %s; }' % (src_, src_, dst, src_, dst))
    rel_bases = []
    two_step = FASTAS and not USE_I386AS
    with open(script, 'w') as f:
        for path, orig in files:
            rel = os.path.relpath(path, tree)
            b = rel[:-4]
            rel_bases.append(b)
            if two_step:
                c = cmd.replace('@SRC@', '%s/%s' % (MOUNT, rel)).replace('@OBJ@', '%s/%s.s' % (MOUNT, b)).replace(' -c ', ' -S ')
                c += ' -iquote %s/%s' % (MOUNT, os.path.dirname(os.path.relpath(orig, tree)))
                f.write('( %s %s > %s/%s.err 2>&1 || rm -f %s/%s.s )\n' % (c, os.environ.get('EXTRA', ''), MOUNT, b, MOUNT, b))
            else:
                c = cmd.replace('@SRC@', '%s/%s' % (MOUNT, rel)).replace('@OBJ@', '%s/%s.o' % (MOUNT, b))
                c += ' -iquote %s/%s' % (MOUNT, os.path.dirname(os.path.relpath(orig, tree)))
                f.write('( %s %s > %s/%s.err 2>&1 || rm -f %s/%s.o )\n' % (c, os.environ.get('EXTRA', ''), MOUNT, b, MOUNT, b))
    for path, _ in files:
        for ext in ('.o', '.s'):
            p = path[:-4] + ext
            if os.path.exists(p):
                os.remove(p)
    cpus = str(os.environ.get('CPUS', '2'))
    jobs = str(os.environ.get('JOBS', '2'))
    fake_cpu = os.path.join(tree, 'devtools', 'bytematch', 'bms', 'linux', 'fake_cpuinfo')
    mounts = ['-v', '%s:%s' % (tree, MOUNT)]
    if os.path.exists(fake_cpu):
        mounts += ['-v', '%s:/proc/cpuinfo:ro' % fake_cpu]
    if USE_I386AS:
        mounts += ['-v', '%s:/i386as:ro' % I386AS, '-e', 'COMPILER_PATH=/i386as']
    cc_name = 'bms-%s-sweep-%d' % (a.lane, os.getpid())
    with open(driver, 'w') as f:
        f.write(''.join(p + '\n' for p in pre))
        f.write("cat %s/%s | xargs -d '\\n' -P %s -I{} bash -c '{}'\n" % (
            MOUNT, os.path.relpath(script, tree), jobs))
    cc_image = IMAGE_AMD64 if FASTAS else IMAGE_I386
    subprocess.run(['docker', 'run', '--rm', '--cpus', cpus, '--name', cc_name,
                    '--platform', 'linux/amd64', *mounts, cc_image, 'bash',
                    '%s/%s' % (MOUNT, os.path.relpath(driver, tree))], stdout=subprocess.DEVNULL)
    if two_step:
        as_driver = os.path.join(logdir, 'as%s.sh' % stamp)
        with open(as_driver, 'w') as f:
            f.write('#!/bin/bash\n')
            for b in rel_bases:
                f.write('[ -s "%s/%s.s" ] && as --32 -o "%s/%s.o" "%s/%s.s" && rm -f "%s/%s.s"\n' % (
                    MOUNT, b, MOUNT, b, MOUNT, b, MOUNT, b))
            f.write('true\n')
        as_name = 'bms-%s-sweep-as-%d' % (a.lane, os.getpid())
        subprocess.run(['docker', 'run', '--rm', '--cpus', cpus, '--name', as_name,
                        '--platform', 'linux/amd64', '-v', '%s:%s' % (tree, MOUNT),
                        IMAGE_I386, 'bash', '%s/%s' % (MOUNT, os.path.relpath(as_driver, tree))],
                       stdout=subprocess.DEVNULL)
        os.remove(as_driver)
    os.remove(script)
    os.remove(driver)


sweep.compile_all = compile_all_fastas
sweep.DEF_CMD = os.path.join(HERE, 'compile_cmd.txt')
os.environ.setdefault('SWEEP_LANE', 'cb-npc3')
os.environ.setdefault('SWEEP_CMD', sweep.DEF_CMD)

if __name__ == '__main__':
    sweep.main()

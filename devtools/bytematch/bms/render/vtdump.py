#!/usr/bin/env python3
"""Clang vtable layout (-fdump-vtable-layouts, i386, our compile flags) of one class, also for
abstract classes and TUs that don't compile yet: the TU is cut after the class declaration (or
reduced to its #include lines when the class lives in a header) and a probe class deriving from it
with an out-of-line key function is appended, so every slot is named ([pure] for missing ones).

usage: vtdump.py <build log> <tu.cpp> <class> [...]   -> dump on stdout, input for vtjoin.py
       vtdump.py --records <build log> <tu.cpp> <type> [...]   record layouts of types declared
                 in the TU's headers (probe: the TU's #include lines plus one object per type)
       vtdump.py --class-records <build log> <tu.cpp> <class> [...]   record layouts of classes
                 declared in the TU itself (same probe as the vtable mode)
"""
import sys, os, re, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'matsys'))
from srcvt import compile_flags, CLANG, SYSROOT


def probe_source(text, classes):
    cut = None
    for cls in classes:
        m = re.search(r'^class\s+' + re.escape(cls) + r'\b[^;]*?\{', text, re.M)
        if not m:
            continue
        depth, i = 0, m.end() - 1
        while True:
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        end = text.index(';', i) + 1
        cut = max(cut or 0, end)
    if cut is None:
        body = '\n'.join(l for l in text.split('\n') if l.startswith('#include'))
    else:
        body = text[:cut]
    for n, cls in enumerate(classes):
        body += f'\nstruct VtProbe{n} : {cls} {{ virtual void VtProbeKey(); }};\nvoid VtProbe{n}::VtProbeKey() {{}}\n'
    return body


def main():
    records = sys.argv[1] in ('--records', '--class-records')
    inline = sys.argv[1] == '--class-records'
    args = sys.argv[2:] if records else sys.argv[1:]
    log, tu, classes = args[0], os.path.abspath(args[1]), args[2:]
    flags = compile_flags(log, tu)
    text = open(tu, newline='').read()
    probe = os.path.join(os.path.dirname(tu), '_vtprobe_' + os.path.basename(tu))
    if records and not inline:
        src = '\n'.join(l for l in text.split('\n') if l.startswith('#include'))
        src += ''.join(f'\n{t} g_RecordProbe{n};' for n, t in enumerate(classes)) + '\n'
    else:
        src = probe_source(text, classes)
    open(probe, 'w', newline='').write(src)
    rd = subprocess.run([CLANG, '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
    cmd = [CLANG, '-target', 'i386-unknown-linux-gnu', '-std=gnu++11', '-nostdinc', '-w', '-fsigned-char',
           '-S', '-emit-llvm', '-o', '/dev/null', '-ferror-limit=0', '-Wno-c++11-narrowing',
           '-fdelayed-template-parsing', '-Xclang', '-fdump-record-layouts' if records else '-fdump-vtable-layouts']
    for d in ['usr/include/c++/4.8', 'usr/include/x86_64-linux-gnu/c++/4.8/32', 'usr/include/c++/4.8/backward']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += ['-isystem', os.path.join(rd, 'include')]
    for d in ['usr/include/x86_64-linux-gnu', 'usr/include']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += [f for f in flags if not f.startswith('-include')] + [probe]
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, cwd=os.path.dirname(tu))
    finally:
        os.remove(probe)
    out = p.stdout
    for n, cls in enumerate(classes):
        out = out.replace(f"Vtable for 'VtProbe{n}'", f"Vtable for '{cls}'")
    sys.stdout.write(out)
    errs = [l for l in p.stderr.splitlines() if 'error' in l]
    if errs:
        sys.stderr.write('\n'.join(errs[:20]) + '\n')


if __name__ == '__main__':
    main()

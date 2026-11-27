#!/usr/bin/env python
"""Load every module of a native game tree and compare its interface names with the Linux build.

usage: loadtest.py <game-dir> <loadtest-binary> <out.json> [<linux.json>]
Run on macOS against the Darwin build, or in the scout i386 image (Python 3.2) against the Linux
modules; a Linux result as fourth argument compares the interface names module by module.
"""
import glob, json, os, platform, subprocess, sys


def output(cmd, **kwargs):
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         universal_newlines=True, **kwargs)
    text = p.communicate()[0]
    return p.returncode, text


def symbol(path):
    # Stripped Linux modules keep their symbol table in the .dbg file beside them.
    table = path + '.dbg' if os.path.exists(path + '.dbg') else path
    for line in output(['nm', table])[1].splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2].lstrip('_') == 'ZN12InterfaceReg16s_pInterfaceRegsE':
            return parts[0]
    return '0'


def main():
    game, tool, out = [os.path.abspath(a) for a in sys.argv[1:4]]
    linux = json.load(open(sys.argv[4])) if len(sys.argv) > 4 else None
    mac = platform.system() == 'Darwin'
    suffix = '.dylib' if mac else '.so'
    env = dict(os.environ)
    if mac:
        env['DYLD_LIBRARY_PATH'] = os.path.join(game, 'bin')
        # The stage links the Qt build of its own architecture (Homebrew arm64, or the Intel prefix).
        env['DYLD_FRAMEWORK_PATH'] = os.path.join(game, 'bin/thirdparty/qt5/lib')
    result = {}
    modules = sorted(glob.glob(game + '/bin/*' + suffix)) + sorted(glob.glob(game + '/bms/bin/*' + suffix))
    for module in modules:
        name = os.path.basename(module)[:-len(suffix)]
        status, text = output([tool, module, symbol(module)], cwd=game, env=env)
        lines = text.splitlines()
        result[name] = dict(loaded='LOADED' in lines, status=status,
                            interfaces=sorted(l.split(' ', 1)[1] for l in lines if l.startswith('INTERFACE ')),
                            error=[l for l in lines if l.startswith('LOAD-FAIL')] or
                            (lines[-5:] if status else []))
    json.dump(result, open(out, 'w'), indent=1, sort_keys=True)
    bad = dict((n, r) for n, r in result.items() if not r['loaded'] or r['status'])
    print('%d modules, %d failed to load, %d interface names' % (
        len(result), len(bad), sum(len(r['interfaces']) for r in result.values())))
    for n, r in sorted(bad.items()):
        print('%s %s %s' % (n, r['status'], r['error']))
    if linux:
        differ = 0
        for n, r in sorted(result.items()):
            other = linux.get(n)
            if other is None:
                print('no Linux module for %s' % n)
                continue
            missing = sorted(set(other['interfaces']) - set(r['interfaces']))
            extra = sorted(set(r['interfaces']) - set(other['interfaces']))
            if missing or extra or not r['loaded']:
                differ += 1
                print('%s: missing %s extra %s (linux loaded %s)' % (n, missing, extra, other['loaded']))
        print('Linux modules without a macOS module: %s' % sorted(set(linux) - set(result)))
        print('modules with different interface names: %d' % differ)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()

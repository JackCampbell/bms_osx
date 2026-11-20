#!/usr/bin/env python3
"""Compile source variants of one TU of any render module in one container and score each.

usage: svar.py <togl|shaderapidx9|dbg|dx9|shaderlib> <tu> <variants.txt> [symbol regex ...]

variants.txt: blocks separated by lines '=== name'; each block is OLD text, a line '---', then NEW
text (several OLD/NEW pairs per variant separated by '+++'). An empty block is the unmodified file.
Each variant becomes <tu>__<name>.cpp next to the original, starting with a #line directive so
__FILE__ and __LINE__ stay the original's; it is compiled with the TU's command from the last tu.sh
log (run tu.sh once first) into obj_logs/svar/<tu>/<name>.o, then scored with the strict matcher.
Prints per variant: exact count in the object, and for each symbol regex the status and sizes.
Env: JOBS (parallel compiles inside the container, default 2), BASE (variant name to diff against:
lists functions whose status differs), IMAGE, CPUS.
"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
MODS = {'togl': ('togl', 'libtogl'), 'shaderapidx9': ('materialsystem/shaderapidx9', 'shaderapidx9'),
        'dbg': ('materialsystem/stdshaders', 'stdshader_dbg'), 'dx9': ('materialsystem/stdshaders', 'stdshader_dx9'),
        'shaderlib': ('materialsystem/shaderlib', 'stdshader_dx9')}
RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/%s.so'


def parse(path):
    out, name, buf = [], None, []
    for line in open(path).read().split('\n'):
        if line.startswith('=== '):
            if name: out.append((name, '\n'.join(buf)))
            name, buf = line[4:].strip(), []
        else:
            buf.append(line)
    if name: out.append((name, '\n'.join(buf)))
    return out


def main():
    mod, tu, vf = sys.argv[1:4]
    syms = [re.compile(s) for s in sys.argv[4:]]
    proj, lib = MODS[mod]
    log = open(os.path.join(SRC, 'obj_logs/tu/render_%s.log' % mod)).read().split('\n')
    pat = re.compile(r'-c /workspace/src/%s/([^ ]*/)?%s\.cpp' % (re.escape(proj), re.escape(tu)))
    cmd = [l for l in log if pat.search(l)]
    if not cmd:
        sys.exit('no compile line for %s in render_%s.log (run tu.sh once)' % (tu, mod))
    cmd = re.sub(r'^.*mkdir -p [^&]*&& ', '', cmd[-1])
    cmd = re.sub(r' -MMD -MP -MF \S+ -MT \S+', '', cmd)
    m = pat.search(cmd)
    srcpath = m.group(0)[3:]
    rel = srcpath[len('/workspace/src/'):]
    orig = open(os.path.join(SRC, rel)).read()
    outdir = os.path.join(SRC, 'obj_logs/svar', tu)
    os.makedirs(outdir, exist_ok=True)
    variants, copies, script = [], [], []
    for name, body in parse(vf):
        text = orig
        ok = True
        if body.strip():
            for pair in body.split('\n+++\n'):
                old, new = pair.split('\n---\n')
                old, new = old.strip('\n'), new.strip('\n')
                if old not in text:
                    print('%s: OLD text not found: %r' % (name, old[:60])); ok = False; break
                text = text.replace(old, new, 1)
        if not ok: continue
        crel = rel[:-4] + '__' + name + '.cpp'
        open(os.path.join(SRC, crel), 'w').write('#line 1 "%s"\n' % srcpath + text)
        copies.append(os.path.join(SRC, crel))
        o = '/workspace/src/obj_logs/svar/%s/%s.o' % (tu, name)
        c = cmd.replace(srcpath, '/workspace/src/' + crel)
        c = re.sub(r' -o \S+\.o ', ' -o %s ' % o, c)
        script.append('( %s ) > /workspace/src/obj_logs/svar/%s/%s.log 2>&1 || echo "FAILED %s"' % (c, tu, name, name))
        variants.append(name)
        try: os.remove(os.path.join(outdir, name + '.o'))
        except FileNotFoundError: pass
    jobs = int(os.environ.get('JOBS', 2))
    sh = ['. /image_env.sh', 'cd /workspace/src/%s' % proj]
    for i in range(0, len(script), jobs):
        sh.append(' & '.join(script[i:i + jobs]) + ' & wait')
    L = os.path.join(SRC, 'devtools/bytematch/bms/linux')
    env = os.environ.copy()
    env['PATH'] = os.path.join(HERE, 'bin') + ':' + env.get('PATH', '')
    env.setdefault('FASTAS', '1')
    try:
        subprocess.run(['docker', 'run', '--rm', '--cpus', os.environ.get('CPUS', '2'),
                        '--name', 'render-r2-svar-%s-%d' % (tu, os.getpid()), '--platform', 'linux/amd64',
                        '-v', SRC + ':/workspace/src', '-v', L + '/fake_cpuinfo:/proc/cpuinfo:ro',
                        '-v', L + '/image_env.sh:/image_env.sh:ro',
                        os.environ.get('IMAGE', 'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0'),
                        'bash', '-c', '\n'.join(sh)], env=env, check=False)
    finally:
        for c in copies: os.remove(c)
    fnm = os.path.join(SRC, 'obj_logs/fnmatch_named_strict.py')
    if not os.path.exists(fnm): fnm = os.path.join(L, 'fnmatch_named.py')
    mp = subprocess.run([os.path.join(HERE, 'maps/merged.sh'), lib], capture_output=True, text=True).stdout.strip()
    py = os.path.join(SRC, 'devtools/bytematch/.venv-bms/bin/python')
    res = {}
    for name in variants:
        o = os.path.join(outdir, name + '.o')
        if not os.path.exists(o):
            print('%s: compile failed (see obj_logs/svar/%s/%s.log)' % (name, tu, name)); continue
        subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-objcopy', '--redefine-sym',
                        '_GLOBAL__sub_I_%s__%s.cpp=_GLOBAL__sub_I_%s.cpp' % (tu, name, tu), o], check=True)
        tmp = os.path.join(outdir, 'tmp_' + name)
        os.makedirs(tmp, exist_ok=True)
        os.replace(o, os.path.join(tmp, tu + '.o'))
        js = os.path.join(outdir, name + '.json')
        subprocess.run([py, fnm, '--quiet', '--no-search', '--retail-map', mp, '--json', js, RETAIL % lib,
                        os.path.join(tmp, tu + '.o')], capture_output=True, text=True)
        os.replace(os.path.join(tmp, tu + '.o'), o)
        os.rmdir(tmp)
        fs = json.load(open(js))
        res[name] = {f['name']: f for f in fs}
        ex = sum(f['status'] == 'exact' for f in fs)
        parts = []
        for s in syms:
            for f in fs:
                if s.search(f['name']):
                    parts.append('%s %s %d' % (f['name'][:50], f['status'], f['size']))
        print('%-16s exact=%d  %s' % (name, ex, ' | '.join(parts)))
    base = os.environ.get('BASE')
    if base and base in res:
        for name in variants:
            if name == base or name not in res: continue
            for n in sorted(set(res[base]) | set(res[name])):
                a = res[base].get(n, {}).get('status'); b = res[name].get(n, {}).get('status')
                if a != b and 'exact' in (a, b):
                    print('  %s: %s %s -> %s' % (name, n[:90], a, b))


main()

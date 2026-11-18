#!/usr/bin/env python3
"""Class layouts of a source tree as Black Mesa's Linux build would see them.

For each retail class (from retail.py output) this finds the file that
declares it in the tree, then compiles one probe translation unit per
(module context, declaring file) with clang for i386-unknown-linux-gnu
against the Steam Runtime scout sysroot (GCC 4.8 libstdc++ headers), using
the defines and include directories of the module's VPC project evaluated
for LINUX32. Each probe derives an empty class with an out-of-line key
function from the target class, so the LLVM IR holds the full vtable group
(mangled slot names, comparable with the retail symbols after demangling),
and `-fdump-record-layouts` gives sizeof, alignment, bases and members.

Writes <scratch>/source/<tree>.json:
  {context: {class: {file, size, align, nvsize, bases, fields, tables}}}
and <tree>.failures.json with the probes that didn't compile.

Usage: srclayouts.py --tree leak|sdkmp|ours [--context NAME ...] [-j N]
"""
import argparse
import collections
import concurrent.futures
import glob
import hashlib
import json
import os
import re
import subprocess
import sys

import paths

sys.path.insert(0, os.path.join(paths.ROOT, 'devtools', 'bytematch', 'manifests', 'scripts'))
sys.path.insert(0, paths.VTABLES)
import vpc_defines  # noqa: E402
import vtlayout  # noqa: E402

CLANG = os.environ.get('BMS_CLANG', '/opt/homebrew/opt/llvm/bin/clang++')
SYSROOT = os.environ.get('BMS_SYSROOT', '/Volumes/Expansion/mac-ports/blackmesa-work/layouts/sysroot')
LINUX_FLAGS = ['LINUXALL', 'LINUX32', 'POSIX', 'GL', 'SDL']

# context -> VPC project, retail modules, declaration search dirs, prelude headers, defines to drop/add.
# Black Mesa's game modules carry HL2 classes but no HL2MP ones, so HL2MP is dropped from the hl2mp projects.
CONTEXTS = {
    'server': dict(vpc='game/server/server_hl2mp.vpc', modules=['server_srv', 'server'],
                   dirs=['game/server', 'game/shared'], prelude=['cbase.h'], drop=['HL2MP']),
    'client': dict(vpc='game/client/client_hl2mp.vpc', modules=['client'],
                   dirs=['game/client', 'game/shared'], prelude=['cbase.h'], drop=['HL2MP']),
    'engine': dict(vpc='engine/engine.vpc', modules=['engine', 'engine_srv'], dirs=['engine']),
    'materialsystem': dict(vpc='materialsystem/materialsystem.vpc', modules=['materialsystem', 'materialsystem_srv'],
                           dirs=['materialsystem']),
    'shaderapidx9': dict(vpc='materialsystem/shaderapidx9/shaderapidx9.vpc',
                         modules=['shaderapidx9', 'shaderapiempty', 'shaderapiempty_srv'],
                         dirs=['materialsystem/shaderapidx9', 'materialsystem/shaderapiempty']),
    'stdshader_dx9': dict(vpc='materialsystem/stdshaders/stdshader_dx9.vpc', modules=['stdshader_dx9', 'stdshader_dbg'],
                          dirs=['materialsystem/stdshaders']),
    'vgui2': dict(vpc='vgui2/src/vgui_dll.vpc', modules=['vgui2'], dirs=['vgui2/src']),
    'vguimatsurface': dict(vpc='vguimatsurface/vguimatsurface.vpc', modules=['vguimatsurface'], dirs=['vguimatsurface']),
    'GameUI': dict(vpc='gameui/GameUI.vpc', modules=['GameUI', 'GameUI2', 'BlackMesaUI'], dirs=['gameui']),
    'ServerBrowser': dict(vpc='serverbrowser/serverbrowser.vpc', modules=['ServerBrowser'], dirs=['serverbrowser']),
    'filesystem_stdio': dict(vpc='filesystem/filesystem_stdio.vpc', modules=['filesystem_stdio'], dirs=['filesystem']),
    'datacache': dict(vpc='datacache/datacache.vpc', modules=['datacache', 'datacache_srv'], dirs=['datacache']),
    'studiorender': dict(vpc='studiorender/studiorender.vpc', modules=['studiorender', 'studiorender_srv'],
                         dirs=['studiorender']),
    'vphysics': dict(vpc='vphysics/vphysics.vpc', modules=['vphysics', 'vphysics_srv'], dirs=['vphysics']),
    'inputsystem': dict(vpc='inputsystem/inputsystem.vpc', modules=['inputsystem'], dirs=['inputsystem']),
    'launcher': dict(vpc='launcher/launcher.vpc', modules=['launcher'], dirs=['launcher']),
    'dedicated': dict(vpc='dedicated/dedicated.vpc', modules=['dedicated', 'dedicated_srv'], dirs=['dedicated']),
    'replay': dict(vpc='replay/replay.vpc', modules=['replay', 'replay_srv'], dirs=['replay']),
    'soundemittersystem': dict(vpc='soundemittersystem/soundemittersystem.vpc',
                               modules=['soundemittersystem', 'soundemittersystem_srv'], dirs=['soundemittersystem']),
    'scenefilecache': dict(vpc='scenefilecache/scenefilecache.vpc', modules=['scenefilecache', 'scenefilecache_srv'],
                           dirs=['scenefilecache']),
    'tier0': dict(vpc='tier0/tier0.vpc', modules=['libtier0', 'libtier0_srv'], dirs=['tier0']),
    'vstdlib': dict(vpc='vstdlib/vstdlib.vpc', modules=['libvstdlib', 'libvstdlib_srv'], dirs=['vstdlib']),
    'togl': dict(vpc='togl/togl.vpc', modules=['libtogl'], dirs=['togl']),
    'public': dict(vpc=None, modules=['bsppack', 'bugreporter_filequeue', 'bugreporter_public', 'serverplugin_empty',
                                      'sourcevr', 'vaudio_vorbis', 'video_services', 'vtex_dll'], dirs=[]),
}
# directories searched for declarations in every context, after the context's own
COMMON_DIRS = ['public', 'common', 'tier1', 'mathlib', 'vgui2/vgui_controls', 'tier2', 'tier3', 'vstdlib', 'tier0']
BASE_DEFINES = ['NDEBUG', 'GNUC', 'POSIX', '_POSIX', 'LINUX', '_LINUX', 'COMPILER_GCC', '_DLL_EXT=.so',
                '_EXTERNAL_DLL_EXT=.so', 'USE_SDL', 'DX_TO_GL_ABSTRACTION', 'GL_GLEXT_PROTOTYPES',
                'VERSION_SAFE_STEAM_API_INTERFACES', 'RAD_TELEMETRY_DISABLED', 'VPROF_LEVEL=1', 'PLATFORM_POSIX']
SKIP_DIRS = {'thirdparty', 'external', 'dx9sdk', 'dx10sdk', 'lib', 'devtools', 'hammer', 'linux_sdk', 'unittests',
             'utils', 'tools', 'sfmobjects', 'movieobjects', 'dmserializers', 'datamodel', 'build', 'build-native',
             'build-retail', '.git', 'waf', 'gcsdk', 'raytrace', 'fgdlib', 'dmxloader', 'sdklauncher'}
DECL = re.compile(r'^\s*(?:template\s*<[^;{]*>\s*)?(?:abstract_class|class|struct)\s+'
                  r'(?:(?:DLL_CLASS_EXPORT|PLATFORM_CLASS|VGUI_EXPORT|ALIGN16|ALIGN32|ALIGN8|ALIGN4|CLIENTDLL_EXPORT|'
                  r'MATERIALSYSTEM_EXPORT|TIER0_EXPORT|TIER1_EXPORT|DLL_EXPORT|NOVTABLE|__declspec\(\w+\))\s+)*'
                  r'([A-Za-z_]\w*)\s*(?:final\s*)?(?::(?!:)[^;]*|\{[^;]*|)$')


def compile_base(tree, ctx_inc, defines):
    rd = subprocess.run([CLANG, '-print-resource-dir'], capture_output=True, text=True).stdout.strip()
    cmd = [CLANG, '-target', 'i386-unknown-linux-gnu', '-std=gnu++11', '-nostdinc', '-w', '-Wno-everything',
           '-Wno-c++11-narrowing', '-Wno-reserved-user-defined-literal', '-Wno-register', '-fdelayed-template-parsing',
           '-ferror-limit=0', '-fsigned-char', '-fno-strict-aliasing', '-S', '-emit-llvm', '-O0',
           '-Xclang', '-fdump-record-layouts', '-Xclang', '-fdump-vtable-layouts']
    for d in ['usr/include/c++/4.8', 'usr/include/x86_64-linux-gnu/c++/4.8/32', 'usr/include/c++/4.8/backward']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += ['-isystem', os.path.join(rd, 'include')]
    for d in ['usr/include/x86_64-linux-gnu', 'usr/include']:
        cmd += ['-isystem', os.path.join(SYSROOT, d)]
    cmd += [f'-I{os.path.join(tree, i)}' for i in ctx_inc] + [f'-I{tree}']
    cmd += ['-idirafter', os.path.join(paths.VTABLES, 'shim'), '-idirafter', os.path.join(SYSROOT, 'usr/include/SDL2')]
    cmd += ['-include', os.path.join(paths.HERE, 'shim', 'bms_probe_compat.h')]
    cmd += [f'-D{d}' for d in defines]
    return cmd


def context_settings(tree, name, ctx):
    """-> (include dirs relative to the tree, defines)."""
    defines = list(BASE_DEFINES)
    inc = []
    vpc = ctx.get('vpc')
    src = None
    for root in (tree, paths.TREES['leak']):
        if vpc and os.path.exists(os.path.join(root, vpc)):
            src = root
            break
    if src:
        r = vpc_defines.evaluate(os.path.join(src, vpc), src, LINUX_FLAGS, 'Release')
        projdir = os.path.dirname(os.path.join(src, vpc))
        for d in r['defines']:
            if '$' in d or d.split('=')[0] in ctx.get('drop', []) or d.startswith(('sprintf=', 'strncpy=', '_snprintf=')):
                continue
            if d not in defines:
                defines.append(d)
        for i in r['include_dirs']:
            rel = os.path.relpath(os.path.normpath(os.path.join(projdir, i.replace('\\', '/'))), src)
            if not rel.startswith('..') and rel not in inc:
                inc.append(rel)
    for i in ['common', 'public', 'public/tier0', 'public/tier1', 'game/shared'] + ctx['dirs']:
        if i not in inc:
            inc.append(i)
    return inc, defines


INCLUDE = re.compile(r'^\s*#\s*include\s*["<]([^">]+)[">]', re.M)


def scan_decls(tree):
    """-> (short class name -> [relative files], header basename -> [.cpp files including it])."""
    out = collections.defaultdict(list)
    includers = collections.defaultdict(list)
    for dp, dns, fns in os.walk(tree):
        rel = os.path.relpath(dp, tree)
        top = rel.split(os.sep)[0]
        if top in SKIP_DIRS or any(p.startswith('.') for p in rel.split(os.sep) if p != '.'):
            dns[:] = []
            continue
        for f in fns:
            if not f.endswith(('.h', '.cpp')):
                continue
            p = os.path.join(dp, f)
            try:
                text = open(p, encoding='latin-1').read()
            except OSError:
                continue
            r = os.path.relpath(p, tree)
            for line in text.splitlines():
                m = DECL.match(line)
                if m and r not in out[m.group(1)]:
                    out[m.group(1)].append(r)
            if f.endswith('.cpp'):
                for inc in INCLUDE.findall(text):
                    includers[os.path.basename(inc).lower()].append(r)
    return out, includers


def includer_for(header, ctx, includers):
    """A .cpp of the context that includes `header`, nearest directory first."""
    hdir = os.path.dirname(header)
    cands = [c for c in includers.get(os.path.basename(header).lower(), []) if c != header]

    def rank(c):
        own = next((i for i, x in enumerate(ctx['dirs']) if c.startswith(x + '/')), None)
        return (os.path.dirname(c) != hdir, own is None, own or 0, c)

    cands = [c for c in cands if not (ctx is CONTEXTS['client'] and c.startswith('game/server/')) and
             not (ctx is CONTEXTS['server'] and c.startswith('game/client/'))]
    return sorted(cands, key=rank)[0] if cands else None


def retail_classes(mods):
    """(class -> {'poly': bool}) for the classes of the given retail modules."""
    out = {}
    for m in mods:
        p = os.path.join(paths.RETAIL, m + '.json')
        if not os.path.exists(p):
            continue
        d = json.load(open(p))
        for c, v in d['classes'].items():
            if '<' in c or '(' in c or 'anonymous' in c or c.startswith('std::') or c.startswith('__'):
                continue
            out.setdefault(c, {'poly': False})
            out[c]['poly'] |= bool(v.get('tables'))
        sp = os.path.join(paths.RETAIL, m + '.sizes.json')
        if os.path.exists(sp):
            for c in json.load(open(sp))['classes']:
                if '<' not in c and '(' not in c and 'anonymous' not in c and not c.startswith('std::'):
                    out.setdefault(c, {'poly': False})
    return out


def pick_files(name, ctx, decls, client):
    short = name.split('::')[-1]
    cands = list(decls.get(short, []))
    if client and not cands and short.startswith('C_'):
        cands = list(decls.get('C' + short[2:], []))
    if '::' in name and not cands:
        cands = list(decls.get(name.split('::')[-2], []))

    def rank(f):
        d = ctx['dirs']
        own = next((i for i, x in enumerate(d) if f.startswith(x + '/')), None)
        com = next((i for i, x in enumerate(COMMON_DIRS) if f.startswith(x + '/')), None)
        other_game = f.startswith('game/') and own is None
        return (own is None, com is None, other_game, f.endswith('.cpp'), f)

    cands = [f for f in cands if not (client and f.startswith('game/server/')) and
             not (ctx is CONTEXTS['server'] and f.startswith('game/client/'))]
    return sorted(cands, key=rank)[:3]


IR_VT = re.compile(r'^@_ZTV\d+__bm_p_(\d+) = .*?constant \{[^}]*\} \{ (.*) \}(?:, comdat)?, align \d+$', re.M)
ARR = re.compile(r'\[\d+ x ptr\] \[(.*?)\](?=, \[\d+ x ptr\] \[|$)')


def parse_ir(text):
    """probe index -> [ {offset_to_top, vbase_offsets, slots(mangled)} ]."""
    out = {}
    for m in IR_VT.finditer(text):
        tables = []
        for arr in ARR.finditer(m.group(2)):
            ents = [e.strip() for e in re.split(r',\s*(?=ptr )', arr.group(1))]
            rtti = next((i for i, e in enumerate(ents) if '@_ZTI' in e and '__bm_p_' in e), None)
            if rtti is None or rtti == 0:
                continue

            def num(e):
                if e == 'ptr null':
                    return 0
                mm = re.search(r'i32 (-?\d+)', e)
                return int(mm.group(1)) if mm else None

            slots = []
            for e in ents[rtti + 1:]:
                mm = re.match(r'ptr @"?([^",\s]+)"?$', e)
                slots.append(mm.group(1) if mm else e)
            t = {'offset_to_top': num(ents[rtti - 1]), 'slots': slots}
            if rtti > 1:
                t['vbase_offsets'] = [num(e) for e in ents[:rtti - 1]]
            tables.append(t)
        if tables and tables[0]['slots'] and '__bm_key' in tables[0]['slots'][-1]:
            tables[0]['slots'].pop()
        out[int(m.group(1))] = tables
    return out


VT_SLOT = re.compile(r'^\s*\d+ \| (.*)$')


def parse_vtdump(text):
    """-fdump-vtable-layouts -> probe index -> [[slot text per table]] (function entries only).

    Pure virtuals are `__cxa_pure_virtual` in the IR; their names come from this dump."""
    out = {}
    for sec in re.split(r"^Vtable for '", text, flags=re.M)[1:]:
        m = re.match(r'__bm_p_(\d+)\'', sec)
        if not m:
            continue
        tables = []
        for line in sec.splitlines()[1:]:
            if line.startswith(("VTable indices", "Construction vtable", "Thunks for")):
                break
            sm = VT_SLOT.match(line)
            if not sm:
                continue
            body = sm.group(1)
            if body.startswith('offset_to_top'):
                tables.append([])
            elif body.startswith(('vbase_offset', 'vcall_offset')) or body.endswith(' RTTI'):
                continue
            elif tables:
                tables[-1].append(body)
        out.setdefault(int(m.group(1)), tables)
    return out


def pure_name(body):
    """'int IFoo::Bar(const char *) const [pure]' -> '≈Bar(const char *) const' (spelling as written)."""
    try:
        owner, name, params, cv = vtlayout.split_owner_name(body)
    except Exception:
        return None
    return '≈' + f'{name}({params})' + (' const' if 'const' in cv.split() else '')


REC_HEAD = re.compile(r'^\s+0 \| (?:class|struct|union) (.+?)(?: \(empty\))?$')
REC_LINE = re.compile(r'^\s*(\d+)(?::(\d+)-(\d+))? \| (\s*)(.*)$')
REC_SIZE = re.compile(r'sizeof=(\d+), (?:dsize=\d+, )?align=(\d+)')
REC_NV = re.compile(r'nvsize=(\d+), nvalign=(\d+)')


def parse_records(text, want):
    out = {}
    blocks = text.split('*** Dumping AST Record Layout')
    for b in blocks[1:]:
        lines = b.strip('\n').splitlines()
        if not lines:
            continue
        m = REC_HEAD.match(lines[0])
        if not m:
            continue
        name = m.group(1)
        if name not in want or name in out:
            continue
        rec = {'bases': [], 'fields': []}
        for line in lines[1:]:
            if 'sizeof=' in line:
                s = REC_SIZE.search(line)
                rec['size'], rec['align'] = int(s.group(1)), int(s.group(2))
                continue
            if 'nvsize=' in line:
                s = REC_NV.search(line)
                rec['nvsize'] = int(s.group(1))
                break
            lm = REC_LINE.match(line)
            if not lm or len(lm.group(4)) != 2:
                continue
            off, body = int(lm.group(1)), lm.group(5)
            bm = re.match(r'^(?:class|struct|union) (.+?) \((primary base|base|virtual base)\)( \(empty\))?$', body)
            if bm:
                rec['bases'].append([bm.group(1), off, bm.group(2)])
            elif body.endswith('vtable pointer)'):
                rec['fields'].append([off, '(vptr)', ''])
            else:
                fm = re.match(r'^(.*?)\s*([A-Za-z_]\w*)$', body)
                f = [off, fm.group(1) if fm else body, fm.group(2) if fm else '']
                if lm.group(2):
                    f.append(f'{lm.group(2)}-{lm.group(3)}')
                rec['fields'].append(f)
        if 'size' in rec:
            out[name] = rec
    return out


def demangle_all(names):
    if not names:
        return {}
    names = sorted(set(names))
    out = subprocess.run(['c++filt'], input='\n'.join(names) + '\n', capture_output=True, text=True).stdout.splitlines()
    return dict(zip(names, out))


MISSING = re.compile(r"fatal error: '([^']+)' file not found")
HEADERS = {}    # tree -> {basename: [relative paths of headers]}


def header_index(tree):
    if tree not in HEADERS:
        idx = collections.defaultdict(list)
        for dp, dns, fns in os.walk(tree):
            rel = os.path.relpath(dp, tree)
            if rel.split(os.sep)[0] in SKIP_DIRS or any(x.startswith('.') for x in rel.split(os.sep) if x != '.'):
                dns[:] = []
                continue
            for f in fns:
                if f.endswith(('.h', '.inc')):
                    idx[f.lower()].append(os.path.normpath(os.path.join(rel, f)))
        HEADERS[tree] = idx
    return HEADERS[tree]


def missing_include_dir(tree, stderr, added=(), ctx_name=''):
    """A missing header that exists once in the tree (e.g. moved by a fork) -> -I for it.

    Among several copies, one in a directory already added for an earlier missing header wins."""
    m = MISSING.search(stderr)
    if not m:
        return None
    want = m.group(1).replace('\\', '/')
    hits = [p for p in header_index(tree).get(os.path.basename(want).lower(), []) if p.lower().endswith(want.lower())]
    hits = [p for p in hits if p.endswith(want)] or hits
    if len(hits) > 1:
        hits = [p for p in hits if f'-I{os.path.join(tree, p[:len(p) - len(want)].rstrip("/"))}' in added] or hits
    if len(hits) > 1:
        hits = [p for p in hits if ctx_name.lower() in p.lower().split('/')[:-1]] or hits
    if len(hits) != 1:
        return None
    return os.path.join(tree, hits[0][:len(hits[0]) - len(want)].rstrip('/'))


def run_group(job):
    """Compile one probe TU, dropping probes that fail; headers a fork moved get their directory added."""
    base, prelude, header, classes, workdir, tree, ctx_name = job
    live = list(classes)
    errors = {}
    extra = []
    for attempt in range(10):
        if not live:
            break
        lines = [f'#include "{h}"' for h in prelude] + [f'#include "{header}"']
        probe_line = {}
        for i, c in enumerate(live):
            probe_line[len(lines) + 1] = c
            lines.append(f'struct __bm_p_{i} : {c} {{ virtual void __bm_key(); }}; void __bm_p_{i}::__bm_key() {{}} '
                         f'int __bm_s_{i} = sizeof({c});')
        src = '\n'.join(lines) + '\n'
        key = hashlib.md5((' '.join(base) + src).encode()).hexdigest()
        path = os.path.join(workdir, key + '.cpp')
        open(path, 'w').write(src)
        r = subprocess.run(base + extra + ['-o', path[:-4] + '.ll', path], capture_output=True, text=True,
                           errors='replace')
        if r.returncode != 0:
            inc = missing_include_dir(tree, r.stderr, extra, ctx_name)
            if inc and f'-I{inc}' not in extra:
                extra.append(f'-I{inc}')
                continue
        if r.returncode == 0:
            ir = open(path[:-4] + '.ll', errors='replace').read()
            os.remove(path[:-4] + '.ll')
            os.remove(path)
            tables = parse_ir(ir)
            recs = parse_records(r.stdout, set(live))
            dump = parse_vtdump(r.stdout)
            res = {}
            for i, c in enumerate(live):
                res[c] = dict(recs.get(c, {}))
                res[c]['tables'] = tables.get(i, [])
                dt = dump.get(i, [])
                for ti, t in enumerate(res[c]['tables']):
                    for si, s in enumerate(t['slots']):
                        if s == '__cxa_pure_virtual' and ti < len(dt) and si < len(dt[ti]):
                            t['slots'][si] = pure_name(dt[ti][si]) or s
            return res, errors
        bad = set()
        diag = r.stderr.splitlines()
        for d in diag:
            m = re.match(re.escape(path) + r':(\d+):\d+: (error|note)', d)
            if m and int(m.group(1)) in probe_line:
                bad.add(probe_line[int(m.group(1))])
        first_err = next((d for d in diag if 'error:' in d), r.stderr[:300])
        if not bad:
            for c in live:
                errors[c] = first_err[-400:]
            return {}, errors
        for c in bad:
            errors[c] = next((d for d in diag if ': error:' in d and f':{[k for k, v in probe_line.items() if v == c][0]}:' in d),
                             first_err)[-400:]
        live = [c for c in live if c not in bad]
    return {}, errors


def probe_context(tree, name, want, decls, includers, workdir, jobs_n):
    """Probe the classes `want` of context `name` in `tree` -> (layouts, failures, declared count)."""
    ctx = CONTEXTS[name]
    inc, defines = context_settings(tree, name, ctx)
    base = compile_base(tree, inc, defines)
    client = name == 'client'
    prelude = [p for p in ctx.get('prelude', []) if any(os.path.exists(os.path.join(tree, i, p)) for i in inc)]
    found = {c: fs for c, fs in ((c, pick_files(c, ctx, decls, client)) for c in want) if fs}
    res, fail = {}, {}
    for rnd in range(4):
        groups = collections.defaultdict(list)
        for c, fs in found.items():
            if c in res:
                continue
            if rnd < 2:
                if rnd < len(fs):
                    groups[fs[rnd]].append(c)
            elif fs[0].endswith('.h'):
                # last resort: a real translation unit that includes the declaring header
                tu = includer_for(fs[0] if rnd == 2 else fs[-1], ctx, includers)
                if tu:
                    groups[tu].append(c)
        if not groups:
            continue
        jobs = [(base, prelude, h, cs, workdir, tree, name) for h, cs in sorted(groups.items())]
        with concurrent.futures.ThreadPoolExecutor(jobs_n) as ex:
            for (h, cs), (r, e) in zip(sorted(groups.items()), ex.map(run_group, jobs)):
                for c, v in r.items():
                    v['file'] = h
                    res[c] = v
                    fail.pop(c, None)
                for c, msg in e.items():
                    if c not in res:
                        fail[c] = {'file': h, 'error': msg}
    mangled = [s for v in res.values() for t in v.get('tables', []) for s in t['slots'] if s.startswith('_Z')]
    dem = demangle_all(mangled)
    for c, v in res.items():
        for t in v.get('tables', []):
            t['slots'] = [dem.get(s, s) for s in t['slots']]
    for c in want:
        if c not in found:
            fail[c] = {'error': 'no declaration found'}
    return res, fail, len(found)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tree', required=True, choices=sorted(paths.TREES))
    ap.add_argument('--context', nargs='*')
    ap.add_argument('-j', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    a = ap.parse_args()
    tree = paths.TREES[a.tree]
    os.makedirs(paths.SOURCE, exist_ok=True)
    workdir = os.path.join(paths.SOURCE, f'work-{a.tree}')
    os.makedirs(workdir, exist_ok=True)
    print(f'scanning {tree}', file=sys.stderr)
    decls, includers = scan_decls(tree)
    outp = os.path.join(paths.SOURCE, f'{a.tree}.json')
    result = json.load(open(outp)) if a.context and os.path.exists(outp) else {}
    failp = os.path.join(paths.SOURCE, f'{a.tree}.failures.json')
    failures = json.load(open(failp)) if a.context and os.path.exists(failp) else {}

    for name, ctx in CONTEXTS.items():
        if a.context and name not in a.context:
            continue
        want = retail_classes(ctx['modules'])
        res, fail, nfound = probe_context(tree, name, want, decls, includers, workdir, a.j)
        result[name] = res
        failures[name] = fail
        print(f'{a.tree:6} {name:20} {len(want):5} retail classes, {nfound:5} declared, {len(res):5} probed, '
              f'{sum(1 for f in fail.values() if f.get("file")):4} failed', file=sys.stderr)
        json.dump(result, open(outp, 'w'), indent=0, sort_keys=True)
        json.dump(failures, open(failp, 'w'), indent=0, sort_keys=True)


if __name__ == '__main__':
    main()

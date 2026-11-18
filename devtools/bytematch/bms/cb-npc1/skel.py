#!/usr/bin/env python3
"""Generate a compilable skeleton .cpp for a Crowbar server TU from retail data.

usage: skel.py TU_SUBSTR [CLASS ...] > out.cpp

Per class: DECLARE_CLASS from the retail typeinfo base, DECLARE_DATADESC/SERVERCLASS/CUSTOM_AI when
the TU has them, every virtual the class overrides in its retail vtable (return types looked up in
the tree's headers), datadesc members at their retail offsets with padding up to the factory sizeof,
and stub bodies that forward to the base class. The datatables lane's C++ for the file follows.
"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
import mf  # noqa: E402
import vt  # noqa: E402
from hier import Img, bases, RETAIL  # noqa: E402

FT = {'FIELD_FLOAT': 'float', 'FIELD_TIME': 'float', 'FIELD_INTEGER': 'int', 'FIELD_BOOLEAN': 'bool',
      'FIELD_EHANDLE': 'EHANDLE', 'FIELD_VECTOR': 'Vector', 'FIELD_POSITION_VECTOR': 'Vector',
      'FIELD_STRING': 'string_t', 'FIELD_SOUNDNAME': 'string_t', 'FIELD_MODELNAME': 'string_t',
      'FIELD_CHARACTER': 'char', 'FIELD_SHORT': 'short', 'FIELD_COLOR32': 'color32',
      'FIELD_CLASSPTR': 'CBaseEntity *', 'FIELD_MODELINDEX': 'int', 'FIELD_MATERIALINDEX': 'int',
      'FIELD_TICK': 'int', 'FIELD_VMATRIX': 'VMatrix', 'FIELD_MATRIX3X4_WORLDSPACE': 'matrix3x4_t',
      'FIELD_QUATERNION': 'Quaternion', 'FIELD_INTERVAL': 'interval_t', 'FIELD_VECTOR2D': 'Vector2D'}
FSZ = {'float': 4, 'int': 4, 'bool': 1, 'EHANDLE': 4, 'Vector': 12, 'string_t': 4, 'char': 1, 'short': 2,
       'color32': 4, 'CBaseEntity *': 4, 'VMatrix': 64, 'matrix3x4_t': 48, 'Quaternion': 16,
       'interval_t': 8, 'Vector2D': 8}
MACRO_METHODS = {'GetDataDescMap', 'GetServerClass', 'YouForgotToImplementOrDeclareServerClass',
                 'GetClassScheduleIdSpace', 'GetSchedulingErrorName', 'LoadedSchedules', 'GetBaseMap',
                 'SquadSlotName'}
_hdr_cache = None


def headers():
    global _hdr_cache
    if _hdr_cache is None:
        _hdr_cache = []
        for d in ('game/server', 'game/shared', 'game/server/hl2', 'game/shared/hl2', 'game/server/bms',
                  'game/shared/bms', 'game/server/NextBot', 'public'):
            p = os.path.join(TREE, d)
            for f in sorted(os.listdir(p)):
                if f.endswith('.h'):
                    _hdr_cache.append((os.path.join(d, f), open(os.path.join(p, f), errors='replace').read()))
    return _hdr_cache


def ret_type(name):
    rx = re.compile(r'virtual\s+((?:const\s+)?[\w:<>]+(?:\s*[\*&]+)?)\s*\b' + re.escape(name) + r'\s*\(')
    for _, txt in headers():
        m = rx.search(txt)
        if m:
            return re.sub(r'\s+', ' ', m.group(1)).strip()
    return 'void'


def class_header(cls):
    rx = re.compile(r'^(?:class\s+' + re.escape(cls) + r'\b[^;]*$|typedef\s.*\b' + re.escape(cls) + r'\s*;)', re.M)
    for path, txt in headers():
        if rx.search(txt):
            return os.path.basename(path)
    return None


def dem(names):
    return subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')


def split_args(argstr):
    out, depth, cur = [], 0, ''
    for ch in argstr:
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def main():
    tu = sys.argv[1]
    want = sys.argv[2:]
    d = mf.load()
    t = next(t for t in d['tus'] if tu in t['file'])
    dt = json.load(open(os.path.join(HERE, '..', 'datatables', 'json', 'server_srv.json')))
    dmaps = {m['cls']: m for m in dt['datamaps']}
    sizes = {f['cls']: f['size'] for f in dt['factories']}
    sclasses = {s['name'] for s in dt['serverclasses']}
    sctable = {s['name']: s['table'] for s in dt['serverclasses']}
    stables = {s['name']: s for s in dt['sendtables']}
    DPT = {'DPT_Int': 'int', 'DPT_Float': 'float', 'DPT_Vector': 'Vector'}
    declared = set()
    img = Img(RETAIL)
    vts = vt.load()
    funcs = [f['dem'] or '' for f in t['functions']]
    classes = want or []
    if not classes:
        for f in funcs:
            if '::' in f and '(' in f:
                c = f.split('(')[0].rsplit('::', 1)[0]
                if '<' not in c and '::' not in c and c not in classes and ('_ZTV%d%s' % (len(c), c)) in vts:
                    classes.append(c)
    base_of = {}
    base_ti = {}
    for c in classes:
        b = bases(img, img.sym.get('_ZTI%d%s' % (len(c), c)))
        base_of[c] = dem([b[0][0]])[0].replace('typeinfo for ', '') if b and b[0][0] else 'CBaseEntity'
        base_ti[c] = b[0][0] if b and b[0][0] else '_ZTI11CBaseEntity'
    # order: bases inside the TU first
    order = []
    def visit(c):
        if c in order:
            return
        if base_of.get(c) in classes:
            visit(base_of[c])
        order.append(c)
    for c in classes:
        visit(c)
    incs = []
    need = []
    for c in order:
        if base_of[c] not in classes:
            need += re.findall(r'\w+', base_of[c])
        for f in dmaps.get(c, {}).get('fields', []):
            if f['type'] == 'FIELD_EMBEDDED' and f.get('td'):
                need.append(f['td'])
    for n in need:
        h = class_header(n) if n not in classes else None
        if h and h not in incs:
            incs.append(h)
    out = ['//========= Copyright Valve Corporation, All rights reserved. ============//', '',
           '#include "cbase.h"']
    out += ['#include "%s"' % h for h in incs]
    out += ['', '// memdbgon must be the last include file in a .cpp file!!!', '#include "tier0/memdbgon.h"', '']
    bodies = []
    for c in order:
        b = base_of[c]
        ents = vts['_ZTV%d%s' % (len(c), c)]
        dd = dem(ents)
        own = []
        seen = set()
        bents = vts.get(base_ti[c].replace('_ZTI', '_ZTV', 1), [])
        nbase = next((i for i in range(2, len(bents)) if bents[i].startswith('0xffff') or bents[i].startswith('_ZTI')), len(bents))
        newv = set(x for i, x in enumerate(dd) if i >= nbase and i < len(ents) and x.startswith(c + '::'))
        for e, x in zip(ents, dd):
            if x.startswith(c + '::') and not x.startswith(c + '::~') and '(' in x and x not in seen:
                seen.add(x)
                own.append(x)
        hasdm = c in dmaps or any(f.startswith(c + '::GetDataDescMap') for f in funcs)
        hassc = c in sclasses
        hasai = any(f.startswith(c + '::LoadedSchedules') for f in funcs)
        out.append('class %s : public %s' % (c, b))
        out.append('{')
        out.append('public:')
        out.append('\tDECLARE_CLASS( %s, %s );' % (c, b))
        if hassc:
            out.append('\tDECLARE_SERVERCLASS();')
        if hasdm:
            out.append('\tDECLARE_DATADESC();')
        out.append('')
        for x in own:
            name = x[len(c) + 2:x.index('(')]
            if name in MACRO_METHODS:
                continue
            args = x[x.index('(') + 1:x.rindex(')')]
            const = ' const' if x.endswith(' const') else ''
            al = [] if args in ('', 'void') else split_args(args)
            al = ['trace_t *' if a == 'CGameTrace*' else a for a in al]
            rt = ret_type(name)
            params = ', '.join('%s a%d' % (a, i) for i, a in enumerate(al))
            out.append('\tvirtual %s %s( %s )%s;' % (rt, name, params, const) if params else
                       '\tvirtual %s %s()%s;' % (rt, name, const))
            call = 'BaseClass::%s( %s )' % (name, ', '.join('a%d' % i for i in range(len(al)))) if al else 'BaseClass::%s()' % name
            if x in newv:
                call = '0' if rt != 'void' else ''
                if rt not in ('void', 'int', 'float', 'bool', 'unsigned int') and not rt.endswith('*'):
                    call = '%s()' % rt
            bodies.append('%s %s::%s(%s)%s\n{\n\t%s%s;\n}\n' % (
                rt, c, name, (' ' + params + ' ') if params else '', const,
                'return ' if rt != 'void' else '', call))
        for f in dmaps.get(c, {}).get('fields', []):
            fn = (f.get('func') or {})
            sym = fn.get('sym') or ''
            nm = (fn.get('name') or '').split('::')[-1]
            if not nm or fn.get('virtual') or not sym.startswith('_ZN%d%s' % (len(c), c)):
                continue
            if f['type'] == 'FIELD_VOID' and 'FTYPEDESC_INPUT' in f.get('flag_names', []) or 'inputdata_t' in sym:
                out.append('\tvoid %s( inputdata_t &inputdata );' % nm)
                bodies.append('void %s::%s( inputdata_t &inputdata )\n{\n}\n' % (c, nm))
            elif 'FTYPEDESC_FUNCTIONTABLE' in f.get('flag_names', []):
                arg = 'CBaseEntity *pOther' if sym.endswith('P11CBaseEntity') else ''
                out.append('\tvoid %s( %s );' % (nm, arg) if arg else '\tvoid %s();' % nm)
                bodies.append('void %s::%s(%s)\n{\n}\n' % (c, nm, (' ' + arg + ' ') if arg else ''))
        if hasai:
            out.append('')
            out.append('\tDEFINE_CUSTOM_AI;')
        # members: datadesc fields plus send-table props, at retail offsets
        net = {}
        for pr in stables.get(sctable.get(c, ''), {}).get('props', []):
            if pr['type'] in DPT and pr['name'] != 'baseclass':
                net[pr['name']] = (pr['offset'] & 0xfffff, DPT[pr['type']] if not (pr['type'] == 'DPT_Int' and pr['bits'] == 1) else 'bool')
        mem = {}
        for f in dmaps.get(c, {}).get('fields', []):
            if not f['offset'] or f['name'].startswith(('Input', 'm_pfn')):
                continue
            nm = f['name'].split('[')[0]
            if '.' in nm:
                continue
            cnt = f.get('count', 1)
            if f['type'] in FT:
                typ = FT[f['type']]
                sz = FSZ.get(typ, 4) * cnt
            elif f['type'] == 'FIELD_EMBEDDED' and f.get('td') and class_header(f['td']):
                typ, sz, cnt = f['td'], f.get('size', 4), 1
            elif f['type'] == 'FIELD_CUSTOM' and 'FTYPEDESC_OUTPUT' in f.get('flag_names', []) and (f.get('ops') or {}).get('cls') == 'CEventsSaveDataOps':
                typ, sz, cnt = 'COutputEvent', 24, 1
            else:
                continue
            mem[f['offset']] = (typ, nm, cnt, sz)
        for nm, (off, typ) in net.items():
            if off in mem:
                mem[off] = ('NET:' + mem[off][0],) + mem[off][1:]
            elif off:
                mem[off] = ('NET:' + typ, nm, 1, FSZ.get(typ, 4))
        out.append('')
        out.append('private:')
        cur = None
        if mem:
            # DEFINE_CUSTOM_AI declares an empty m_ScheduleLoader member before this
            out.append('\tchar\tm_pad_lead[%d - sizeof( %s )%s];' % (min(mem), b, ' - 1' if hasai else ''))
            cur = min(mem)
        for off in sorted(mem):
            typ, nm, cnt, sz = mem[off]
            if cur is not None and off > cur:
                out.append('\tchar\tm_pad_%x[%d];' % (cur, off - cur))
            if cur is not None and off < cur:
                continue
            declared.add(nm)
            if typ.startswith('NET:'):
                out.append('\tCNetworkVar( %s, %s );\t// %#x' % (typ[4:], nm, off))
            else:
                out.append('\t%s\t%s%s;\t// %#x' % (typ, nm, '[%d]' % cnt if cnt > 1 else '', off))
            cur = off + sz
        if c in sizes:
            if cur is not None and cur < sizes[c]:
                out.append('\tchar\tm_pad_%x[%d];' % (cur, sizes[c] - cur))
            elif cur is None:
                out.append('\tchar\tm_pad[%d - sizeof( %s )%s];' % (sizes[c], b, ' - 1' if hasai else ''))
            out.append('\t// sizeof %d (%#x)' % (sizes[c], sizes[c]))
        out.append('};')
        out.append('')
    out += bodies
    cpp = os.path.join(HERE, '..', 'datatables', 'cpp', 'server_srv', os.path.basename(t['file']))
    if os.path.exists(cpp):
        txt = open(cpp).read()
        def keep(m):
            return m.group(0) if m.group(2) in declared else '//' + m.group(0)
        txt = re.sub(r'^(\t(?:DEFINE_[A-Z_]+|SendProp[A-Za-z0-9]+)\( *(?:SENDINFO(?:_[A-Z]+)?\( *)?([A-Za-z_][\w.]*).*)$',
                     lambda m: m.group(0) if m.group(2) in declared else '//' + m.group(0), txt, flags=re.M)
        cv = re.findall(r'^ConVar .*$', txt, flags=re.M)
        txt = re.sub(r'^ConVar .*\n\n?', '', txt, flags=re.M)
        k = out.index('#include "tier0/memdbgon.h"') + 1
        out[k:k] = [''] + cv
        out.append(txt)
    for c in order:
        if any(f.startswith(c + '::LoadedSchedules') for f in funcs):
            out.append('AI_BEGIN_CUSTOM_NPC( %s, %s )\nAI_END_CUSTOM_NPC()\n' % ('npc_' + c.lower(), c))
    print('\n'.join(out))


if __name__ == '__main__':
    main()

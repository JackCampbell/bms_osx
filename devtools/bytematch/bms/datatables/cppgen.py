#!/usr/bin/env python3
"""Generate Valve-macro C++ fragments from the per-module JSON.

One file per translation unit (source file name from the _GLOBAL__sub_I_<file>
initializer where known, else init_<index>), items in retail construction order.
Props use the exact builder and arguments recorded at static init; trailing
arguments equal to the builder's default are dropped. Comments carry offsets
and anything the macro form cannot express.

usage: cppgen.py <json-dir> <out-dir>
"""
import os
import re
import sys
import json
import shutil
import struct
import collections

MODULES = ['server_srv', 'client', 'engine', 'engine_srv']
HIGH_DEFAULT = -121121.121


def u(x):
    return int(x, 16) if isinstance(x, str) else x


def f32(v):
    return struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0]


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def fmt_float(x):
    if abs(x - HIGH_DEFAULT) < 0.01:
        return 'HIGH_DEFAULT'
    s = ('%.6g' % x)
    if 'e' not in s and '.' not in s and 'inf' not in s and 'nan' not in s:
        s += '.0'
    return s + 'f'


def cstr(s):
    return json.dumps(s if s is not None else '')


def fn_name(f, member=False):
    if not f:
        return 'NULL'
    n = f.get('name')
    if n:
        if member and '::' in n:
            n = n.rsplit('::', 1)[1]
        return n
    if f.get('guess'):
        return '%s /*guess*/' % f['guess']
    if f.get('virtual'):
        return '/*virtual +0x%x*/ NULL' % f['vtable_offset']
    return 'sub_%s' % f['addr'][2:] if f.get('addr', '').startswith('0x') else 'NULL'


def flags_expr(names, prefix):
    if not names:
        return '0'
    return '|'.join(names)


def trim(args, defaults):
    """Drop trailing arguments equal to their defaults. defaults aligns with the tail of args."""
    out = list(args)
    off = len(args) - len(defaults)
    while out and len(out) > off and out[-1] == defaults[len(out) - 1 - off]:
        out.pop()
    return out


VEC_ELEM = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)\[(\d+)\]$')


def info(macro, name, kind='SEND'):
    """SENDINFO-style first arguments for a recorded prop name."""
    if name and re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', name):
        return '%s( %s )' % (macro, name)
    m = VEC_ELEM.match(name or '')
    if m and macro in ('SENDINFO', 'RECVINFO'):
        return '%s_VECTORELEM( %s, %s )' % (macro, m.group(1), m.group(2))
    return '%s_NAME( /*member?*/, %s )' % (macro, name)


# ------------------------------------------------------------------ send props
SEND_DEFAULTS = {
    # builder: (argument names after (name, offset, size), defaults for the trailing ones)
    'SendPropInt': (['bits', 'flags', 'proxy', 'priority'], [-1, 0, None, 128]),
    'SendPropFloat': (['bits', 'flags', 'low', 'high', 'proxy', 'priority'],
                      [32, 0, 0.0, HIGH_DEFAULT, 'SendProxy_FloatToFloat', 128]),
    'SendPropVector': (['bits', 'flags', 'low', 'high', 'proxy', 'priority'],
                       [32, ['SPROP_NOSCALE'], 0.0, HIGH_DEFAULT, 'SendProxy_VectorToVector', 128]),
    'SendPropVectorXY': (['bits', 'flags', 'low', 'high', 'proxy', 'priority'],
                         [32, ['SPROP_NOSCALE'], 0.0, HIGH_DEFAULT, 'SendProxy_VectorXYToVectorXY', 128]),
    'SendPropAngle': (['bits', 'flags', 'proxy', 'priority'], [32, 0, 'SendProxy_AngleToFloat', 128]),
    'SendPropQAngles': (['bits', 'flags', 'proxy', 'priority'], [32, 0, 'SendProxy_QAngles', 128]),
    'SendPropEHandle': (['flags', 'proxy'], [0, 'SendProxy_EHandleToInt']),
    'SendPropString': (['flags', 'proxy'], [0, 'SendProxy_StringToString']),
    'SendPropIntWithMinusOneFlag': (['bits', 'proxy'], [None, 'SendProxy_IntAddOne']),
}
SPROP_BITS = {1 << i: n for i, n in enumerate(
    ['SPROP_UNSIGNED', 'SPROP_COORD', 'SPROP_NOSCALE', 'SPROP_ROUNDDOWN', 'SPROP_ROUNDUP', 'SPROP_NORMAL',
     'SPROP_EXCLUDE', 'SPROP_XYZE', 'SPROP_INSIDEARRAY', 'SPROP_PROXY_ALWAYS_YES', 'SPROP_CHANGES_OFTEN',
     'SPROP_IS_A_VECTOR_ELEM', 'SPROP_COLLAPSIBLE', 'SPROP_COORD_MP', 'SPROP_COORD_MP_LOWPRECISION',
     'SPROP_COORD_MP_INTEGRAL', 'SPROP_ENCODED_AGAINST_TICKCOUNT'])}


def sprop_flags(v):
    names = [n for b, n in SPROP_BITS.items() if v & b]
    rest = v & ~sum(SPROP_BITS)
    if rest:
        names.append('0x%x' % rest)
    return '|'.join(names) if names else '0'


class FuncNames:
    """Address -> name for proxies referenced by raw builder arguments."""

    def __init__(self, mod):
        self.by_addr = {}
        base = int(mod.get('base', '0x10000000'), 16)
        self.base = base

        def walk(o):
            if isinstance(o, dict):
                if 'addr' in o and isinstance(o.get('addr'), str) and o['addr'].startswith('0x') and \
                        (o.get('name') or o.get('guess')):
                    self.by_addr.setdefault(int(o['addr'], 16) + base, o)
                for v in o.values():
                    walk(v)
            elif isinstance(o, list):
                for v in o:
                    walk(v)
        walk(mod.get('sendtables', []))
        walk(mod.get('recvtables', []))

    def name(self, absaddr):
        if not absaddr:
            return None
        f = self.by_addr.get(absaddr)
        if f:
            return fn_name(f)
        return 'sub_%x' % (absaddr - self.base)


def element_from_state(p, side, arrname):
    """Reconstruct an array element builder call from its final SendProp/RecvProp state."""
    t = p.get('type')
    pre = 'Send' if side == 'send' else 'Recv'
    inf = ('SENDINFO_ARRAY( %s )' if side == 'send' else 'RECVINFO_ARRAY( %s )') % arrname
    proxy = fn_name(p.get('proxy')) if p.get('proxy') else None
    if side == 'send':
        if t == 'DPT_Int':
            if proxy and 'EHandle' in proxy:
                return 'SendPropEHandle( %s )' % inf
            return 'SendPropInt( %s, %d, %s )' % (inf, p['bits'], sprop_flags(p['flags'] & ~0x100))
        if t in ('DPT_Float', 'DPT_Vector', 'DPT_VectorXY'):
            b = {'DPT_Float': 'SendPropFloat', 'DPT_Vector': 'SendPropVector', 'DPT_VectorXY': 'SendPropVectorXY'}[t]
            return '%s( %s, %d, %s, %s, %s )' % (b, inf, p['bits'], sprop_flags(p['flags'] & ~0x100),
                                                fmt_float(p['low']), fmt_float(p['high']))
        if t == 'DPT_String':
            return 'SendPropString( %s )' % inf
    else:
        if t == 'DPT_Int':
            if proxy and 'EHandle' in proxy:
                return 'RecvPropEHandle( %s )' % inf
            return 'RecvPropInt( %s )' % inf
        if t in ('DPT_Float', 'DPT_Vector', 'DPT_VectorXY'):
            return '%s( %s )' % ({'DPT_Float': 'RecvPropFloat', 'DPT_Vector': 'RecvPropVector',
                                  'DPT_VectorXY': 'RecvPropVectorXY'}[t], inf)
        if t == 'DPT_String':
            return 'RecvPropString( %s )' % inf
    return '/* %sProp element %s */' % (pre, t)


def emit_sendprop(p, names, prev_line):
    """Return (line, consumes_previous)."""
    b = (p.get('builder') or {}).get('func') or {}
    bn = b.get('name') or ''
    raw = [u(a) for a in (p.get('builder') or {}).get('args', [])]
    nm = p['name']
    cmt = '+0x%x' % p['offset'] if p.get('offset') else ''
    if p.get('netvar_flags'):
        cmt += ' netvar_flags=%d' % p['netvar_flags']
    if bn in SEND_DEFAULTS:
        keys, defaults = SEND_DEFAULTS[bn]
        vals = raw[3:3 + len(keys)]
        out = []
        for k, v in zip(keys, vals):
            if k == 'bits':
                out.append(s32(v))
            elif k == 'flags':
                out.append(sprop_flags(v))
            elif k in ('low', 'high'):
                out.append(fmt_float(f32(v)))
            elif k == 'proxy':
                out.append(names.name(v) if v else None)
            else:
                out.append(v)
        dflt = [sprop_flags(sum(k for k, n in SPROP_BITS.items() if n in d)) if isinstance(d, list) else
                fmt_float(d) if isinstance(d, float) else d for d in defaults]
        dflt = ['0' if (k == 'flags' and d == 0) else d for k, d in zip(keys, dflt)]
        out = trim(out, dflt)
        out = ['NULL' if v is None else str(v) for v in out]
        line = '%s( %s%s )' % (bn, info('SENDINFO', nm), ''.join(', ' + v for v in out))
    elif bn in ('SendPropBool', 'SendPropTime', 'SendPropStringT', 'SendPropPredictableId'):
        line = '%s( %s )' % (bn, info('SENDINFO', nm))
    elif bn == 'SendPropDataTable':
        if nm == 'baseclass':
            return None, False
        tab, proxy, prio = raw[2], raw[3], raw[4] & 0xff
        args = ['&REFERENCE_SEND_TABLE( %s )' % p.get('table')]
        pn = names.name(proxy)
        if pn != 'SendProxy_DataTableToDataTable' or prio != 128:
            args.append(pn)
        if prio != 128:
            args.append(str(prio))
        first = info('SENDINFO_DT', nm) if p['offset'] else '%s, 0' % cstr(nm)
        line = 'SendPropDataTable( %s, %s )' % (first, ', '.join(args))
    elif bn == 'SendPropExclude':
        line = 'SendPropExclude( %s, %s )' % (cstr(p.get('exclude_dt')), cstr(nm))
    elif bn == 'SendPropArray3':
        el = element_from_state(p.get('inline_table', {}).get('props', [p.get('array_prop', {})])[0]
                                if p.get('inline_table') else p.get('array_prop', {}), 'send', nm)
        line = 'SendPropArray3( SENDINFO_ARRAY3( %s ), %s )' % (nm, el)
        cmt += ' elements=%d' % raw[3]
    elif bn == 'InternalSendPropArray':
        if prev_line:
            return 'SendPropArray( %s, %s )' % (prev_line[0], nm), True
        line = 'InternalSendPropArray( %d, %d, %s )' % (raw[0], raw[1], cstr(nm))
    elif bn == 'SendPropUtlVector':
        el = element_from_state(p.get('array_prop', {}), 'send', nm)
        line = 'SendPropUtlVector( SENDINFO_UTLVECTOR( %s ), %d, %s )' % (nm, s32(raw[2]), el)
    else:
        line = '/* %s */ %s' % (bn or 'unknown builder', json.dumps({k: p[k] for k in ('name', 'type', 'bits',
                                                                                        'flags', 'offset')}))
    return (line, cmt), False


# ------------------------------------------------------------------ recv props
RECV_DEFAULTS = {
    'RecvPropInt': (['flags', 'proxy'], [0, None]),
    'RecvPropFloat': (['flags', 'proxy'], [0, 'RecvProxy_FloatToFloat']),
    'RecvPropVector': (['flags', 'proxy'], [0, 'RecvProxy_VectorToVector']),
    'RecvPropVectorXY': (['flags', 'proxy'], [0, 'RecvProxy_VectorXYToVectorXY']),
}


def emit_recvprop(p, names, prev_line):
    b = (p.get('builder') or {}).get('func') or {}
    bn = b.get('name') or ''
    raw = [u(a) for a in (p.get('builder') or {}).get('args', [])]
    nm = p['name']
    cmt = '+0x%x' % p['offset'] if p.get('offset') else ''
    if bn in RECV_DEFAULTS:
        keys, defaults = RECV_DEFAULTS[bn]
        out = [sprop_flags(raw[3]), names.name(raw[4]) if raw[4] else None]
        out = trim(out, ['0', defaults[1]])
        out = ['NULL' if v is None else v for v in out]
        line = '%s( %s%s )' % (bn, info('RECVINFO', nm), ''.join(', ' + v for v in out))
    elif bn == 'RecvPropString':
        out = trim([sprop_flags(raw[3]), names.name(raw[4])], ['0', 'RecvProxy_StringToString'])
        line = 'RecvPropString( RECVINFO_STRING( %s )%s )' % (nm, ''.join(', ' + v for v in out))
    elif bn in ('RecvPropEHandle', 'RecvPropIntWithMinusOneFlag'):
        d = 'RecvProxy_IntToEHandle' if bn == 'RecvPropEHandle' else 'RecvProxy_IntSubOne'
        out = trim([names.name(raw[3])], [d])
        line = '%s( %s%s )' % (bn, info('RECVINFO', nm), ''.join(', ' + v for v in out))
    elif bn in ('RecvPropBool', 'RecvPropTime', 'RecvPropPredictableId'):
        line = '%s( %s )' % (bn, info('RECVINFO', nm))
    elif bn == 'RecvPropDataTable':
        if nm == 'baseclass':
            return None, False
        args = ['&REFERENCE_RECV_TABLE( %s )' % p.get('table')]
        pn = names.name(raw[4])
        if pn != 'DataTableRecvProxy_StaticDataTable':
            args.append(pn)
        if p['offset'] or raw[2]:
            first = info('RECVINFO_DT', nm) if not raw[2] else '%s, %s, %s' % (cstr(nm), 'offsetof(?)',
                                                                                 sprop_flags(raw[2]))
        else:
            first = '%s, 0, 0' % cstr(nm)
        line = 'RecvPropDataTable( %s, %s )' % (first, ', '.join(args))
    elif bn == 'RecvPropArray3':
        it = p.get('inline_table')
        el = element_from_state(it['props'][0] if it and it['props'] else {}, 'recv', nm)
        line = 'RecvPropArray3( RECVINFO_ARRAY( %s ), %s )' % (nm, el)
        cmt += ' elements=%d' % raw[3]
    elif bn == 'InternalRecvPropArray':
        if prev_line:
            return 'RecvPropArray( %s, %s )' % (prev_line[0], nm), True
        line = 'InternalRecvPropArray( %d, %d, %s )' % (raw[0], raw[1], cstr(nm))
    elif bn == 'RecvPropUtlVector':
        el = element_from_state(p.get('array_prop', {}), 'recv', nm)
        line = 'RecvPropUtlVector( RECVINFO_UTLVECTOR( %s ), %d, %s )' % (nm, s32(raw[2]), el)
    else:
        line = '/* %s */ %s' % (bn or 'unknown builder', json.dumps({k: p.get(k) for k in ('name', 'type', 'flags',
                                                                                            'offset')}))
    return (line, cmt.strip()), False


def emit_table(t, cls, side, server_class, names):
    props = t['props']
    has_base = bool(props) and props[0]['name'] == 'baseclass' and props[0]['type'] == 'DPT_DataTable'
    c = cls or 'CUnknown /*class?*/'
    out = []
    if side == 'send':
        if server_class:
            out.append('IMPLEMENT_SERVERCLASS_ST%s( %s, %s )' % ('' if has_base else '_NOBASE', c, t['name']))
        else:
            out.append('BEGIN_SEND_TABLE%s( %s, %s )' % ('' if has_base else '_NOBASE', c, t['name']))
    else:
        if server_class:
            out.append('IMPLEMENT_CLIENTCLASS_DT%s( %s, %s, %s )' % ('' if has_base else '_NOBASE', c, t['name'],
                                                                     server_class))
        else:
            out.append('BEGIN_RECV_TABLE%s( %s, %s )' % ('' if has_base else '_NOBASE', c, t['name']))
    lines = []
    emit = emit_sendprop if side == 'send' else emit_recvprop
    for p in props:
        r, consume = emit(p, names, lines[-1] if lines else None)
        if r is None:
            continue
        if consume:
            lines[-1] = (r, lines[-1][1])
        else:
            lines.append(r)
    for line, cmt in lines:
        out.append('\t%s,%s' % (line, ('\t// ' + cmt) if cmt else ''))
    out.append('END_%s_TABLE()' % ('SEND' if side == 'send' else 'RECV'))
    return out


# ------------------------------------------------------------------ datamaps
def ops_macro(f):
    ops = f.get('ops') or {}
    cls = ops.get('cls') or ''
    m = re.match(r'CUtlVectorDataOps<.*,\s*\(fieldtype_t\)(\d+)>$', cls) or re.match(r'CUtlVectorDataOps<.*,\s*(\d+)>$', cls)
    if m:
        ft = int(m.group(1))
        names = __import__('extract').FIELD_TYPES
        return 'DEFINE_UTLVECTOR( %s, %s )' % (f['name'], names[ft] if ft < len(names) else ft)
    if 'SoundPatch' in cls:
        return 'DEFINE_SOUNDPATCH( %s )' % f['name']
    if 'PhysObj' in cls or 'Physics' in cls and 'SaveRestore' in cls:
        return 'DEFINE_PHYSPTR( %s )' % f['name']
    ref = ops.get('name_dm') or cls or ops.get('addr')
    if f['flags'] & 0x4:
        return 'DEFINE_CUSTOM_KEYFIELD( %s, %s, %s )' % (f['name'], ref, cstr(f.get('external')))
    return 'DEFINE_CUSTOM_FIELD( %s, %s )' % (f['name'], ref)


def emit_field(f, cls, pred):
    flags, t, n = f['flags'], f['type'], f['name']
    names = [x for x in f['flag_names']]
    cmt = '+0x%x' % f['offset'] if f['offset'] else ''
    if flags & 0x20:
        fn = f.get('func')
        fname = fn_name(fn, member=True) if fn and fn.get('name') else (n[len(cls):] if n.startswith(cls) else n)
        return 'DEFINE_FUNCTION( %s )' % fname, ''
    if pred:
        if t == 'FIELD_EMBEDDED':
            ptr = '_PTR' if flags & 0x40 else ''
            return 'DEFINE_PRED_TYPEDESCRIPTION%s( %s, %s )' % (ptr, n, f.get('td')), cmt
        if flags == 0x2 and 'tolerance' not in f:
            if f['count'] > 1:
                return 'DEFINE_ARRAY( %s, %s, %d )' % (n, t, f['count']), cmt
            return 'DEFINE_FIELD( %s, %s )' % (n, t), cmt
        fl = flags_expr(names, 'FTYPEDESC')
        if f['count'] > 1:
            if 'tolerance' in f:
                return 'DEFINE_PRED_ARRAY_TOL( %s, %s, %d, %s, %s )' % (n, t, f['count'], fl,
                                                                        fmt_float(f['tolerance'])), cmt
            return 'DEFINE_PRED_ARRAY( %s, %s, %d, %s )' % (n, t, f['count'], fl), cmt
        if 'tolerance' in f:
            return 'DEFINE_PRED_FIELD_TOL( %s, %s, %s, %s )' % (n, t, fl, fmt_float(f['tolerance'])), cmt
        return 'DEFINE_PRED_FIELD( %s, %s, %s )' % (n, t, fl), cmt
    if flags & 0x8 and f.get('func'):
        return 'DEFINE_INPUTFUNC( %s, %s, %s )' % (t, cstr(f.get('external')), fn_name(f['func'], member=True)), ''
    if flags & 0x10:
        return 'DEFINE_OUTPUT( %s, %s )' % (n, cstr(f.get('external'))), cmt
    if flags & 0x8:
        return 'DEFINE_INPUT( %s, %s, %s )' % (n, t, cstr(f.get('external'))), cmt
    if t == 'FIELD_EMBEDDED':
        if flags & 0x40:
            return 'DEFINE_EMBEDDED_PTR( %s )' % n, cmt + ' td=%s' % f.get('td')
        if f['count'] > 1:
            return 'DEFINE_EMBEDDED_ARRAY( %s, %d )' % (n, f['count']), cmt + ' td=%s' % f.get('td')
        return 'DEFINE_EMBEDDED( %s )' % n, cmt + ' td=%s' % f.get('td')
    if t == 'FIELD_CUSTOM':
        return ops_macro(f), cmt
    extra = [x for x in names if x not in ('FTYPEDESC_SAVE', 'FTYPEDESC_KEY', 'FTYPEDESC_GLOBAL')]
    glob = 'GLOBAL_' if flags & 0x1 else ''
    if flags & 0x4:
        if f['count'] > 1:
            line = 'DEFINE_KEYFIELD_ARRAY( %s, %s, %d, %s )' % (n, t, f['count'], cstr(f.get('external')))
        elif flags & 0x2:
            line = 'DEFINE_%sKEYFIELD( %s, %s, %s )' % (glob, n, t, cstr(f.get('external')))
        else:
            line = 'DEFINE_KEYFIELD_NOT_SAVED( %s, %s, %s )' % (n, t, cstr(f.get('external')))
    elif f['count'] > 1:
        line = 'DEFINE_%sARRAY( %s, %s, %d )' % ('GLOBAL_' if glob else '', n, t, f['count'])
    elif flags & 0x2 or flags == 0:
        line = 'DEFINE_%sFIELD( %s, %s )' % (glob, n, t)
    else:
        line = '_FIELD( %s, %s, %d, %s, %s, 0 )' % (n, t, f['count'], flags_expr(names, ''), cstr(f.get('external')))
    if extra:
        cmt += ' flags=%s' % '|'.join(extra)
    return line, cmt.strip()


def emit_datamap(m, polymorphic):
    pred = m.get('kind') == 'pred'
    cls = m['cls']
    if pred:
        head = 'BEGIN_PREDICTION_DATA%s( %s )' % ('' if m.get('base') else '_NO_BASE', cls)
        tail = 'END_PREDICTION_DATA()'
    else:
        if m.get('base'):
            head = 'BEGIN_DATADESC( %s )' % cls
        elif cls in polymorphic:
            head = 'BEGIN_DATADESC_NO_BASE( %s )' % cls
        else:
            head = 'BEGIN_SIMPLE_DATADESC( %s )' % cls
        tail = 'END_DATADESC()'
    out = [head + ('\t// base %s' % m['base'] if m.get('base') else '')]
    for f in m['fields']:
        line, cmt = emit_field(f, cls, pred)
        out.append('\t%s,%s' % (line, ('\t// ' + cmt) if cmt else ''))
    out.append(tail)
    return out


# ------------------------------------------------------------------ convars
FCVAR_ORDER = None


def emit_convar(c):
    if c.get('lazy_static'):
        return ['// function-local static %s (constructed on first call; values not extracted)'
                % (c.get('var_dm') or c.get('var_sym'))]
    flags = '|'.join(n for n in c['flag_names']) or '0'
    var = c.get('var_dm') or ''
    var = var.rsplit('::', 1)[-1] if var else re.sub(r'\W', '_', c['name'])
    if c['kind'] == 'ConVar':
        args = [cstr(c['name']), cstr(c.get('default')), flags, cstr(c.get('help'))]
        cb = c.get('callbacks') or []
        comp = c.get('has_comp_min') or c.get('has_comp_max')
        if c.get('has_min') or c.get('has_max') or comp:
            args += ['true' if c['has_min'] else 'false', fmt_float(c['min']),
                     'true' if c['has_max'] else 'false', fmt_float(c['max'])]
        if comp:
            args += ['true' if c['has_comp_min'] else 'false', fmt_float(c['comp_min']),
                     'true' if c['has_comp_max'] else 'false', fmt_float(c['comp_max'])]
        if cb:
            args.append(fn_name(cb[0]))
        while args[-1] == '""' and len(args) == 4 and not cb:
            args.pop()
            break
        line = '%sConVar %s( %s );' % ('' if c.get('cls') == 'ConVar' else '/* %s */ ' % c.get('cls'), var,
                                        ', '.join(args))
        notes = []
        if len(cb) > 1:
            notes.append('more callbacks: ' + ', '.join(fn_name(x) for x in cb[1:]))
        if c.get('competitive_restrictions'):
            notes.append('competitive restrictions')
        if c.get('parent'):
            notes.append('parent ' + c['parent'])
        return [line + (('\t// ' + '; '.join(notes)) if notes else '')]
    if c['kind'] == 'ConCommand':
        cb = c.get('callback')
        cbn = fn_name(cb)
        if var.endswith('_command') and cbn in (var[:-8], var[:-8].lstrip('_')) and not c.get('completion'):
            if flags == '0':
                return ['CON_COMMAND( %s, %s );' % (c['name'], cstr(c.get('help')))]
            return ['CON_COMMAND_F( %s, %s, %s );' % (c['name'], cstr(c.get('help')), flags)]
        args = [cstr(c['name']), cbn, cstr(c.get('help')), flags]
        if c.get('completion'):
            args.append(fn_name(c['completion']))
        return ['%sConCommand %s( %s );' % ('' if c.get('cls') == 'ConCommand' else '/* %s */ ' % c.get('cls'), var,
                                             ', '.join(args))]
    return ['// %s %s' % (c.get('cls'), c['name'])]


# ------------------------------------------------------------------ classes of tables
def table_classes(mod, side):
    tables = {t['name']: t for t in mod['sendtables' if side == 'send' else 'recvtables']}
    maps = collections.defaultdict(list)
    for m in mod['datamaps']:
        maps[m['cls']].append(m)
    base_of = {}
    for m in mod['datamaps']:
        if m.get('base'):
            base_of.setdefault(m['cls'], m['base'])
    roots, server_class = {}, {}
    if side == 'send':
        for s in mod['serverclasses']:
            m = re.match(r'g_(.+)_ClassReg$', s.get('var_dm') or s.get('name_dm') or '')
            roots[s['table']] = m.group(1) if m else s['name']
            server_class[s['table']] = s['name']
    else:
        for c in mod['clientclasses']:
            if c.get('cls'):
                roots[c['table']] = c['cls']
            server_class[c['table']] = c['name']

    def member_class(cls, name):
        seen = set()
        while cls and cls not in seen:
            seen.add(cls)
            for m in maps.get(cls, []):
                for f in m['fields']:
                    if f['name'] == name and f['type'] == 'FIELD_EMBEDDED' and f.get('td'):
                        return f['td']
            cls = base_of.get(cls)
        return None
    cls_of = dict(roots)
    todo = list(roots.items())
    while todo:
        tn, cls = todo.pop()
        t = tables.get(tn)
        if not t:
            continue
        for p in t['props']:
            if p['type'] != 'DPT_DataTable' or not p.get('table') or p['table'] in cls_of:
                continue
            if p['name'] == 'baseclass':
                c = base_of.get(cls)
            elif p['offset'] == 0:
                c = cls
            else:
                c = member_class(cls, p['name'])
            if c:
                cls_of[p['table']] = c
                todo.append((p['table'], c))
    return cls_of, server_class


# ------------------------------------------------------------------ grouping
def group_key(tu):
    if not tu:
        return '_unattributed'
    if tu.get('file'):
        return re.sub(r'[^A-Za-z0-9_.+-]', '_', tu['file'])
    return 'init_%04d' % tu['init']


def generate(mod, outdir):
    names = FuncNames(mod)
    polymorphic = set(mod.get('rtti_classes') or [])
    items = collections.defaultdict(list)
    for side, key in (('send', 'sendtables'), ('recv', 'recvtables')):
        cls_of, sc = table_classes(mod, side)
        for t in mod.get(key, []):
            lines = emit_table(t, cls_of.get(t['name']), side, sc.get(t['name']), names)
            items[group_key(t.get('tu'))].append(((t.get('tu') or {}).get('seq', 1 << 30), lines, t['name']))
    for m in mod['datamaps']:
        items[group_key(m.get('tu'))].append(((m.get('tu') or {}).get('seq', 1 << 30), emit_datamap(m, polymorphic),
                                              m['cls']))
    for f in mod['factories']:
        sz = ('\t// sizeof %d' % f['size']) if f.get('size') else ''
        items[group_key(f.get('tu'))].append(((f.get('tu') or {}).get('seq', 1 << 30),
                                              ['LINK_ENTITY_TO_CLASS( %s, %s );%s' % (f['classname'], f.get('cls'), sz)],
                                              f.get('cls')))
    for c in mod['convars']:
        items[group_key(c.get('tu'))].append(((c.get('tu') or {}).get('seq', 1 << 30), emit_convar(c), c.get('name')))
    if os.path.isdir(outdir):
        shutil.rmtree(outdir)
    os.makedirs(outdir)
    index = []
    for g, its in sorted(items.items()):
        its.sort(key=lambda x: x[0])
        fname = g if g.endswith(('.cpp', '.cc', '.c')) else g + '.cpp'
        if g.startswith('init_'):
            first = next((n for _, l, n in its if n and re.fullmatch(r'[A-Za-z_]\w*', n)), None)
            if first:
                fname = '%s_%s.cpp' % (g, first)
        with open(os.path.join(outdir, fname), 'w') as f:
            f.write('// Generated by devtools/bytematch/bms/datatables/cppgen.py from %s.\n' % mod['module'])
            f.write('// Items are in retail construction order.\n')
            if not mod.get('has_symtab'):
                f.write('// Stripped module: RecvProp builders are named from the server builder of the same prop,\n'
                        '// proxies from builder default arguments or the SDK 2013 MP client tables; /*guess*/ marks\n'
                        '// names inferred from the server proxy only; sub_<addr> is an unnamed function.\n')
            for _, lines, _ in its:
                f.write('\n' + '\n'.join(lines) + '\n')
        index.append((fname, len(its)))
    return index


def main():
    src, dst = sys.argv[1], sys.argv[2]
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    for m in MODULES:
        mod = json.load(open(os.path.join(src, m + '.json')))
        idx = generate(mod, os.path.join(dst, m))
        print('%s: %d files, %d items' % (m, len(idx), sum(n for _, n in idx)))


if __name__ == '__main__':
    main()

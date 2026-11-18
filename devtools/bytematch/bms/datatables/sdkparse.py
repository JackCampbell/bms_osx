"""Parse Valve datamap / network table / ConVar macros out of a source tree.

Good enough for set comparisons: it follows #ifdef CLIENT_DLL / GAME_DLL so that
shared files yield separate server and client entries, and treats every other
preprocessor condition as true.
"""
import os
import re
import collections

BLOCKS = [
    # (regex for the opening macro, kind, side or None for 'from file/ifdef', end macro)
    (r'BEGIN_DATADESC(?:_NO_BASE)?', 'datadesc', None, 'END_DATADESC'),
    (r'BEGIN_SIMPLE_DATADESC_?', 'datadesc', None, 'END_DATADESC'),
    (r'BEGIN_PREDICTION_DATA(?:_NO_BASE)?', 'pred', 'client', 'END_PREDICTION_DATA'),
    (r'IMPLEMENT_SERVERCLASS_ST(?:_NOBASE)?', 'send', 'server', 'END_SEND_TABLE'),
    (r'BEGIN_SEND_TABLE(?:_NOBASE)?', 'send', 'server', 'END_SEND_TABLE'),
    (r'IMPLEMENT_CLIENTCLASS_DT(?:_NOBASE)?', 'recv', 'client', 'END_RECV_TABLE'),
    (r'BEGIN_RECV_TABLE(?:_NOBASE)?', 'recv', 'client', 'END_RECV_TABLE'),
    (r'BEGIN_NETWORK_TABLE(?:_NOBASE)?', 'net', None, 'END_NETWORK_TABLE'),
]
OPEN = re.compile(r'^\s*(%s)\s*\(([^)]*)\)' % '|'.join(b[0] for b in BLOCKS))
INFO = re.compile(r'^(SENDINFO|RECVINFO)(\w*)\s*\((.*)\)$', re.S)
PROXY = re.compile(r'\b((?:Send|Recv)Proxy_\w+|DataTableRecvProxy_\w+|SendProxy\w+)\b')


def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)


def split_args(s):
    out, depth, cur = [], 0, ''
    for c in s:
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
    if cur.strip():
        out.append(cur.strip())
    return out


def side_lines(text, default):
    """Yield (line, side) where side is 'server', 'client' or None (both)."""
    stack = []
    for line in text.split('\n'):
        s = line.strip()
        m = re.match(r'#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)', s)
        if m:
            d, cond = m.group(1), m.group(2)
            cl = 'CLIENT_DLL' in cond
            gm = 'GAME_DLL' in cond
            if d in ('ifdef', 'if'):
                neg = '!' in cond
                stack.append('client' if (cl and not neg) or (gm and neg) else
                             'server' if (gm and not neg) or (cl and neg) else None)
            elif d == 'ifndef':
                stack.append('server' if cl else 'client' if gm else None)
            elif d == 'elif':
                if stack:
                    stack[-1] = None
            elif d == 'else':
                if stack and stack[-1]:
                    stack[-1] = 'server' if stack[-1] == 'client' else 'client'
            elif d == 'endif':
                if stack:
                    stack.pop()
            continue
        side = default
        for st in stack:
            if st:
                side = st
        yield line, side


def file_side(path):
    p = path.replace('\\', '/')
    if '/client/' in p:
        return 'client'
    if '/server/' in p:
        return 'server'
    return None


def entry_name(e):
    """Field / prop name of one macro entry."""
    m = re.match(r'^(\w+)\s*\((.*)\)$', e, re.S)
    if not m:
        return None, None, []
    macro, args = m.group(1), split_args(m.group(2))
    return macro, args, args


def prop_name(arg):
    arg = arg.strip()
    if arg.startswith('"'):
        return arg.strip('"')
    m = INFO.match(arg)
    if not m:
        return None
    suffix, inner = m.group(2), split_args(m.group(3))
    if suffix in ('_NAME', '_DTNAME', '_DT_NAME') and len(inner) > 1:
        return inner[1].strip('"')
    if suffix == '_VECTORELEM' and len(inner) > 1:
        return '%s[%s]' % (inner[0], inner[1])
    return inner[0] if inner else None


def parse_entry(kind, e, cls):
    macro, args, _ = entry_name(e)
    if not macro:
        return None
    if kind in ('datadesc', 'pred'):
        if not macro.startswith('DEFINE_') and macro != '_FIELD':
            return None
        if macro == 'DEFINE_INPUTFUNC' and len(args) >= 3:
            return dict(macro=macro, name=args[2], type=args[0], external=args[1].strip('"'))
        if macro in ('DEFINE_FUNCTION', 'DEFINE_THINKFUNC', 'DEFINE_ENTITYFUNC', 'DEFINE_USEFUNC',
                     'DEFINE_FUNCTION_RAW') and args:
            return dict(macro=macro, name=cls + args[0], type='FIELD_VOID')
        if not args:
            return None
        d = dict(macro=macro, name=args[0])
        if re.match(r'DEFINE_(UTLVECTOR|UTLMAP|CUSTOM_|OUTPUT|PHYSPTR|SOUNDPATCH|IPHYSMOTION)', macro):
            d['type'] = 'FIELD_CUSTOM'
        elif re.match(r'DEFINE_(EMBEDDED|PRED_TYPEDESCRIPTION)', macro):
            d['type'] = 'FIELD_EMBEDDED'
        elif len(args) > 1 and args[1].startswith('FIELD_'):
            d['type'] = args[1]
        ext = [a for a in args[2:] if a.startswith('"')]
        if ext:
            d['external'] = ext[0].strip('"')
        return d
    if not re.match(r'(Send|Recv)Prop\w*|InternalSendPropArray', macro):
        return None
    if macro == 'SendPropExclude' and len(args) >= 2:
        return dict(macro=macro, name=args[1].strip('"'), exclude_dt=args[0].strip('"'))
    if macro in ('SendPropArray', 'RecvPropArray') and len(args) >= 2:
        inner = parse_entry(kind, args[0], cls) or {}
        return dict(macro=macro, name=args[1], element=inner)
    name = prop_name(args[0]) if args else None
    d = dict(macro=macro, name=name)
    proxies = PROXY.findall(e)
    if proxies:
        d['proxy'] = proxies[-1]
    lit = [a for a in args[1:] if re.fullmatch(r'-?\d+', a)]
    if lit and macro in ('SendPropInt', 'SendPropFloat', 'SendPropVector', 'SendPropAngle', 'SendPropQAngles',
                         'SendPropVectorXY'):
        d['bits'] = int(lit[0])
    if macro in ('SendPropArray3', 'RecvPropArray3') and len(args) >= 2:
        d['element'] = parse_entry(kind, args[1], cls) or {}
    return d


def parse_file(path, text=None):
    text = strip_comments(text if text is not None else open(path, errors='replace').read())
    fs = file_side(path)
    lines = list(side_lines(text, fs))
    out = []
    i = 0
    while i < len(lines):
        line, side = lines[i]
        m = OPEN.match(line)
        if not m:
            i += 1
            continue
        opener, args = m.group(1), split_args(m.group(2))
        spec = next(b for b in BLOCKS if re.fullmatch(b[0], opener))
        kind, fixed_side, end = spec[1], spec[2], spec[3]
        cls = args[0] if args else None
        table = args[1] if len(args) > 1 and kind in ('send', 'recv', 'net') else None
        body = []
        i += 1
        while i < len(lines) and not re.match(r'^\s*%s\s*\(' % end, lines[i][0]):
            body.append(lines[i])
            i += 1
        blk_side = fixed_side or side
        # split the body into top-level entries, keeping each entry's side
        entries, cur, cur_side, depth = [], '', None, 0
        for bl, bs in body:
            for c in bl + '\n':
                if c in '([{':
                    depth += 1
                elif c in ')]}':
                    depth -= 1
                if c == ',' and depth == 0:
                    if cur.strip():
                        entries.append((cur.strip(), cur_side))
                    cur, cur_side = '', None
                else:
                    if not cur.strip() and c.strip():
                        cur_side = bs
                    cur += c
        if cur.strip():
            entries.append((cur.strip(), cur_side))
        recs = collections.defaultdict(list)
        for e, es in entries:
            e = ' '.join(e.split())
            if kind == 'net':
                macro = e.split('(')[0].strip()
                k = 'send' if macro.startswith(('SendProp', 'InternalSendProp')) else \
                    'recv' if macro.startswith(('RecvProp', 'InternalRecvProp')) else None
                if k is None:
                    continue
            else:
                k = kind
            r = parse_entry(k, e, cls or '')
            if r:
                r['side'] = es
                recs[k].append(r)
        for k, rs in recs.items():
            s = blk_side if k in ('datadesc',) else ('server' if k == 'send' else 'client' if k in ('recv', 'pred')
                                                     else blk_side)
            out.append(dict(kind=k, cls=cls, table=table, side=s, file=path,
                            entries=[r for r in rs if r['side'] in (None, s)]))
        if kind == 'datadesc' and not recs:
            out.append(dict(kind='datadesc', cls=cls, table=None, side=blk_side, file=path, entries=[]))
        i += 1
    return out


CONVAR = re.compile(r'\bConVar(?:Ref)?\s+\w+\s*\(\s*"([^"]+)"')
CONCMD = re.compile(r'\bCON_COMMAND(?:_F|_EXTERN|_EXTERN_F|_F_SHARED|_SHARED)?\s*\(\s*(\w+)')
CONCMD2 = re.compile(r'\bConCommand\s+\w+\s*\(\s*"([^"]+)"')
CLASSDECL = re.compile(r'\b(?:class|struct)\s+(?:DLL_CLASS_IMPORT\s+|ALIGN\d+\s+)?(\w+)\s*(?::[^;{]*)?\{')


def walk(root, exts=('.cpp', '.h', '.inl'), skip=None):
    for d, _, fs in os.walk(root):
        if skip and re.search(skip, d):
            continue
        for f in fs:
            if f.endswith(exts):
                yield os.path.join(d, f)


def parse_tree(root, skip=None):
    blocks, convars, classes = [], set(), set()
    for p in walk(root, skip=skip):
        try:
            text = open(p, errors='replace').read()
        except OSError:
            continue
        if p.endswith('.cpp') or p.endswith('.h'):
            if 'DATADESC' in text or 'PREDICTION_DATA' in text or 'SEND_TABLE' in text or 'RECV_TABLE' in text \
                    or 'NETWORK_TABLE' in text or 'SERVERCLASS' in text or 'CLIENTCLASS' in text:
                blocks += parse_file(p, text)
        nc = strip_comments(text)
        convars.update(CONVAR.findall(nc))
        convars.update(CONCMD.findall(nc))
        convars.update(CONCMD2.findall(nc))
        classes.update(CLASSDECL.findall(nc))
    return blocks, convars, classes

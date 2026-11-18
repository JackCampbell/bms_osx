"""Shared helpers: demangling, name keys, feature records."""
import re, subprocess, struct

DEPOT = '/Volumes/Expansion/mac-ports/hl2-anniversary-depot/depots'
WIN = f'{DEPOT}/222/19307283/bin'
MAC = f'{DEPOT}/223/19307283/bin'
LNX = f'{DEPOT}/224/19307283/bin'

# module -> (windows dll, mac dylib, linux so)
MODULES = {
    'scenefilecache': ('scenefilecache.dll', 'scenefilecache.dylib', 'scenefilecache.so'),
    'soundemittersystem': ('soundemittersystem.dll', 'soundemittersystem.dylib', 'soundemittersystem.so'),
    'vstdlib': ('vstdlib.dll', 'libvstdlib.dylib', 'libvstdlib.so'),
    'datacache': ('datacache.dll', 'datacache.dylib', 'datacache.so'),
    'studiorender': ('studiorender.dll', 'studiorender.dylib', 'studiorender.so'),
    'inputsystem': ('inputsystem.dll', 'inputsystem.dylib', 'inputsystem.so'),
    'tier0': ('tier0.dll', 'libtier0.dylib', 'libtier0.so'),
    'engine': ('engine.dll', 'engine.dylib', 'engine.so'),
}


def demangle_many(names):
    """Itanium demangle via c++filt (accepts names with or without the Mach-O leading underscore)."""
    names = list(names)
    if not names:
        return []
    inp = '\n'.join(names) + '\n'
    out = subprocess.run(['c++filt', '-_'], input=inp, capture_output=True, text=True).stdout.splitlines()
    res = []
    for n, o in zip(names, out):
        res.append(o)
    # c++filt -_ strips one underscore; names that did not start with "__Z" need it re-added
    fixed = []
    for n, o in zip(names, res):
        if o == n[1:] or (not n.startswith('__Z') and o == n):
            fixed.append(n[1:] if n.startswith('_') else n)
        else:
            fixed.append(o)
    return fixed


def demangle_elf(names):
    names = list(names)
    if not names:
        return []
    inp = '\n'.join('_' + n for n in names) + '\n'
    out = subprocess.run(['c++filt', '-_'], input=inp, capture_output=True, text=True).stdout.splitlines()
    return [n if o == '_' + n else o for n, o in zip(names, out)]


def strip_templates(s):
    out, depth, i = [], 0, 0
    while i < len(s):
        for op in ('operator<<=', 'operator>>=', 'operator<<', 'operator>>', 'operator<=', 'operator>=',
                   'operator->', 'operator<', 'operator>'):
            if s.startswith(op, i):
                if depth == 0:
                    out.append(op)
                i += len(op)
                break
        else:
            c = s[i]
            if c == '<':
                depth += 1
            elif c == '>':
                depth = max(0, depth - 1)
            elif depth == 0:
                out.append(c)
            i += 1
    return ''.join(out)


def split_params(d):
    s = d.strip()
    changed = True
    while changed:
        changed = False
        for suf in (' const', ' volatile', ' &', ' &&'):
            if s.endswith(suf):
                s = s[:-len(suf)]
                changed = True
    if not s.endswith(')'):
        return s, ''
    depth = 0
    for i in range(len(s) - 1, -1, -1):
        if s[i] == ')':
            depth += 1
        elif s[i] == '(':
            depth -= 1
            if depth == 0:
                return s[:i], s[i:]
    return s, ''


def qualname(dem):
    """Demangled Itanium signature -> 'Ns::Class::method' without params/templates/return type."""
    d = dem
    for p in ('non-virtual thunk to ', 'virtual thunk to ', 'covariant return thunk to '):
        if d.startswith(p):
            d = d[len(p):]
    d = d.replace('(anonymous namespace)::', '')
    name, _ = split_params(d)
    name = strip_templates(name)
    m = re.search(r'(?:^|[\s\*&])((?:[\w~$.]+::)*(?:operator\s*[^\s(]+(?:\s\w+)?|[\w~$.]+))$', name)
    if m:
        name = m.group(1)
    return name.strip()


# ---- MSVC decorated names (imports/exports only; enough to get a qualified key) ----
_MS_OPS = {'0': '<ctor>', '1': '<dtor>', '2': 'operator new', '3': 'operator delete', '4': 'operator=',
           '5': 'operator>>', '6': 'operator<<', '7': 'operator!', '8': 'operator==', '9': 'operator!=',
           'A': 'operator[]', 'C': 'operator->', 'D': 'operator*', 'E': 'operator++', 'F': 'operator--',
           'G': 'operator-', 'H': 'operator+', 'I': 'operator&', 'J': 'operator->*', 'K': 'operator/',
           'L': 'operator%', 'M': 'operator<', 'N': 'operator<=', 'O': 'operator>', 'P': 'operator>=',
           'Q': 'operator,', 'R': 'operator()', 'S': 'operator~', 'T': 'operator^', 'U': 'operator|',
           'V': 'operator&&', 'W': 'operator||', 'X': 'operator*=', 'Y': 'operator+=', 'Z': 'operator-=',
           '_U': 'operator new[]', '_V': 'operator delete[]', '_7': '<vftable>'}


def msvc_qualname(n):
    """'?Name@Class@NS@@...' -> 'NS::Class::Name'. Undecorated C names are returned unchanged (minus _/@N)."""
    if not n.startswith('?'):
        n = n.lstrip('_')
        n = re.sub(r'@\d+$', '', n)
        return n
    s = n[1:]
    special = None
    if s.startswith('?'):
        s = s[1:]
        if s.startswith('_') and len(s) > 1:
            special = _MS_OPS.get(s[:2], '?' + s[:2]); s = s[2:]
        else:
            special = _MS_OPS.get(s[:1], '?' + s[:1]); s = s[1:]
    parts = []
    while s and not s.startswith('@'):
        if s.startswith('?$'):  # template name: ?$Name@args@ ; take name only and skip to matching @@
            j = s.find('@', 2)
            parts.append(s[2:j])
            # skip template args crudely: find next '@@' at depth 0
            k = s.find('@@', j)
            s = s[k + 2:] if k >= 0 else ''
            continue
        j = s.find('@')
        if j < 0:
            parts.append(s); s = ''
            break
        tok = s[:j]
        if tok and tok[0].isdigit() and len(tok) == 1:
            tok = ''  # back-reference, unknown
        parts.append(tok)
        s = s[j + 1:]
    parts = [p for p in parts if p]
    parts.reverse()
    if special:
        cls = parts[-1] if parts else ''
        if special == '<ctor>':
            parts.append(cls)
        elif special == '<dtor>':
            parts.append('~' + cls)
        else:
            parts.append(special)
    return '::'.join(parts)


UNDNAME = '/opt/homebrew/opt/llvm/bin/llvm-undname'
_CC = ('__thiscall ', '__cdecl ', '__fastcall ', '__stdcall ', '__vectorcall ')


def undname_many(names):
    """MSVC decorated -> demangled text via llvm-undname (stdin mode prints name, result, blank line)."""
    names = list(names)
    if not names:
        return {}
    out = subprocess.run([UNDNAME], input='\n'.join(names) + '\n', capture_output=True, text=True).stdout
    want = set(names)
    lines = [l for l in out.split('\n') if l]
    res = {}
    for i, l in enumerate(lines):
        if l in want and l not in res:
            nxt = lines[i + 1] if i + 1 < len(lines) else ''
            res[l] = nxt if nxt and nxt not in want and not nxt.startswith('error') else l
    return res


def norm_tmpl(s):
    s = re.sub(r'\b(class|struct|enum|union) ', '', s)
    s = re.sub(r'\([A-Za-z_][\w:]*\)(-?\d+)', r'\1', s)  # itanium "(Enum)1" -> "1"
    s = s.replace(' ', '')
    return re.sub(r'::~(\w+)<.*>$', r'::~\1', s)


def _drop_return_type(name):
    depth = 0
    cut = -1
    for i, c in enumerate(name):
        if c in '<(':
            depth += 1
        elif c in '>)':
            depth -= 1
        elif c == ' ' and depth == 0:
            cut = i
    if cut >= 0 and not name[:cut].endswith('operator'):
        return name[cut + 1:]
    return name


def msvc_tkey(dem):
    """Demangled MSVC function -> 'Ns::Class<args>::method' (template args kept, normalized)."""
    s = dem
    for cc in _CC:
        k = s.find(cc)
        if k >= 0:
            s = s[k + len(cc):]
            break
    name, _ = split_params(s)
    return norm_tmpl(name)


def itanium_tkey(dem):
    d = dem.replace('(anonymous namespace)::', '`anonymous namespace\'::')
    name, _ = split_params(d)
    return norm_tmpl(_drop_return_type(name))


def key2(q):
    p = [x for x in q.split('::') if x]
    return '::'.join(p[-2:])


def read_cstr(buf, off, maxlen=4096):
    end = buf.find(b'\0', off, off + maxlen)
    if end < 0:
        return None
    return buf[off:end]


def printable_str(b, minlen=4):
    if b is None or len(b) < minlen:
        return None
    try:
        s = b.decode('utf-8')
    except UnicodeDecodeError:
        return None
    if sum(1 for c in s if c.isprintable() or c in '\n\t\r') < len(s):
        return None
    return s


def u32(b, o):
    return struct.unpack_from('<I', b, o)[0]


def i32(b, o):
    return struct.unpack_from('<i', b, o)[0]

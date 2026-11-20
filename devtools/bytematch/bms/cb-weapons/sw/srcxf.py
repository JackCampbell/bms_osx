#!/usr/bin/env python3
"""Source-shape transforms for byte-match sweeps (used by sweep.py; runnable alone to list sites).

usage: srcxf.py <src.cpp> <method-spec | retail-mangled-name> [-t family,...]

A method spec is `Class::Method` (out-of-line or in-class), `Method` (free function) or a mangled name
(`_ZN...`, demangled with llvm-cxxfilt; overloads are told apart by parameter count). The method body is
found by brace matching, so in-class and out-of-line definitions both work.

Every transform yields Edit(a, b, lines, label): replace file lines [a, b) with `lines`. Edits never span
more than one statement, so edits from different sites combine when their ranges don't overlap.
The transforms are textual and assume Valve's layout (tabs, braces on their own lines); a variant that
doesn't compile is just reported as FAIL by the sweep.
"""
import collections
import re
import shutil
import subprocess
import sys

Edit = collections.namedtuple('Edit', 'a b lines label')

# ---------------------------------------------------------------- tokenizer

TOKRX = re.compile(r'''
    (?P<ws>\s+)
  | (?P<com>//.*|/\*.*?\*/)
  | (?P<str>L?"(?:\\.|[^"\\])*")
  | (?P<chr>'(?:\\.|[^'\\])*')
  | (?P<num>0[xX][0-9a-fA-F]+[uUlL]*|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?[fFuUlL]*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<op>->\*?|::|\+\+|--|<<=|>>=|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<|>>|[-+*/%&|^!~<>=?:;,.()\[\]{}\#\\])
''', re.X)

Tok = collections.namedtuple('Tok', 'kind text s e')


def tokens(line):
    out, pos = [], 0
    while pos < len(line):
        m = TOKRX.match(line, pos)
        if not m:
            out.append(Tok('op', line[pos], pos, pos + 1))
            pos += 1
            continue
        k = m.lastgroup
        if k not in ('ws', 'com'):
            out.append(Tok(k, m.group(), m.start(), m.end()))
        pos = m.end()
    return out


def code(line):
    """line without its // comment (strings respected)"""
    for t in TOKRX.finditer(line):
        if t.lastgroup == 'com' and t.group().startswith('//'):
            return line[:t.start()].rstrip()
    return line.rstrip()


BINPREC = {'*': 5, '/': 5, '%': 5, '+': 6, '-': 6, '<<': 7, '>>': 7, '<': 9, '>': 9, '<=': 9, '>=': 9,
           '==': 10, '!=': 10, '&': 11, '^': 12, '|': 13, '&&': 14, '||': 15}
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='}
KEYWORDS = {'return', 'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default', 'break', 'continue',
            'goto', 'new', 'delete', 'sizeof', 'const', 'static', 'typedef', 'struct', 'class', 'virtual',
            'unsigned', 'signed', 'volatile', 'inline', 'operator', 'template', 'typename', 'using',
            'static_cast', 'dynamic_cast', 'reinterpret_cast', 'const_cast', 'throw', 'try', 'catch'}


def operand_end_tok(t):
    return t.kind in ('id', 'num', 'str', 'chr') and t.text not in KEYWORDS or t.text in (')', ']')


def is_binary(toks, k):
    return k > 0 and operand_end_tok(toks[k - 1])


def match_fwd(toks, k):
    o, c = toks[k].text, {'(': ')', '[': ']', '{': '}'}[toks[k].text]
    d = 0
    for n in range(k, len(toks)):
        d += toks[n].text == o
        d -= toks[n].text == c
        if d == 0:
            return n
    return None


def match_back(toks, k):
    c, o = toks[k].text, {')': '(', ']': '['}[toks[k].text]
    d = 0
    for n in range(k, -1, -1):
        d += toks[n].text == c
        d -= toks[n].text == o
        if d == 0:
            return n
    return None


def postfix_fwd(toks, k):
    """[k, end) of a postfix expression starting at k, or None"""
    if k >= len(toks):
        return None
    t = toks[k]
    if t.text == '(':
        n = match_fwd(toks, k)
        if n is None:
            return None
        k = n + 1
    elif t.kind in ('num', 'str', 'chr'):
        k += 1
    elif t.kind == 'id' and t.text not in KEYWORDS or t.text == 'this':
        k += 1
        while k + 1 < len(toks) and toks[k].text == '::' and toks[k + 1].kind == 'id':
            k += 2
    else:
        return None
    while k < len(toks):
        t = toks[k]
        if t.text in ('.', '->') and k + 1 < len(toks) and toks[k + 1].kind == 'id':
            k += 2
        elif t.text in ('(', '['):
            n = match_fwd(toks, k)
            if n is None:
                return None
            k = n + 1
        else:
            break
    return k


def postfix_back(toks, e):
    """start index of a postfix expression whose last token is e, or None (casts and unary prefixes abort)"""
    k = e
    while True:
        if k < 0:
            return None
        t = toks[k]
        if t.text in (')', ']'):
            o = match_back(toks, k)
            if o is None:
                return None
            if o > 0 and (operand_end_tok(toks[o - 1]) and toks[o - 1].text not in KEYWORDS):
                k = o - 1          # call or subscript: continue with the callee
                continue
            k = o                  # parenthesised primary
        elif t.kind in ('num', 'str', 'chr') or (t.kind == 'id' and t.text not in KEYWORDS):
            pass
        else:
            return None
        if k >= 2 and toks[k - 1].text in ('.', '->', '::'):
            k -= 2
            continue
        if k >= 1 and toks[k - 1].text == ')' and t.text != '(':
            return None            # maybe a cast: '(float)x'
        return k


def neg(cond):
    c = cond.strip()
    toks = tokens(c)
    if toks and toks[0].text == '!' and postfix_fwd(toks, 1) == len(toks):
        return c[toks[1].s:]
    if postfix_fwd(toks, 0) == len(toks):
        return '!' + c
    top = [k for k, t in enumerate(toks) if t.text in BINPREC and depth_at(toks, k) == 0]
    if len(top) == 1 and toks[top[0]].text in ('==', '!='):
        k = top[0]
        return c[:toks[k].s] + ('!=' if toks[k].text == '==' else '==') + c[toks[k].e:]
    return '!( %s )' % c


def depth_at(toks, k):
    d = 0
    for t in toks[:k]:
        d += t.text in '(['
        d -= t.text in ')]'
    return d


def split_top(s, sep):
    """split s at top-level occurrences of the token sep"""
    toks = tokens(s)
    parts, last, d = [], 0, 0
    for t in toks:
        d += t.text in ('(', '[', '{')
        d -= t.text in (')', ']', '}')
        if d == 0 and t.text == sep:
            parts.append(s[last:t.s].strip())
            last = t.e
    parts.append(s[last:].strip())
    return parts


# ---------------------------------------------------------------- method location

def demangle(name):
    tool = shutil.which('llvm-cxxfilt') or '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'
    try:
        return subprocess.run([tool, name], capture_output=True, text=True).stdout.strip()
    except OSError:
        return subprocess.run(['c++filt', name], capture_output=True, text=True).stdout.strip()


def parse_spec(spec):
    """-> (class or None, method, nparams or None)"""
    nparams = None
    if spec.startswith('_Z'):
        d = demangle(spec)
        i, depth = 0, 0
        for i, ch in enumerate(d):
            depth += ch == '<'
            depth -= ch == '>'
            if ch == '(' and depth == 0:
                break
        if d[:i].endswith('operator') and d[i:i + 2] == '()':
            i += 2
        args = d[i + 1:d.rfind(')')].strip()
        nparams = 0 if args in ('', 'void') else len(split_top(args.replace('<', '(').replace('>', ')'), ','))
        spec = re.sub(r'<[^<>]*>', '', d[:i])
    spec = spec.replace('/', '::')
    parts = spec.split('::')
    return (parts[-2] if len(parts) > 1 else None), parts[-1], nparams


def server_active(lines):
    """list[bool]: False for lines inside #ifdef CLIENT_DLL / #if defined(CLIENT_DLL) blocks (and #else of #ifndef CLIENT_DLL)"""
    out, stk = [], []  # each entry: (is_client_guard, currently_active)
    for l in lines:
        s = l.strip()
        if re.match(r'^#\s*ifdef\s+CLIENT_DLL\b', s) or re.match(r'^#\s*if\s+defined\s*\(\s*CLIENT_DLL\s*\)\s*(//.*)?$', s):
            stk.append((True, False))
            out.append(False)
            continue
        if re.match(r'^#\s*ifndef\s+CLIENT_DLL\b', s) or re.match(r'^#\s*if\s+!\s*defined\s*\(\s*CLIENT_DLL\s*\)\s*(//.*)?$', s):
            stk.append((True, True))
            out.append(True)
            continue
        if re.match(r'^#\s*if', s):
            stk.append((False, True))
            out.append(all(a for _, a in stk))
            continue
        if re.match(r'^#\s*else\b', s):
            if stk:
                is_cl, act = stk[-1]
                stk[-1] = (is_cl, (not act) if is_cl else True)
            out.append(all(a for _, a in stk))
            continue
        if re.match(r'^#\s*endif\b', s):
            if stk:
                stk.pop()
            out.append(all(a for _, a in stk))
            continue
        out.append(all(a for _, a in stk))
    return out


def body_range(lines, i, active=None):
    """(index of the line with the opening brace, index of the closing-brace line) of a definition at i"""
    d, opened = 0, None
    for k in range(i, len(lines)):
        if active is not None and not active[k]:
            continue
        if lines[k].lstrip().startswith('#'):
            continue
        for t in tokens(lines[k]):
            if t.text == '{':
                d += 1
                if opened is None:
                    opened = k
            elif t.text == '}':
                d -= 1
                if opened is not None and d == 0:
                    return opened, k
            elif t.text == ';' and opened is None and d == 0:
                return None
    return None


def count_params(lines, i):
    s = ' '.join(lines[i:i + 6])
    s = re.sub(r'operator\s*\(\s*\)', 'operator_call', s)
    a = s.find('(')
    toks = tokens(s[a:])
    n = match_fwd(toks, 0) if toks else None
    if n is None:
        return None
    inner = s[a + 1:a + toks[n].s].strip()
    return 0 if inner in ('', 'void') else len(split_top(inner, ','))


def find_method(lines, spec):
    """-> (head line, open-brace line, close-brace line) of the definition"""
    active = server_active(lines)
    want_line = None
    if '@' in spec:
        spec, ln = spec.rsplit('@', 1)
        want_line = int(ln) - 1
    cls, meth, npar = parse_spec(spec)
    name = re.escape(meth)
    if meth.endswith('operator'):
        name = r'operator\s*\(\s*\)'
    cands = []
    if cls:
        rx = re.compile(r'^(?=[^\s#]).*?\b%s\s*::\s*%s\s*\(' % (re.escape(cls), name))
        cands += [k for k, l in enumerate(lines) if active[k] and rx.match(l) and not code(l).endswith(';')]
        crx = re.compile(r'^(\s*)(class|struct)\s+%s\b(?!.*;\s*$)' % re.escape(cls))
        for k, l in enumerate(lines):
            if not active[k]:
                continue
            m = crx.match(l)
            if not m:
                continue
            br = body_range(lines, k, active)
            if not br:
                continue
            mrx = re.compile(r'^%s\t(?:[\w:<>,*&~ \t]+[\s*&])?%s\s*\(' % (m.group(1), name))
            cands += [n for n in range(br[0] + 1, br[1]) if active[n] and mrx.match(lines[n]) and not code(lines[n]).endswith(';')]
    else:
        rx = re.compile(r'^(?=[^\s#]).*?\b%s\s*\(' % name)
        cands += [k for k, l in enumerate(lines) if active[k] and rx.match(l) and not code(l).endswith(';')]
        mrx = re.compile(r'^\t+(?:[\w:<>,*&~ \t]+[\s*&])?%s\s*\(' % name)
        cands += [k for k, l in enumerate(lines) if active[k] and mrx.match(l) and not code(l).endswith(';')
                  and l.split()[0] not in KEYWORDS - {'virtual', 'inline', 'static', 'const', 'unsigned'}]
    out = []
    for k in cands:
        if want_line is not None and k != want_line:
            continue
        br = body_range(lines, k, active)
        if br and (npar is None or count_params(lines, k) == npar):
            out.append((k, br[0], br[1]))
    if not out:
        raise SystemExit('method %s not found' % spec)
    if len(out) > 1:
        print('note: %d definitions match %s, using line %d' % (len(out), spec, out[0][0] + 1), file=sys.stderr)
    return out[0]


def is_void(lines, head):
    h = code(lines[head]).lstrip()
    return bool(re.match(r'((virtual|inline|static|FORCEINLINE)\s+)*void\s', h))


# ---------------------------------------------------------------- statement structure

HDR = re.compile(r'^(\s*)(?:(else\s+)?if|for|while|switch)\s*\(')
ELSE = re.compile(r'^(\s*)else\s*$')


def indent(l):
    return l[:len(l) - len(l.lstrip('\t '))]


def header_cond_end(lines, k):
    """for a header line `if ( ... )` etc.: (condition text, index of first token after ')')"""
    toks = tokens(lines[k])
    o = next(n for n, t in enumerate(toks) if t.text == '(')
    c = match_fwd(toks, o)
    if c is None:
        return None, None
    return lines[k][toks[o].e:toks[c].s].strip(), toks[c].e


def stmt_end(lines, k, lim):
    """index of the last line of the statement starting at line k"""
    s = code(lines[k]).strip()
    if s == '{':
        d = 0
        for n in range(k, lim):
            for t in tokens(code(lines[n])):
                d += t.text == '{'
                d -= t.text == '}'
            if d == 0:
                return n
        return lim - 1
    m = HDR.match(lines[k]) or ELSE.match(lines[k]) or re.match(r'^\s*do\s*$', lines[k])
    if m:
        rest = ''
        if HDR.match(lines[k]):
            cond, end = header_cond_end(lines, k)
            if cond is None:
                return k
            rest = code(lines[k])[end:].strip()
        if rest:                       # one-line 'if ( c ) stmt;'
            e = k
        else:
            e = stmt_end(lines, k + 1, lim)
        if re.match(r'^\s*if\b|^\s*else\s+if\b', lines[k]) and e + 1 < lim and re.match(r'^\s*else\b', lines[e + 1]):
            rest2 = code(lines[e + 1]).strip()
            if rest2 == 'else':
                e = stmt_end(lines, e + 2, lim)
            else:
                e = stmt_end(lines, e + 1, lim) if re.match(r'^\s*else\s+if\b', lines[e + 1]) else e + 1
        return e
    d, n = 0, k
    while n < lim:
        for t in tokens(code(lines[n])):
            d += t.text in '(['
            d -= t.text in ')]'
        if d <= 0 and code(lines[n]).endswith((';', ':')):
            return n
        n += 1
    return k


def if_parts(lines, k, lim):
    """for an if statement at k: (cond, body_start, body_end, else_line or None, end), body one-line form
    returns body_start == body_end == k"""
    cond, end = header_cond_end(lines, k)
    if cond is None:
        return None
    rest = code(lines[k])[end:].strip()
    if rest:
        bs = be = k
    else:
        bs = k + 1
        if bs >= lim:
            return None
        be = stmt_end(lines, bs, lim)
    el = be + 1 if be + 1 < lim and re.match(r'^\s*else\b', lines[be + 1]) else None
    return cond, bs, be, el, stmt_end(lines, k, lim)


def block_stmts(lines, a, b):
    """statement start lines directly inside lines (a, b) (a = '{' line, b = '}' line)"""
    out, k = [], a + 1
    while k < b:
        if not code(lines[k]).strip():
            k += 1
            continue
        e = stmt_end(lines, k, b)
        out.append((k, e))
        k = e + 1
    return out


def body_last_is(lines, bs, be, words):
    """does the if-body [bs, be] end with a statement starting with one of words"""
    if bs == be and HDR.match(lines[bs]):            # one-line form
        _, end = header_cond_end(lines, bs)
        s = code(lines[bs])[end:].strip()
    else:
        k = be - 1 if code(lines[be]).strip() == '}' else be
        while k > bs and not code(lines[k]).strip():
            k -= 1
        s = code(lines[k]).strip()
    return any(re.match(r'^%s\b' % w, s) for w in words)


def reindent(ls, delta):
    out = []
    for l in ls:
        if not l.strip() or l.startswith('#'):
            out.append(l)
        elif delta > 0:
            out.append('\t' * delta + l)
        else:
            out.append(l[-delta:] if l.startswith('\t' * -delta) else l.lstrip('\t'))
    return out


def unbrace(lines, bs, be):
    """statement lines of a body, braces removed, dedented one level if it was a block"""
    if code(lines[bs]).strip() == '{':
        return reindent(lines[bs + 1:be], -1)
    return lines[bs:be + 1]


# ---------------------------------------------------------------- transforms
# each: f(lines, head, a, b) -> list of Edit, where a/b are the body's brace lines

def x_nest(lines, head, a, b):
    """'if ( A && B )' -> 'if ( A )' / 'if ( B )' (no else after it), at every top-level && split point;
    and the reverse for two unbraced nested ifs"""
    out = []
    for k in range(a + 1, b):
        m = re.match(r'^(\s*)if\s*\(', lines[k])
        if not m:
            continue
        p = if_parts(lines, k, b)
        if not p or p[3] is not None or p[1] == k:
            continue
        cond = p[0]
        parts = split_top(cond, '&&')
        if len(parts) > 1 and '||' not in cond:
            for n in range(1, len(parts)):
                ind = m.group(1)
                out.append(Edit(k, k + 1, ['%sif ( %s )' % (ind, ' && '.join(parts[:n])),
                                           '%sif ( %s )' % (ind, ' && '.join(parts[n:]))], 'nest:%d.%d' % (k + 1, n)))
        # reverse: if ( A ) <newline> if ( B ) <body>, inner without else
        if re.match(r'^\s*if\s*\(', lines[p[1]]) and indent(lines[p[1]]) == m.group(1) + '\t':
            q = if_parts(lines, p[1], b)
            if q and q[3] is None and q[1] != p[1]:
                body = reindent(lines[q[1]:q[2] + 1], -1)
                out.append(Edit(k, q[2] + 1, ['%sif ( %s && %s )' % (m.group(1), wrap_or(cond), wrap_or(q[0]))] + body,
                                'unnest:%d' % (k + 1)))
    return out


def wrap_or(c):
    return '( %s )' % c if len(split_top(c, '||')) > 1 else c


SWAP_CMP = {'==': '==', '!=': '!=', '<': '>', '>': '<', '<=': '>=', '>=': '<='}
SWAP_AR = {'+': '+', '*': '*', '&': '&', '|': '|', '^': '^'}
DELIM = {'(', '[', ',', '?', ':', ';', '{', 'return'} | ASSIGN


def swap_sites(line, ops):
    toks = tokens(code(line))
    out = []
    for k, t in enumerate(toks):
        if t.text not in ops or not is_binary(toks, k):
            continue
        if line[t.s - 1:t.s] != ' ' or line[t.e:t.e + 1] != ' ':
            continue                     # 'a*b' style is rare in Valve code; '*p' / 'T<U>' are not binary
        ls = postfix_back(toks, k - 1)
        re_ = postfix_fwd(toks, k + 1)
        if ls is None or re_ is None:
            continue
        p = BINPREC[t.text]
        lt = toks[ls - 1] if ls > 0 else None
        rt = toks[re_] if re_ < len(toks) else None
        if lt is not None and lt.text not in DELIM:
            lp = BINPREC.get(lt.text) if is_binary(toks, ls - 1) else None
            if lp is None or not (lp > p or (lt.text == t.text and t.text in ('+', '*'))):
                continue
        if rt is not None and rt.text not in DELIM | {')', ']', '}'}:
            rp = BINPREC.get(rt.text)
            if rp is None or rp < p:
                continue
        L = line[toks[ls].s:toks[k - 1].e]
        R = line[toks[k + 1].s:toks[re_ - 1].e]
        if L == R:
            continue
        new = line[:toks[ls].s] + R + ' ' + ops[t.text] + ' ' + L + line[toks[re_ - 1].e:]
        out.append((new, t.text))
    return out


def x_swap(lines, head, a, b, ops=None, tag='swap'):
    """commutative operand swap in one binary expression (compares flip: a < b -> b > a)"""
    ops = ops or dict(SWAP_CMP, **SWAP_AR)
    out = []
    for k in range(a + 1, b):
        if lines[k].lstrip().startswith('#'):
            continue
        for n, (new, op) in enumerate(swap_sites(lines[k], ops)):
            out.append(Edit(k, k + 1, [new], '%s:%d.%d%s' % (tag, k + 1, n, op)))
    return out


def x_swapcmp(lines, head, a, b):
    return x_swap(lines, head, a, b, SWAP_CMP, 'swapcmp')


def x_swapar(lines, head, a, b):
    return x_swap(lines, head, a, b, SWAP_AR, 'swapar')


LV = r'[A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*|\[[^\]]+\])*'


def atomic(e):
    t = tokens(e)
    return postfix_fwd(t, 0) == len(t) if t else False


def x_incr(lines, head, a, b):
    """'x++;' / '++x;' / 'x += e;' <-> 'x = x + e;' (any arithmetic op)"""
    out = []
    for k in range(a + 1, b):
        c = code(lines[k])
        ind = indent(c)
        s = c.strip()
        m = re.match(r'^(?:(%s)(\+\+|--)|(\+\+|--)(%s));$' % (LV, LV), s)
        if m:
            x = m.group(1) or m.group(4)
            op = (m.group(2) or m.group(3))[0]
            for n, new in enumerate(('%s = %s %s 1;' % (x, x, op), '%s %s= 1;' % (x, op),
                                     ('%s%s;' % (x, op * 2)) if m.group(3) else ('%s%s;' % (op * 2, x)))):
                out.append(Edit(k, k + 1, [ind + new], 'incr:%d.%d' % (k + 1, n)))
            continue
        m = re.match(r'^(%s) (\+|-|\*|/|&|\||\^|<<|>>)= (.+);$' % LV, s)
        if m:
            x, op, e = m.groups()
            ee = e if atomic(e) or (op == '+' and '?' not in e and all(
                BINPREC.get(t.text, 0) <= 6 for t in tokens(e) if t.text in BINPREC)) else '( %s )' % e
            out.append(Edit(k, k + 1, [ind + '%s = %s %s %s;' % (x, x, op, ee)], 'incr:%d.0' % (k + 1)))
            if e == '1' and op in '+-':
                out.append(Edit(k, k + 1, [ind + '%s%s;' % (x, op * 2)], 'incr:%d.1' % (k + 1)))
            continue
        m = re.match(r'^(%s) = (%s) (\+|-|\*|/|&|\||\^|<<|>>) (.+);$' % (LV, LV), s)
        if m and m.group(1) == m.group(2):
            x, _, op, e = m.groups()
            if op in '+*&|^' or atomic(e) or e.startswith('('):
                e2 = e[1:-1].strip() if e.startswith('(') and e.endswith(')') and atomic(e) else e
                out.append(Edit(k, k + 1, [ind + '%s %s= %s;' % (x, op, e2)], 'incr:%d.0' % (k + 1)))
                if e == '1' and op in '+-':
                    out.append(Edit(k, k + 1, [ind + '%s%s;' % (x, op * 2)], 'incr:%d.1' % (k + 1)))
    return out


FNSWAP = {'MAX': 'Max', 'Max': 'MAX', 'MIN': 'Min', 'Min': 'MIN', 'clamp': 'Clamp', 'Clamp': 'clamp',
          'fabs': 'fabsf', 'fabsf': 'fabs', 'sqrt': 'sqrtf', 'sqrtf': 'sqrt', 'floor': 'floorf', 'floorf': 'floor',
          'ceil': 'ceilf', 'ceilf': 'ceil', 'cos': 'cosf', 'cosf': 'cos', 'sin': 'sinf', 'sinf': 'sin',
          'atan2': 'atan2f', 'atan2f': 'atan2', 'pow': 'powf', 'powf': 'pow', 'abs': 'fabs',
          'VectorLength': 'VectorLength', 'FastSqrt': 'sqrtf'}


def x_fn(lines, head, a, b):
    """per call site: MAX <-> Max, MIN <-> Min, clamp <-> Clamp, fabs/sqrt/floor/ceil/sin/cos/atan2/pow <-> *f"""
    out = []
    for k in range(a + 1, b):
        toks = tokens(code(lines[k]))
        for n, t in enumerate(toks):
            if t.kind != 'id' or t.text not in FNSWAP or FNSWAP[t.text] == t.text:
                continue
            if n + 1 >= len(toks) or toks[n + 1].text != '(' or (n and toks[n - 1].text in ('.', '->', '::')):
                continue
            l = lines[k]
            out.append(Edit(k, k + 1, [l[:t.s] + FNSWAP[t.text] + l[t.e:]], 'fn:%d.%s' % (k + 1, t.text)))
    return out


def ternary_parts(e):
    toks = tokens(e)
    d, q = 0, None
    for n, t in enumerate(toks):
        d += t.text in '(['
        d -= t.text in ')]'
        if d == 0 and t.text == '?' and q is None:
            q = n
        elif d == 0 and t.text == ':' and q is not None:
            c, x, y = e[:toks[q].s].strip(), e[toks[q].e:t.s].strip(), e[t.e:].strip()
            if c.startswith('(') and c.endswith(')') and atomic(c):
                c = c[1:-1].strip()
            return c, x, y
    return None


def one_stmt(lines, bs, be):
    """text of a single-statement body or None"""
    if bs == be and HDR.match(lines[bs]):
        _, end = header_cond_end(lines, bs)
        return code(lines[bs])[end:].strip()
    ls = [code(l).strip() for l in lines[bs:be + 1] if code(l).strip() not in ('', '{', '}')]
    return ls[0] if len(ls) == 1 else None


def x_ret(lines, head, a, b):
    """return forms: ternary <-> if/return; drop 'else' after a returning if; wrap the rest in 'else';
    last 'if ( c ) { body }' of a void function or loop <-> 'if ( !c ) return/continue; body'"""
    out = []
    void = is_void(lines, head)
    for k in range(a + 1, b):
        c = code(lines[k])
        ind = indent(c)
        m = re.match(r'^return (.+);$', c.strip())
        if m:
            tp = ternary_parts(m.group(1))
            if tp:
                out.append(Edit(k, k + 1, ['%sif ( %s )' % (ind, tp[0]), '%s\treturn %s;' % (ind, tp[1]),
                                           '%sreturn %s;' % (ind, tp[2])], 'ret.unternary:%d' % (k + 1)))
        if not re.match(r'^\s*if\s*\(', c):
            continue
        p = if_parts(lines, k, b)
        if not p:
            continue
        cond, bs, be, el, end = p
        enc_end = next((n for n in range(end + 1, b + 1) if code(lines[n]).strip() and len(indent(lines[n])) < len(ind)), b)
        # if ( c ) return x; [else] return y;  ->  return c ? x : y;
        s1 = one_stmt(lines, bs, be)
        if s1 and s1.startswith('return ') and s1 != 'return;':
            nx = el if el is not None else end + 1
            if el is not None:
                s2 = code(lines[el]).strip()
                s2 = s2[4:].strip() if s2 != 'else' else (code(lines[el + 1]).strip() if el + 1 <= end else '')
                last = end
            else:
                s2 = code(lines[nx]).strip() if nx < b else ''
                last = nx
            if s2.startswith('return ') and s2 != 'return;' and (el is None or end == last):
                out.append(Edit(k, last + 1, ['%sreturn %s ? %s : %s;' % (ind, cond, s1[7:-1], s2[7:-1])],
                                'ret.ternary:%d' % (k + 1)))
        returns = body_last_is(lines, bs, be, ('return', 'continue', 'break'))
        if returns and el is not None and code(lines[el]).strip() == 'else':
            body2 = unbrace(lines, el + 1, end)
            out.append(Edit(el, end + 1, body2, 'ret.noelse:%d' % (k + 1)))
        elif returns and el is not None and re.match(r'^\s*else\s+if\b', lines[el]):
            out.append(Edit(el, el + 1, [lines[el].replace('else ', '', 1)], 'ret.noelse:%d' % (k + 1)))
        if returns and el is None and bs != be:
            rest = lines[end + 1:enc_end]
            if any(code(l).strip() for l in rest) and not any(
                    re.match(r'^\s*(case\b.*:|default\s*:)', l) for l in rest):
                while rest and not rest[-1].strip():
                    rest = rest[:-1]
                out.append(Edit(end + 1, end + 1 + len(rest), ['%selse' % ind, '%s{' % ind] + reindent(rest, 1) +
                                ['%s}' % ind], 'ret.else:%d' % (k + 1)))
        # last if in a void function body or a loop body -> early exit
        tail_empty = not any(code(l).strip() for l in lines[end + 1:enc_end])
        exit_kw = None
        if tail_empty and el is None and bs != k:
            if enc_end == b and len(ind) == len(indent(lines[a])) + 1 and void:
                exit_kw = 'return'
            else:
                o = next((n for n in range(k - 1, a, -1) if code(lines[n]).strip() and len(indent(lines[n])) < len(ind)), None)
                if o is not None and code(lines[o]).strip() == '{' and o > a and re.match(r'^\s*(for|while)\b|^\s*do\s*$', lines[o - 1]):
                    exit_kw = 'continue'
        if exit_kw:
            body = unbrace(lines, bs, be)
            body = reindent(body, -1) if code(lines[bs]).strip() != '{' else body
            out.append(Edit(k, end + 1, ['%sif ( %s )' % (ind, neg(cond)), '%s\t%s;' % (ind, exit_kw)] + body,
                            'ret.early:%d' % (k + 1)))
        # if ( c ) return; rest -> if ( !c ) { rest }
        if s1 in ('return;', 'continue;') and el is None:
            rest = lines[end + 1:enc_end]
            while rest and not rest[-1].strip():
                rest = rest[:-1]
            if any(code(l).strip() for l in rest) and not any(
                    re.match(r'^\s*(case\b.*:|default\s*:)', l) for l in rest):
                out.append(Edit(k, end + 1 + len(rest), ['%sif ( %s )' % (ind, neg(cond)), '%s{' % ind] +
                                reindent(rest, 1) + ['%s}' % ind], 'ret.late:%d' % (k + 1)))
    return out


def x_brk(lines, head, a, b):
    """'break;' -> 'return;' / 'return x;' in a switch that ends the function (and back)"""
    out = []
    void = is_void(lines, head)
    loops = []
    for k in range(a + 1, b):
        if re.match(r'^\s*(for|while|switch)\s*\(|^\s*do\s*$', lines[k]):
            e = stmt_end(lines, k, b)
            loops.append((k, e, lines[k].lstrip().startswith('switch')))
    for k, e, is_sw in loops:
        if not is_sw:
            continue
        tail = [code(l).strip() for l in lines[e + 1:b] if code(l).strip()]
        if not tail and void:
            rep = 'return;'
        elif len(tail) == 1 and tail[0].startswith('return') and stmt_end(lines, e + 1 + next(
                n for n, l in enumerate(lines[e + 1:b]) if code(l).strip()), b) < b:
            rep = tail[0]
        else:
            continue
        for n in range(k + 1, e):
            s = code(lines[n]).strip()
            if s not in ('break;', rep):
                continue
            inner = [x for x in loops if x[0] < n <= x[1]]
            if max(inner, key=lambda x: x[0])[0] != k:
                continue
            new = rep if s == 'break;' else 'break;'
            out.append(Edit(n, n + 1, [indent(lines[n]) + new], 'brk:%d' % (n + 1)))
    return out


DECL = re.compile(r'^(\s*)((?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*(?:\s*<[^;=()]*>)?(?:\s*\*+|\s+\*+)?)\s+(\**)([A-Za-z_]\w*)'
                  r'(?:\s*=\s*(.+)|\s*\[[^\]]*\]\s*(?:=\s*.+)?|)\s*;$')


def decl_at(line):
    m = DECL.match(code(line))
    if not m or m.group(2).split()[0] in KEYWORDS or m.group(2) in ('else',):
        return None
    return m


def x_hoist(lines, head, a, b):
    """locals: gpGlobals->curtime read into a local; nested declarations moved to the top of the function;
    adjacent declarations swapped; repeated zero-argument getter calls hoisted into a local (by value and
    by reference); 'const T &x = e;' <-> 'T x = e;'; 'T x = e;' -> 'T x; x = e;'"""
    out = []
    body = lines[a + 1:b]
    ind1 = indent(lines[a]) + '\t'
    first = next((k for k in range(a + 1, b) if code(lines[k]).strip()), b)
    # curtime
    uses = [k for k in range(a + 1, b) if 'gpGlobals->curtime' in code(lines[k])]
    if uses and not any(re.search(r'\bflCurTime\b', l) for l in body):
        new = [l.replace('gpGlobals->curtime', 'flCurTime') if a < k < b else l
               for k, l in enumerate(lines[a + 1:b], a + 1)]
        out.append(Edit(a + 1, b, ['%sfloat flCurTime = gpGlobals->curtime;' % ind1] + new, 'hoist.curtime'))
    decls = {}
    for k in range(a + 1, b):
        m = decl_at(lines[k])
        if m:
            decls.setdefault(m.group(4), []).append(k)
    for k in range(a + 1, b):
        m = decl_at(lines[k])
        if not m or len(decls[m.group(4)]) > 1:
            continue
        typ, star, name, init = m.group(2), m.group(3), m.group(4), m.group(5)
        is_arr = '[' in code(lines[k]).split('=')[0]
        if k > first and not typ.startswith('const') and '&' not in typ and not is_arr:
            ins = '%s%s %s%s;' % (ind1, typ, star, name)
            repl = [indent(lines[k]) + '%s = %s;' % (name, init)] if init else []
            out.append((Edit(first, first, [ins], 'hoist.decl:%d' % (k + 1)), Edit(k, k + 1, repl, '')))
        if init and typ in ('Vector', 'QAngle', 'Vector2D', 'Vector4D', 'matrix3x4_t', 'Color', 'trace_t'):
            out.append(Edit(k, k + 1, [indent(lines[k]) + 'const %s &%s = %s;' % (typ, name, init)], 'hoist.ref:%d' % (k + 1)))
            out.append(Edit(k, k + 1, [indent(lines[k]) + '%s %s; %s = %s;' % (typ, name, name, init)], 'hoist.assign:%d' % (k + 1)))
    for k in range(a + 1, b):
        m = re.match(r'^(\s*)const (\w+) ?& ?(\w+) = (.+);$', code(lines[k]))
        if m:
            out.append(Edit(k, k + 1, ['%s%s %s = %s;' % m.groups()], 'hoist.val:%d' % (k + 1)))
    # adjacent declarations
    for k in range(a + 1, b - 1):
        m1, m2 = decl_at(lines[k]), decl_at(lines[k + 1])
        if m1 and m2 and indent(lines[k]) == indent(lines[k + 1]):
            if re.search(r'\b%s\b' % m1.group(4), code(lines[k + 1])) or re.search(r'\b%s\b' % m2.group(4), code(lines[k])):
                continue
            out.append(Edit(k, k + 2, [lines[k + 1], lines[k]], 'hoist.order:%d' % (k + 1)))
    # repeated getters
    grx = re.compile(r'(?<![\w>.])((?:[A-Za-z_]\w*(?:->|\.))*(?:Get[A-Z]\w*|WorldSpaceCenter|EyePosition|EyeAngles|'
                     r'BodyTarget|LocalEyeAngles))\(\s*\)')
    found = collections.defaultdict(list)
    for k in range(a + 1, b):
        for g in grx.finditer(code(lines[k])):
            found[g.group(0)].append(k)
    hn = 0
    for expr, ks in found.items():
        if len(ks) < 2 or expr.startswith(('GetClassname', 'GetDebugName')):
            continue
        k0 = ks[0]
        ind = indent(lines[k0])
        if re.match(r'^\s*(else\b|case\b|default\b)', lines[k0]):
            continue
        scope_end = next((n for n in range(k0 + 1, b + 1) if code(lines[n]).strip() and len(indent(lines[n])) < len(ind)), b)
        ks = [k for k in ks if k < scope_end]
        if len(ks) < 2:
            continue
        hn += 1
        var = 'hoisted%d' % hn
        for form, decl in (('ref', 'const auto &'), ('val', 'auto ')):
            new = [l.replace(expr, var) if k in ks else l for k, l in enumerate(lines[k0:scope_end], k0)]
            out.append(Edit(k0, scope_end, ['%s%s%s = %s;' % (ind, decl, var, expr)] + new,
                            'hoist.get%s:%d.%s' % (form, k0 + 1, re.sub(r'\W', '', expr)[:24])))
    return out


CTRL = re.compile(r'^(return|break|continue|goto|case|default|if|for|while|else|do|switch)\b')


DECLISH = re.compile(r'^(const\s+)?[A-Za-z_][\w:]*\b(\s*<[^;]*>)?(\s+|\s*[*&]+\s*)[A-Za-z_]\w*\s*[\[;,=(]')


def simple_stmt(line):
    c = code(line).strip()
    if DECLISH.match(c) and c.split()[0] not in ('return', 'delete', 'throw', 'goto'):
        return False
    return (c.endswith(';') and not CTRL.match(c) and '{' not in c and '}' not in c and not decl_at(line)
            and c.count('(') == c.count(')'))


def x_order(lines, head, a, b):
    """swap two adjacent single-line statements (expression statements, not declarations or control flow;
    one blank line between them is kept)"""
    out = []
    for k in range(a + 1, b - 1):
        if not simple_stmt(lines[k]):
            continue
        n = k + 1 if code(lines[k + 1]).strip() else k + 2
        if n < b and simple_stmt(lines[n]) and indent(lines[n]) == indent(lines[k]) and code(lines[k]) != code(lines[n]):
            out.append(Edit(k, n + 1, [lines[n]] + lines[k + 1:n] + [lines[k]], 'order:%d' % (k + 1)))
    return out


# in priority order: sweep.py's --max takes sites round robin in this order
TRANSFORMS = collections.OrderedDict([
    ('nest', x_nest), ('ret', x_ret), ('order', x_order), ('swapcmp', x_swapcmp), ('incr', x_incr),
    ('fn', x_fn), ('brk', x_brk), ('hoist', x_hoist), ('swapar', x_swapar),
])


def flatten(e):
    """an item may be one Edit or a tuple of Edits that belong together"""
    return [e] if isinstance(e, Edit) else list(e)


def label(e):
    return flatten(e)[0].label


def sites(lines, spec, families=None):
    head, a, b = find_method(lines, spec)
    active = server_active(lines)
    out = []
    for fam, f in TRANSFORMS.items():
        if families and fam not in families:
            continue
        for it in f(lines, head, a, b):
            # never edit lines inside #ifdef CLIENT_DLL blocks or preprocessor directives
            ok = True
            for e in flatten(it):
                lo, hi = e.a, max(e.b, e.a + 1)
                if any(not active[k] or lines[k].lstrip().startswith('#') for k in range(lo, min(hi, len(lines)))):
                    ok = False
                    break
            if ok:
                out.append(it)
    return (head, a, b), out


def overlaps(e1, e2):
    """two inserts at the same line don't conflict; an insert conflicts with an edit strictly around it"""
    for x in flatten(e1):
        for y in flatten(e2):
            if x.a < y.b and y.a < x.b:
                return True
            if x.a == x.b and y.a < x.a < y.b or y.a == y.b and x.a < y.a < x.b:
                return True
    return False


LINEDIR = re.compile(r'^\s*#\s*line\s+(\d+)')


def tag(lines):
    """[(text, logical line number)] for apply_tagged/render; the file's own '#line N' lines set the numbering"""
    out, cur = [], 1
    for l in lines:
        m = LINEDIR.match(l)
        if m:
            out.append((l, None))
            cur = int(m.group(1))
            continue
        out.append((l, cur))
        cur += 1
    return out


def apply_tagged(tagged, items):
    """apply edits (non-overlapping) to tagged lines; new lines carry no original number"""
    es = sorted((e for it in items for e in flatten(it)), key=lambda e: (e.a, e.b), reverse=True)
    out = list(tagged)
    for e in es:
        out[e.a:e.b] = [(l, None) for l in e.lines]
    return out


def render(tagged, path=None):
    """text lines; with path, '#line' directives give every original line its original number and file"""
    if not path:
        return [t for t, _ in tagged]
    out, cur = ['#line 1 "%s"' % path], 1
    for t, o in tagged:
        if o is not None and o != cur:
            out.append('#line %d "%s"' % (o, path))
            cur = o
        out.append(t)
        m = LINEDIR.match(t)
        cur = int(m.group(1)) if m else cur + 1
    return out


def apply(lines, items, path=None):
    """apply edits (non-overlapping) to the file; with path, '#line' directives keep later line numbers"""
    return render(apply_tagged(tag(lines), items), path)


def main():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument('src')
    ap.add_argument('spec')
    ap.add_argument('-t', default='')
    ap.add_argument('--show', help='print the edited body for labels containing this text')
    a = ap.parse_args()
    lines = open(a.src).read().split('\n')
    (h, s, e), items = sites(lines, a.spec, set(a.t.split(',')) - {''} or None)
    print('%s: lines %d-%d, %d sites' % (a.spec, h + 1, e + 1, len(items)))
    for it in items:
        print('  ', label(it))
        if a.show and a.show in label(it):
            new = apply(lines, [it])
            d = len(new) - len(lines)
            for l in new[h:e + 1 + d]:
                print('      |', l)


if __name__ == '__main__':
    main()

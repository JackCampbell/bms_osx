"""Name keys shared by the retail and leak sides.

qual('CUtlVector<int, CUtlMemory<int, int> >::AddToTail(int const&)') -> 'CUtlVector::AddToTail'
cls(...) -> 'CUtlVector'
"""
import re

_CLONE = re.compile(r'( \[clone [^\]]*\])+$')
_OPS = ('operator<<=', 'operator>>=', 'operator<<', 'operator>>', 'operator<=', 'operator>=', 'operator<',
        'operator>', 'operator->*', 'operator->', 'operator()', 'operator[]')


def _strip_templates(s):
    out, depth, i = [], 0, 0
    while i < len(s):
        hit = None
        if depth == 0:
            for op in _OPS:
                if s.startswith(op, i):
                    hit = op
                    break
        if hit:
            out.append(hit)
            i += len(hit)
            continue
        c = s[i]
        if c == '<':
            depth += 1
        elif c == '>':
            depth = max(0, depth - 1)
        elif depth == 0:
            out.append(c)
        i += 1
    return ''.join(out)


def _params_start(s):
    """Index of the '(' opening the outermost trailing parameter list, or -1."""
    s2 = s.rstrip()
    for q in (' const', ' volatile', ' &&', ' &'):
        while s2.endswith(q):
            s2 = s2[:-len(q)].rstrip()
    if not s2.endswith(')'):
        return -1
    depth = 0
    for i in range(len(s2) - 1, -1, -1):
        c = s2[i]
        if c == ')':
            depth += 1
        elif c == '(':
            depth -= 1
            if depth == 0:
                if s2[max(0, i - 8):i] == 'operator':
                    continue
                return i
    return -1


def qual(dem):
    """Qualified function name without parameters, template arguments or return type."""
    if not dem:
        return dem
    s = _CLONE.sub('', dem)
    for pre in ('non-virtual thunk to ', 'virtual thunk to ', 'covariant return thunk to '):
        if s.startswith(pre):
            s = s[len(pre):]
    i = _params_start(s)
    if i > 0:
        s = s[:i]
    s = _strip_templates(s).strip()
    s = s.replace('(anonymous namespace)', '{anon}')
    # drop a return type (template function instantiations): last top-level space-separated token
    depth = 0
    cut = 0
    for k, c in enumerate(s):
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        elif c == ' ' and depth == 0:
            rest = s[k + 1:]
            if not s[:k].endswith('operator') and not rest.startswith(('new', 'delete')):
                cut = k + 1
    s = s[cut:].replace('{anon}', '(anonymous namespace)')
    return s


def cls(q):
    """Enclosing scope of a qualified name ('' for free functions)."""
    if not q:
        return ''
    depth, last = 0, -1
    for k in range(len(q) - 1):
        c = q[k]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        elif depth == 0 and q[k:k + 2] == '::':
            last = k
    return q[:last] if last >= 0 else ''


def leaf(q):
    c = cls(q)
    return q[len(c) + 2:] if c else q


if __name__ == '__main__':
    for t in ['CUtlVector<int, CUtlMemory<int, int> >::AddToTail(int const&)',
              'void V_swap<int>(int&, int&)', 'CFoo::operator<(CFoo const&) const',
              '(anonymous namespace)::Bar::baz(int)', 'operator new(unsigned int)',
              'CUtlRBTree<A, B>::operator=(CUtlRBTree<A, B> const&) [clone .part.3]',
              'CBaseFileSystem::FindFirst(char const*, int*)::{lambda()#1}::operator()() const',
              'bool (*CFoo::GetFn())(int)']:
        print(t, '->', qual(t), '|', cls(qual(t)))

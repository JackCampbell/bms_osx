#!/usr/bin/env python3
"""Keep a file's line numbering on Linux (OSX undefined) equal to the base revision's, as lane bms-r12-flicker did with
#line: every line of the base keeps its number in the Linux view, so the i386 objects (DWARF included) stay
byte-identical. #line directives go only into Linux-only groups (#else of an added #ifdef OSX), so the Mac build keeps
its natural numbering.

usage: osx_lines.py <base file> <file> [--check]
Every added block must be '#ifdef OSX ... [#else <base lines>] #endif'. Blank lines added next to a block move into
its OSX part. --check only reports base lines whose Linux line number differs.
"""
import difflib
import re
import sys

LINE = re.compile(r'^\s*#line\s+\d+\s*$')


def linux_numbers(lines):
    """Number of each line as GCC sees it with OSX undefined (only #ifdef/#ifndef/#if/#else/#endif/#line tracked;
    a group is skipped when it is the OSX branch of '#ifdef OSX' or the else of '#ifndef OSX')."""
    out, stack, n = [], [], 1
    for text in lines:
        s = text.strip()
        active = all(stack)
        out.append(n if active else None)
        n += 1
        if re.match(r'#\s*ifdef\s+OSX\b', s):
            stack.append(False)
        elif re.match(r'#\s*ifndef\s+OSX\b', s):
            stack.append(True)
        elif re.match(r'#\s*if(n?def)?\b', s):
            stack.append(True)		# other conditionals: assume taken (numbering does not depend on them here)
        elif re.match(r'#\s*else\b', s):
            stack[-1] = not stack[-1]
        elif re.match(r'#\s*endif\b', s):
            stack.pop()
        elif LINE.match(text) and active:
            n = int(s.split()[1])
    return out


def mapping(base, new):
    sm = difflib.SequenceMatcher(None, base, new, autojunk=False)
    target = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(j2 - j1):
                target[j1 + k] = i1 + k + 1
        elif tag != 'insert':
            sys.exit('not a pure insertion: %s base %d-%d new %d-%d' % (tag, i1 + 1, i2, j1 + 1, j2))
    return target


def check(base, new):
    """Base lines that are compiled on Linux and whose Linux line number differs in the new file."""
    target = mapping(base, new)
    base_nums = linux_numbers(base)
    nums = linux_numbers(new)
    return [(j + 1, base_nums[t - 1], nums[j]) for j, t in sorted(target.items())
            if base_nums[t - 1] is not None and nums[j] != base_nums[t - 1]]


def fix(base, new):
    # Drop #line directives added by an earlier run (the base's own stay).
    target = mapping(base, new)
    new = [l for j, l in enumerate(new) if j in target or not LINE.match(l)]
    # Move blank lines added outside a block into it, so that only base lines and directives are visible on Linux.
    target = mapping(base, new)
    added = [j not in target for j in range(len(new))]
    out = []
    j = 0
    while j < len(new):
        if added[j] and not new[j].strip():
            # an added blank line: attach it to the nearest added '#ifdef OSX' block after it in this run, else before
            k = j
            while k < len(new) and added[k] and not new[k].strip():
                k += 1
            if k < len(new) and added[k] and new[k].strip().startswith('#ifdef OSX'):
                out.append(new[k])
                out.extend(new[j:k])
                j = k + 1
                continue
            # trailing blanks after an added '#endif': put them before that block's #else or #endif
            m = len(out) - 1
            if m >= 0 and out[m].strip().startswith('#endif'):
                depth, p = 0, m
                while p >= 0:
                    s = out[p].strip()
                    if s.startswith('#endif'):
                        depth += 1
                    elif s.startswith('#if'):
                        depth -= 1
                        if depth == 0:
                            break
                    elif s.startswith('#else') and depth == 1:
                        m = p
                        break
                    p -= 1
                out[m:m] = new[j:k]
                j = k
                continue
        out.append(new[j])
        j += 1
    new = out
    # Insert #line directives, re-checking after each until the Linux view numbers every base line as the base does.
    for _ in range(200):
        bad = check(base, new)
        if not bad:
            return new
        j, want, have = bad[0]
        j -= 1
        prev = new[j - 1].strip() if j > 0 else ''
        if prev.startswith('#else'):
            new.insert(j, '#line %d\n' % want)
        elif prev.startswith('#endif'):
            # close the block's Linux part with a #line (adding an #else if the block has none)
            depth, p, has_else = 0, j - 1, False
            while p >= 0:
                s = new[p].strip()
                if s.startswith('#endif'):
                    depth += 1
                elif s.startswith('#if'):
                    depth -= 1
                    if depth == 0:
                        break
                elif s.startswith('#else') and depth == 1:
                    has_else = True
                p -= 1
            if not new[p].strip().startswith('#ifdef OSX'):
                sys.exit('line %d: the block before it is not #ifdef OSX' % (j + 1))
            new[j - 1:j - 1] = (['#else\n'] if not has_else else []) + ['#line %d\n' % (want - 1)]
        else:
            sys.exit('line %d (base %d, Linux %s): no place for a #line before it' % (j + 1, want, have))
    sys.exit('did not converge')


def read(path):
    """Lines split at '\\n' only (str.splitlines also splits at form feeds and other separators), bytes kept."""
    text = open(path, encoding='utf-8', errors='surrogateescape', newline='').read()
    parts = text.split('\n')
    lines = [l + '\n' for l in parts[:-1]]
    return lines + ([parts[-1]] if parts[-1] else [])


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    base = read(sys.argv[1])
    path = sys.argv[2]
    new = read(path)
    if '--check' in sys.argv:
        bad = check(base, new)
        print('%s: %d base lines renumbered on Linux' % (path, len(bad)), bad[:5])
        sys.exit(1 if bad else 0)
    fixed = fix(base, new)
    open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(''.join(fixed))
    print('%s: Linux numbering matches the base (%d #line directives)' % (path, sum(1 for l in fixed if LINE.match(l))))


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""What the compiler sees of a source file when the given macros are set or unset.

usage: linux_view.py OLD_REV NEW_REV|- file [file ...]

Compares OLD_REV's file with NEW_REV's ('-' = working tree) after unifdef(1) resolved
PLATFORM_64BITS and OSX, applying #line directives: the Linux i386 view (both unset) as
(line number, text) pairs, so equal output means equal tokens on equal lines; and the 64-bit
macOS view (both set) as text only. Blank lines and pure // comment lines are ignored."""
import re, subprocess, sys

UNSET = ['-UPLATFORM_64BITS', '-UOSX']
SET = ['-DPLATFORM_64BITS', '-DOSX']


def view(text, macros):
    out = subprocess.run(['unifdef', '-b'] + macros, input=text, capture_output=True)
    if out.returncode > 1:
        sys.exit('unifdef failed: %s' % out.stderr.decode())
    rows, number = [], 1
    for line in out.stdout.decode('latin-1').splitlines():
        directive = re.match(r'\s*#\s*line\s+(\d+)', line)
        if directive:
            number = int(directive.group(1))
            continue
        if line.strip() and not line.strip().startswith('//'):
            rows.append((number, line.rstrip()))
        number += 1
    return rows


def read(rev, path):
    if rev == '-':
        return open(path, 'rb').read()
    return subprocess.check_output(['git', 'show', '%s:%s' % (rev, path)])


def main():
    old, new, files = sys.argv[1], sys.argv[2], sys.argv[3:]
    bad = 0
    for path in files:
        a, b = read(old, path), read(new, path)
        linux = view(a, UNSET) == view(b, UNSET)
        mac = [t for _, t in view(a, SET)] == [t for _, t in view(b, SET)]
        print('%-32s %s..%s  i386 view (text and line numbers) %s; 64-bit view (text) %s' % (
            path, old, new, 'same' if linux else 'DIFFERS', 'same' if mac else 'differs'))
        bad += not linux
    return bad


if __name__ == '__main__':
    sys.exit(main())

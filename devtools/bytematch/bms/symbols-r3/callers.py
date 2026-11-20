"""Which lane scripts get fnmatch_named.py's metric, and which decide "exact" themselves.

For every script under devtools/bytematch/bms/<dir>/ on any bms-* branch, take the version on the lane's own
branch (bms-<dir>, or its latest -rN), else the branch that changed it last, and classify it:
  own      imports matcher helpers (linux/fnmatch_named.py or a lane copy) and calls masked_eq() itself:
           bypasses the target and literal checks; switch to fnmatch_named.strict_exact()
  copy     carries its own copy of the matcher (defines masked_eq/obj_functions): bypasses both checks
  wrapper  shell script that runs a lane copy of the matcher: bypasses both checks
  cli      runs linux/fnmatch_named.py: gets the default checks; --linked auto finds the module the build
           left in the object dir when it is no older than the objects
  json     reads fnmatch_named.py result JSON (gets whatever the producing run used)
  diag     imports helpers for display only
Scripts that pass --no-check-targets, --no-check-literals or --linked are flagged.

usage: python callers.py > callers.md"""
import collections, os, re, subprocess, sys

SELF = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))
SKIP = re.compile(r'^devtools/bytematch/bms/(linux|symbols|symbols-r3)/')
PURPOSE = re.compile(r'(tumatch|lane|report|match|meas|metric|cov|summ|scan|check|sweep|regress|cb)\w*\.(py|sh)$')


def git(*a):
    return subprocess.run(['git', '-C', SELF] + list(a), capture_output=True, text=True).stdout


def owner_branch(path, branches):
    d = path.split('/')[3]
    cands = [b for b in branches if b == f'bms-{d}' or re.fullmatch(rf'bms-{re.escape(d)}-r\d+', b)]
    return max(cands, key=lambda b: int(b.rsplit('-r', 1)[1]) if re.search(r'-r\d+$', b) else 0) if cands else None


def classify(path, text, local_copies):
    if re.search(r'^\s*def (masked_eq|obj_functions)\b', text, re.M):
        return 'copy'
    if path.endswith('.sh'):
        if re.search(r'linux/fnmatch_named\.py|\$RB/fnmatch_named\.py|\$M\b', text) and 'linux' in text:
            return 'cli'
        if os.path.dirname(path) in local_copies or 'fnmatch_client' in text:
            return 'wrapper'
        return 'cli' if 'fnmatch_named' in text else 'diag'
    if re.search(r'\bmasked_eq\s*\(', text) and not re.search(r'\bstrict_exact\s*\(', text):
        return 'own'
    if 'subprocess' in text and 'fnmatch_named.py' in text:
        return 'cli'
    if 'fnmatch_named.py' in text and not re.search(r'^\s*(from|import) fnmatch', text, re.M):
        return 'json'
    return 'diag'


def main():
    branches = git('for-each-ref', '--format=%(refname:short)', 'refs/heads/bms-*').split()
    where = collections.defaultdict(set)
    for b in branches:
        for line in git('grep', '-l', '-E', r'fnmatch_named|fnmatch_client|masked_eq', b, '--',
                        'devtools/bytematch/bms/*.py', 'devtools/bytematch/bms/*.sh').splitlines():
            path = line.split(':', 1)[1]
            if not SKIP.match(path):
                where[path].add(b)
    pick = {}
    for path, bs in where.items():
        ob = owner_branch(path, branches)
        if ob in bs:
            pick[path] = ob
        else:
            pick[path] = max(bs, key=lambda b: int(git('log', '-1', '--format=%ct', b, '--', path).strip() or 0))
    texts = {p: git('show', f'{b}:{p}') for p, b in pick.items()}
    local_copies = {os.path.dirname(p) for p, t in texts.items()
                    if p.endswith('/fnmatch_named.py') and re.search(r'^\s*def masked_eq\b', t, re.M)}
    rows = collections.defaultdict(list)
    for path in sorted(pick):
        t = texts[path]
        flags = [f for f in ('--no-check-targets', '--no-check-literals', '--linked') if f in t]
        cls = classify(path, t, local_copies)
        rows[cls].append((path, pick[path], flags))
    print('| class | script | taken from | metric script? | flags |')
    print('|---|---|---|---|---|')
    for cls in ('own', 'copy', 'wrapper', 'cli'):
        for path, b, flags in rows[cls]:
            short = path.replace('devtools/bytematch/bms/', '')
            print(f"| {cls} | `{short}` | `{b}` | {'yes' if PURPOSE.search(short) else ''} | {' '.join(flags)} |")
    print(f"\n{sum(len(v) for v in rows.values())} scripts: " + ', '.join(f'{k} {len(v)}' for k, v in sorted(rows.items())),
          file=sys.stderr)


if __name__ == '__main__':
    main()

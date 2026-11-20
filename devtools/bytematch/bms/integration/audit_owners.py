#!/usr/bin/env python3
"""List merged paths whose content differs from the owning lane's branch.

usage: audit_owners.py BASE [REV]     (REV default HEAD; paths changed in BASE..REV)
Prints owner, path, and whether the path is missing on the owner branch. Paths owned by
devtools/requests/unowned are skipped.
"""
import subprocess
import sys

from owner import owner


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True).stdout


def blob(rev, path):
    return git("rev-parse", "--verify", "-q", f"{rev}:{path}").strip() or None


def main():
    base = sys.argv[1]
    rev = sys.argv[2] if len(sys.argv) > 2 else "HEAD"
    paths = git("diff", "--name-only", f"{base}..{rev}").split()
    n = 0
    for p in paths:
        o = owner(p)
        branch = o.split()[0]
        if not branch.startswith("bms-") or branch in ("bms-build", "bms-int-3", "bms-symbols"):
            continue
        ours, theirs = blob(rev, p), blob(branch, p)
        if ours != theirs:
            n += 1
            state = "missing-on-owner" if theirs is None else ("deleted-here" if ours is None else "differs")
            print(f"{branch}\t{state}\t{p}\t{o}")
    print(f"# {n} of {len(paths)} changed paths differ from the owner's branch", file=sys.stderr)


if __name__ == "__main__":
    main()

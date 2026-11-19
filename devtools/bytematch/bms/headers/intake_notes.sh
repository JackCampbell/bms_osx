#!/usr/bin/env bash
# List request notes (.md) on every bms-* branch that mention the headers lane and whose
# name isn't in CHANGES.md or seen.txt yet: <blob> <note> <first branch>
cd "$(git rev-parse --show-toplevel)" || exit 1
here=devtools/bytematch/bms/headers
for b in $(git branch --format='%(refname:short)' --list 'bms-*'); do
  git ls-tree -r "$b" devtools/bytematch/bms/requests/ 2>/dev/null | while read -r _ _ blob path; do
    n=$(basename "$path")
    [[ $n == *.md && $n != headers-* ]] || continue
    git cat-file -p "$blob" | grep -q -i -E 'bms-headers|headers-r2|headers lane|public/|common/' || continue
    grep -q -F "${n%.md}" "$here/CHANGES.md" "$here/seen.txt" && continue
    echo "$blob $n $b"
  done
done | sort -u -k1,1

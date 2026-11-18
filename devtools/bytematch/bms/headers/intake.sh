#!/usr/bin/env bash
# List request patches on every bms-* branch that touch public/ or common/
# (outside the tier directories), one line per distinct blob:
#   <blob> <patch name> <seen-in-CHANGES|NEW> <branches...>
# A patch name already recorded in CHANGES.md can still be NEW content when
# its blob differs from the one recorded in seen.txt next to this script.
# Usage: intake.sh [--all]   (default: hide blobs listed in seen.txt)
cd "$(git rev-parse --show-toplevel)" || exit 1
here=devtools/bytematch/bms/headers
seen=$here/seen.txt
touch "$seen"
declare -A branches name
for b in $(git branch --format='%(refname:short)' --list 'bms-*'); do
  while read -r _ _ blob path; do
    [[ $path == *.patch ]] || continue
    [[ ${path##*/} == headers-* ]] && continue
    branches[$blob]+=" $b"
    name[$blob]=${path##*/}
  done < <(git ls-tree -r $b devtools/bytematch/bms/requests/ 2>/dev/null)
done
for blob in "${!branches[@]}"; do
  [[ $1 != --all ]] && grep -q "^$blob" "$seen" && continue
  files=$(git cat-file -p $blob | sed -n 's|^+++ b/||p' | awk '{print $1}')
  mine=$(echo "$files" | grep -E '^(public|common)/' | grep -vE '^public/(tier0|tier1|mathlib|vstdlib)/')
  [[ -z $mine ]] && continue
  n=${name[$blob]}
  if grep -q -- "${n%.patch}" $here/CHANGES.md; then tag=in-CHANGES; else tag=NEW; fi
  sel=(--exclude='public/tier0/*' --exclude='public/tier1/*' --exclude='public/mathlib/*'
       --exclude='public/vstdlib/*' --include='public/*' --include='common/*')
  if git cat-file -p $blob | git apply --check -R "${sel[@]}" 2>/dev/null; then st=applied
  elif git cat-file -p $blob | git apply --check "${sel[@]}" 2>/dev/null; then st=applicable
  else st=conflict; fi
  echo "$blob $n $tag $st$(echo ${branches[$blob]} | tr ' ' '\n' | sort -u | head -4 | tr '\n' ' ' | sed 's/^/ /')"
  echo "$mine" | sed 's/^/    /'
done

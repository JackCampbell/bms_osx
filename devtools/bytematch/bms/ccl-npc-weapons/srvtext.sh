#!/bin/bash
# Check that client-only edits leave the server's text unchanged: compares `unifdef -UCLIENT_DLL`
# of each file at REV (default HEAD) with the working tree, ignoring blank lines.
# usage: srvtext.sh [-r REV] FILE...
cd "$(dirname "$0")/../../../.." || exit 1
REV=HEAD
[ "$1" = -r ] && { REV=$2; shift 2; }
rc=0
for f in "$@"; do
  if diff -B <(git show "$REV:$f" | unifdef -UCLIENT_DLL) <(unifdef -UCLIENT_DLL "$f") >/dev/null; then
    echo "same  $f"
  else
    echo "DIFF  $f"; diff -B <(git show "$REV:$f" | unifdef -UCLIENT_DLL) <(unifdef -UCLIENT_DLL "$f") | head -20; rc=1
  fi
done
exit $rc

#!/bin/bash
# The Intel Mac test, run from this Mac: packs the x86_64 runtime of a staged build into the kit (make_kit.sh), copies
# it to the Intel Mac over ssh, runs run_test.sh there (the routes with OpenGL and Metal, hidden and muted: no focus,
# no sound, offline Steam stub, app 480, a private bundle identifier), and copies the results back.
# usage: intel_mac_test.sh <staged game folder with an x86_64 slice> <results folder> [scenarios...]
#   INTEL_HOST (wikiwoo@192.168.1.120), INTEL_CONTENT (the Intel Mac's Black Mesa folder; default: Steam's),
#   BSHIFT (its Blue Shift folder; default: the Workshop item next to the install).
set -euo pipefail
game=$1 results=$2; shift 2
host=${INTEL_HOST:-wikiwoo@192.168.1.120}
content=${INTEL_CONTENT:-'$HOME/Library/Application Support/Steam/steamapps/common/Black Mesa'}
here="$(cd "$(dirname "$0")" && pwd)"
ssh=(ssh -o BatchMode=yes -o ConnectTimeout=10 "$host")
"${ssh[@]}" true || { echo "$host does not answer" >&2; exit 1; }
"${ssh[@]}" "pgrep -x bms_osx" && { echo "a Black Mesa game runs on $host: not starting" >&2; exit 1; }
[ -e "$results" ] && { echo "$results exists" >&2; exit 1; }
mkdir -p "$results"
"$here/make_kit.sh" "$game" "$results/kit" > "$results/make_kit.log"
"${ssh[@]}" 'rm -rf bms-intel-kit'
rsync -a "$results/kit/" "$host:bms-intel-kit/"
"${ssh[@]}" "BSHIFT=${BSHIFT:-} bms-intel-kit/run_test.sh \"$content\" $*" 2>&1 | tee "$results/run.log" || true
rsync -a "$host:bms-intel-kit/evidence" "$host:bms-intel-kit/machine.txt" "$results/"
grep -h '^\(PASS\|FAIL\|SKIP\)' "$results/run.log" || true

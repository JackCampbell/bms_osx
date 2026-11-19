#!/bin/bash
# usage: fdc.sh <tu> <mangled>... : compile tu, print differing-line count per function
cd "$(dirname "$0")/../../../.."
tu=$1; shift
JOBS=1 devtools/bytematch/bms/cb-weapons2/cc.sh $tu 2>&1 | head -20
for m in "$@"; do
  n=$(devtools/bytematch/bms/cb-weapons2/fd.sh $tu "^$m\$" 3000 x 100000 2>&1 | grep -c '^\*')
  h=$(devtools/bytematch/bms/cb-weapons2/fd.sh $tu "^$m\$" 400 2>&1 | head -1)
  echo "$n  $h"
done

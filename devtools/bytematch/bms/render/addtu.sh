#!/bin/bash
# Add new shader sources to stdshader_dx9.vpc (after floattoscreen_vanilla.cpp) and regenerate the
# makefile. usage: addtu.sh file.cpp ...
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
V=$SRC/materialsystem/stdshaders/stdshader_dx9.vpc
for f in "$@"; do
  grep -q "\"$f\"" "$V" && continue
  python3 - "$V" "$f" <<'PY'
import sys
p, f = sys.argv[1], sys.argv[2]
s = open(p).read()
anchor = '\t\t$File\t"floattoscreen_vanilla.cpp"\n'
s = s.replace(anchor, anchor + f'\t\t$File\t"{f}"\n', 1)
open(p, 'w').write(s)
PY
done
"$HERE/vpc.sh" stdshader_dx9

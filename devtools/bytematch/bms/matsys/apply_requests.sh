#!/bin/bash
# Apply the header changes this lane is measured with (owned by other lanes) to the work tree.
# bms-libs' CS:GO IAppSystem patches come from that branch until the coordinator merges them.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
for p in libs-iappsystem.patch libs-tier1-appsystem.patch libs-tier1-convar.patch; do
  if [ -f devtools/bytematch/bms/requests/$p ]; then cat devtools/bytematch/bms/requests/$p
  else git show bms-libs:devtools/bytematch/bms/requests/$p; fi | sed -n '/^diff/,$p' | git apply
done
# bms-tier commits (until merged): no RAD Telemetry on Linux; TF2-era utlrbtree.h + signed IsIdxValid
git show 23142700 -- public/tier0/vprof_telemetry.h | git apply
git show 322a22b4 -- public/tier1/utlrbtree.h public/tier1/utlmemory.h | git apply
# bms-dedicated request: IFileSystem VPK slots. Its filesystem_passthru.h IAppSystem hunk duplicates
# libs-iappsystem.patch, so only the hunks not yet present are applied.
git show bms-dedicated:devtools/bytematch/bms/requests/dedicated-ifilesystem-vpk.patch | python3 -c '
import re, sys
text = sys.stdin.read()
out = []
for f in re.split(r"(?m)^(?=diff --git )", text):
    if not f:
        continue
    head, *hunks = re.split(r"(?m)^(?=@@ )", f)
    path = re.search(r"(?m)^\+\+\+ b/(\S+)", head).group(1)
    cur = open(path).read()
    keep = [h for h in hunks if not all(l[1:] in cur for l in h.splitlines() if l.startswith("+"))]
    if keep:
        out.append(head + "".join(keep))
sys.stdout.write("".join(out))' | git apply --recount
git apply devtools/bytematch/bms/requests/matsys-headers.patch devtools/bytematch/bms/requests/matsys-bitmap.patch \
  devtools/bytematch/bms/requests/matsys-icvar.patch
# bms-libs request on top of matsys-headers.patch: FlashlightState_t ortho fields, fourth LightState_t bool
git show bms-libs:devtools/bytematch/bms/requests/libs-shaderapi.patch | sed -n '/^--- a\//,$p' | git apply

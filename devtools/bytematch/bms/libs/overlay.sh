#!/bin/bash
# Rebuild the local (never committed) header overlay that bms-libs measures with:
# the other lanes' header work at their branch heads, then bms-libs' own request patches.
# Writes files with `git show > file` and plain `git apply`, so nothing is staged.
# usage: overlay.sh            (from anywhere inside the checkout)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
REQ=devtools/bytematch/bms/requests

# start from the committed public/ tree
git diff --name-only -- public | xargs -r git checkout --
rm -f public/tier1/exprevaluator.h public/interfaces/interfaces.h

take() {  # take <branch> <path>...
  local b=$1; shift
  for p in "$@"; do mkdir -p "$(dirname "$p")"; git show "$b:$p" > "$p"; done
}

# bms-headers: CS:GO IAppSystem and friends
take bms-headers public/appframework/IAppSystem.h public/appframework/IAppSystemGroup.h public/const.h \
  public/filesystem_passthru.h public/tier2/tier2.h public/tier2/tier2dm.h public/tier3/tier3.h \
  public/tier3/tier3dm.h

# bms-tier: tier0/tier1 headers and the CS:GO interfaces library header
take bms-tier public/tier0/vprof_telemetry.h public/tier1/tier1.h public/tier1/utlmemory.h \
  public/tier1/utlrbtree.h public/tier1/exprevaluator.h public/interfaces/interfaces.h \
  public/vstdlib/IKeyValuesSystem.h
git show bms-headers:$REQ/headers-appsystem-tier1.patch | git apply
git show bms-tier:$REQ/tier-icvar-cvar-linkage.patch | git apply

# bms-matsys: material system and shader API interfaces
git show bms-matsys:$REQ/matsys-headers.patch | git apply

# bms-dedicated: IFileSystem VPK slots (its IAppSystem pass-through hunk is already in bms-headers')
git show bms-dedicated:$REQ/dedicated-ifilesystem-vpk.patch | python3 -c '
import re, sys
p = sys.stdin.read()
p = re.sub(r"@@ -92,6 \+92,9 @@.*?(?=\n@@ )", "", p, flags=re.S)
sys.stdout.write(p.replace("\n\n@@", "\n@@"))' | git apply

# bms-libs requests not covered above
for p in libs-tier1-convar libs-scenefilecache libs-soundemitter libs-idatacache libs-shaderapi libs-istudiorender; do
  git apply "$REQ/$p.patch"
done
git diff --stat -- public | tail -1

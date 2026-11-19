#!/bin/bash
# Regenerate the VPC makefiles (linux/gen_makefiles.sh, containers named by bin/docker) and restore every
# makefile's previous mtime, so a $File list change only builds the new TUs instead of every object.
# usage: gbm_regen.sh
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
cd "$L"
TS=$(mktemp "$L/obj_logs/mak_mtimes.XXXXXX")
python3 - "$TS" <<'EOF'
import glob, json, os, sys
json.dump({p: os.stat(p).st_mtime for p in glob.glob('**/*_linux32*.mak', recursive=True)}, open(sys.argv[1], 'w'))
EOF
PATH=$HERE/bin:$PATH GBM_TAG=vpc "$L/devtools/bytematch/bms/linux/gen_makefiles.sh" | tail -3
python3 "$L/devtools/bytematch/bms/ui/gameui2_mak.py" > /dev/null
python3 - "$TS" <<'EOF'
import json, os, sys
for p, t in json.load(open(sys.argv[1])).items():
    if os.path.exists(p):
        os.utime(p, (t, t))
EOF
rm -f "$TS"
grep -c 'BlackMesa/' gameui/GameUI_linux32.mak

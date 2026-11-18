#!/bin/sh
# Regenerate everything under this directory from the retail Linux binaries.
#   DEPOT   retail Linux depot root (362892/26713286)
#   RAW     scratch dir for raw extraction output (large)
#   SDK     source-sdk-2013 checkout (diffs use revision 0d8dceea)
#   LEAK    2018 hl2_src tree (only used to tell Valve classes from Crowbar ones)
set -e
cd "$(dirname "$0")"
DEPOT=${DEPOT:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286}
RAW=${RAW:-/Volumes/Storage/sco/bms-survey/datatables-scratch}
SDK=${SDK:-/Volumes/Storage/sco/source-sdk-2013}
LEAK=${LEAK:-/Users/yashsingh/p/sco/source-engine-2018-hl2_src}
mkdir -p "$RAW/sdk"
git -C "$SDK" archive 0d8dceea mp/src/game mp/src/public | tar -x -C "$RAW/sdk"
for m in bms/bin/server_srv bms/bin/server bms/bin/client bin/engine bin/engine_srv; do
	python3 extract.py "$DEPOT/$m.so" "$RAW/$(basename $m).json" > "$RAW/$(basename $m).log" 2>&1 &
done
wait
cat "$RAW"/*.log
python3 postprocess.py "$RAW" json "$RAW/sdk/mp/src/game"
python3 cppgen.py json cpp
python3 sdkdiff.py json "$RAW/sdk/mp/src" "$LEAK" diff

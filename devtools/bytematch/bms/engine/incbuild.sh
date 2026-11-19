#!/bin/bash
# Incremental engine_srv build: copy engine/obj_<from> to obj_<to> (timestamps kept), point the
# .P dependency targets at the new directory so header changes rebuild their TUs, then build.
# usage: [MAK=engine_linux32.mak] incbuild.sh <from> <to>   (JOBS default 5; MAK default the _srv makefile)
cd "$(dirname "$0")/../../../.."
F=$1; T=$2
rm -rf engine/obj_$T && cp -Rp engine/obj_$F engine/obj_$T
for p in engine/obj_$T/*.P; do
  sed -i '' -e "s#^obj_[A-Za-z0-9_]*/#obj_$T/#" "$p" && touch -r "engine/obj_$F/$(basename "$p")" "$p"
done
JOBS=${JOBS:-5} devtools/bytematch/bms/linux/build_batch.sh "$T" engine:${MAK:-engine_linux32_srv.mak}
grep -cE '^echo "-(-|P)-- ' "obj_logs/build_engine_$T.log" | sed 's/^/recompiled TUs: /'
grep -E 'error:' "obj_logs/build_engine_$T.log" | sed 's|/workspace/src/||' | sort -u | head -${ERRS:-40}

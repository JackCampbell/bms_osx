#!/bin/bash
# Incremental engine_srv build: copy engine/obj_<from> to obj_<to> (timestamps kept), point the
# .P dependency targets at the new directory so header changes rebuild their TUs, then build.
# usage: incbuild.sh <from> <to>   (JOBS default 5)
cd "$(dirname "$0")/../../../.."
F=$1; T=$2
rm -rf engine/obj_$T && cp -Rp engine/obj_$F engine/obj_$T
for p in engine/obj_$T/*.P; do
  sed -i '' -e "s#^obj_[A-Za-z0-9_]*/#obj_$T/#" "$p" && touch -r "engine/obj_$F/$(basename "$p")" "$p"
done
JOBS=${JOBS:-5} devtools/bytematch/bms/linux/build_batch.sh "$T" engine:engine_linux32_srv.mak
grep -c '^echo "---- ' "obj_logs/build_engine_$T.log" | sed 's/^/recompiled TUs: /'
grep -E 'error:' "obj_logs/build_engine_$T.log" | sed 's|/workspace/src/||' | sort -u | head -${ERRS:-40}

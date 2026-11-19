#!/bin/bash
# Match the lane's _srv modules from any tree's build variant: each module's own objects, and the
# module with the static libraries it links (tier1, interfaces, mathlib, tier2, tier3, appframework,
# vpklib, bitmap; whichever the variant has). Results in obj_logs/res/<label>_{own,all}_<module>.json.
# usage: modmeas.sh <label> <tree> <variant objdir suffix, e.g. tfr1_srv> [base label]
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
L=$1; T=$2; V=$3; B=${4:-}
D=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin
PY=$SRC/devtools/bytematch/.venv-bms/bin/python
FN="$PY $SRC/devtools/bytematch/bms/linux/fnmatch_named.py --quiet --no-search"
RES=$SRC/obj_logs/res; mkdir -p "$RES"
libs=""
for p in tier1 interfaces mathlib tier2 tier3 appframework vpklib bitmap; do
  [ -d "$T/$p/obj_$V" ] && libs="$libs $T/$p/obj_$V"
done
mods=(datacache_srv:datacache studiorender_srv:studiorender soundemittersystem_srv:soundemittersystem
      scenefilecache_srv:scenefilecache shaderapiempty_srv:materialsystem/shaderapiempty
      dedicated_srv:dedicated libtier0_srv:tier0 libvstdlib_srv:vstdlib)
names=()
for mp in "${mods[@]}"; do
  m=${mp%%:*}; p=${mp#*:}
  [ -d "$T/$p/obj_$V" ] || continue
  $FN --json "$RES/${L}_own_$m.json" "$D/$m.so" "$T/$p/obj_$V" > /dev/null &
  [ "$m" = libtier0_srv ] || $FN --json "$RES/${L}_all_$m.json" "$D/$m.so" "$T/$p/obj_$V" $libs > /dev/null &
  names+=("$m")
  wait
done
cd "$RES"
for k in own all; do
  files=()
  for n in "${names[@]}"; do
    [ -f "${L}_${k}_$n.json" ] || continue
    [ -n "$B" ] && [ -f "${B}_${k}_$n.json" ] && files+=("${B}_${k}_$n.json")
    files+=("${L}_${k}_$n.json")
  done
  echo "== $k"; "$PY" "$SRC/devtools/bytematch/bms/linux/summarize.py" "${files[@]}"
done
if [ -n "$B" ]; then
  for n in "${names[@]}"; do
    [ -f "${B}_own_$n.json" ] && echo "-- $n own: $("$PY" "$HERE/regress.py" "${B}_own_$n.json" "${L}_own_$n.json" | head -1)"
  done
fi

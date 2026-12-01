#!/bin/bash
# Integration 34 (lane bms-r12-occrace): Linux i386 proof for the Linux-compiled files this lane edits
# (materialsystem/occlusionquerymgr.{h,cpp}, materialsystem/cmaterialsystem.cpp; OSX-only changes): rebuild every integration 22 object whose dependency file names it, with the
# integrations' makefiles, image and flags (build_int22.sh, FASTAS=1, TARGET=objs), and compare each with integration
# 22's object byte for byte. The precompiled headers are kept in the page cache meanwhile (a busy USB drive
# stalls GCC on them). Container: --rm --cpus 2, named bms-r12-occrace-linux-*.
#   linux_proof.sh            (writes $OUT/objs, $OUT/logs, $OUT/result.txt)
set -euo pipefail
SRC=${SRC:-/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r12-occrace}
B=/Volumes/Expansion/mac-ports/blackmesa-work
OUT=${OUT:-/Volumes/Expansion/mac-ports/blackmesa-work/int34/linux}
REF=${REF:-$B/int22/objs}   # dependency lists (.P) of the objects to rebuild
CMP=${CMP:-$REF}            # the objects to compare with
PLAN=${PLAN:-$B/int22/int3-i3/plan.tsv}
MAKS=${MAKS:-$B/worktrees/bms-int-13}
HERE=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r12-occrace/devtools/bytematch/bms/linux
VAR=int3-i3
PATTERN='occlusionquerymgr\.(h|cpp)|cmaterialsystem\.cpp'
rm -rf "$OUT/objs" "$OUT/logs"; mkdir -p "$OUT/objs" "$OUT/logs"

# (project, makefile, suffix) per object directory, from integration 22's plan.
jobs=$OUT/jobs.tsv; : > "$jobs"
while IFS=$'\t' read -r project mak kind config output suffix flags; do
  case "$project" in ''|'#'*) continue ;; esac
  [ "$suffix" = - ] && suffix=
  dir="${project//\//_}_obj_${VAR}${suffix}"
  [ -d "$REF/$dir" ] || continue
  deps=$( { grep -lE "$PATTERN" "$REF/$dir"/*.P "$REF/$dir"/*.d 2>/dev/null || true; } | sed 's#.*/##; s#\.[Pd]$#.o#' | sort -u | tr '\n' ' ')
  [ -n "$deps" ] || continue
  if [ ! -f "$SRC/$project/$mak" ]; then cp "$MAKS/$project/$mak" "$SRC/$project/$mak"; fi   # generated, git-ignored
  mkdir -p "$OUT/objs/$dir"
  ln -sfn "$OUT/objs/$dir" "$SRC/$project/obj_${VAR}${suffix}"
  printf '%s\t%s\t%s\t%s\t%s\n' "$project" "$mak" "obj_${VAR}${suffix}" "$dir" "$deps" >> "$jobs"
done < "$PLAN"
echo "objects to rebuild: $(awk -F'\t' '{n+=split($5,a," ")} END{print n}' "$jobs") in $(wc -l < "$jobs" | tr -d ' ') object directories"

cat > "$OUT/in_image.sh" <<'EOF'
set -u
. /image_env.sh
printf 'include $(MAKEFILE_ARG)\n-include /tu_flags.mk\n' > /tmp/objs.mak
while IFS=$'\t' read -r project mak objdir dir deps; do
  targets=; for o in $deps; do targets="$targets ./$objdir/$o"; done
  cd "/workspace/src/$project"
  # shellcheck disable=SC2086
  make -f /tmp/objs.mak MAKEFILE_ARG=$mak $targets -k -j2 CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 BMS_MAK=$mak \
    CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=./$objdir ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" \
    BASE_CXXFLAGS=-std=gnu++11 GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize" \
    < /dev/null > "/out/logs/$dir.log" 2>&1
  echo "$dir rc=$?"
done < /out/jobs.tsv
EOF
# Keep materialsystem's precompiled headers cached (memory note "Linux PCH stall") until this script ends.
( while :; do cat "$B"/int22/objs/*materialsystem*/*.gch > /dev/null 2>&1; sleep 20; done ) &
warm=$!
trap 'kill $warm 2>/dev/null' EXIT
STANDINS=$B/build/standins
. "$HERE/standin_mounts.sh"
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r12-occrace-linux-$$" \
  -v "$SRC":/workspace/src -v "$OUT":/out -v "$OUT/objs:$OUT/objs" "${MOUNTS[@]}" \
  -v "$HERE/image_env.sh":/image_env.sh:ro -v "$HERE/tu_flags.mk":/tu_flags.mk:ro \
  -v "$B/int4/i386as":/i386as:ro -e COMPILER_PATH=/i386as \
  -e BMS_UI_INPUTS=/bms-ui -v "$B/int22/inputs:/bms-ui:ro" -v "$B/ui-r2/qt-5.9.9:/bms-ui/qt:ro" \
  -v "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib:/bms-ui/qt-lib:ro" \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0 bash /out/in_image.sh | tee "$OUT/logs/runs.txt"

# Compare with integration 22.
same=0; diff=0; missing=0; : > "$OUT/result.txt"
while IFS=$'\t' read -r project mak objdir dir deps; do
  for o in $deps; do
    if [ ! -f "$OUT/objs/$dir/$o" ]; then echo "missing $dir/$o" >> "$OUT/result.txt"; missing=$((missing+1))
    elif cmp -s "$OUT/objs/$dir/$o" "$CMP/$dir/$o"; then echo "same    $dir/$o" >> "$OUT/result.txt"; same=$((same+1))
    else echo "DIFFERS $dir/$o" >> "$OUT/result.txt"; diff=$((diff+1)); fi
  done
  rm -f "$SRC/$project/$objdir"      # the worktree symlink
done < "$jobs"
echo "byte-identical to $CMP: $same, different: $diff, missing: $missing" | tee -a "$OUT/result.txt"

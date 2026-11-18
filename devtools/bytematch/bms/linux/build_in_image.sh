#!/bin/bash
# Runs inside the scout image for build_tree.sh: builds every project of /out/plan.tsv in order.
# Env from build_tree.sh: VAR JOBS TARGET ARCH EXTRA.
set -u
. /image_env.sh
cat > /tmp/objs.mak <<'EOF'
include $(MAKEFILE_ARG)
objs: $(OBJS)
EOF
: > /out/logs/summary.tsv
while IFS=$'\t' read -r projdir mak conftype config output; do
  case "$projdir" in ''|'#'*) continue ;; esac
  suffix=; [ "$config" = srv ] && suffix=_srv
  objdir=./obj_${VAR}${suffix}
  log=/out/logs/$(echo "$projdir" | tr / _)__${mak%.mak}.log
  outvar=; [ "$conftype" = lib ] && outvar="OUTPUTFILE=$output"
  if [ "$TARGET" = objs ]; then mk="-f /tmp/objs.mak MAKEFILE_ARG=$mak objs"; else mk="-f $mak all"; fi
  cd "/workspace/src/$projdir" || continue
  start=$(date +%s)
  # shellcheck disable=SC2086
  make $mk -k -j"$JOBS" CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 \
    CC=gcc-4.8 CXX=g++-4.8 AR='ar crs' CCACHE= STEAM_RUNTIME_PATH=/usr \
    OBJ_DIR="$objdir" ARCH_FLAGS="$ARCH" GCC_ExtraCompilerFlags="$EXTRA" $outvar > "$log" 2>&1
  rc=$?
  nobj=$(ls "$objdir"/*.o 2>/dev/null | wc -l)
  nfail=$(grep -cE '^make: \*\*\* \[.*\.o\]' "$log")
  out=-
  if [ "$TARGET" != objs ]; then
    [ -e "$output" ] && out=ok || out=missing
  fi
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$projdir" "$mak" "$config" "$rc" "$nobj" "$nfail" \
    "$out" "$(( $(date +%s) - start ))" | tee -a /out/logs/summary.tsv
done < /out/plan.tsv

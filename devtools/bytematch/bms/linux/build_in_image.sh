#!/bin/bash
# Runs inside the scout image for build_tree.sh: builds every project of /out/plan.tsv in order.
# Env from build_tree.sh: VAR JOBS TARGET ARCH EXTRA STD.
set -u
. /image_env.sh
cat > /tmp/objs.mak <<'EOF'
include $(MAKEFILE_ARG)
-include /tu_flags.mk
objs: $(OBJS)
EOF
# Archives are recreated from scratch so members stay in VPC $File order (case-insensitively
# sorted, as retail's tier1/mathlib members are); `ar crs` on an existing archive would append
# new members at the end.
cat > /tmp/ar_fresh.sh <<'EOF'
#!/bin/sh
lib=$1; shift
rm -f "$lib" && exec ar crs "$lib" "$@"
EOF
chmod +x /tmp/ar_fresh.sh
: > /out/logs/summary.tsv
while IFS=$'\t' read -r projdir mak conftype config output objsuffix own; do
  case "$projdir" in ''|'#'*) continue ;; esac
  [ "$objsuffix" = - ] && objsuffix=
  objdir=./obj_${VAR}${objsuffix}
  log=/out/logs/$(echo "$projdir" | tr / _)__${mak%.mak}.log
  if [ "$conftype" = lib ]; then outvars=(OUTPUTFILE="$output" GAMEOUTPUTFILE=); else outvars=(); fi
  # Retail's TEXTREL modules use the VPC defaults (Pentium 4, Core 2 tuning)
  # for both their own objects and the static archives they pull in.
  if [ "$config" = nopic ]; then
    outvars+=(BMS_NONPIC=1 GCC_ExtraCompilerFlags="${own:+$own }-DBMS_LINUX_LEGACY_TOOLS")
    [ "$conftype" != lib ] || log=${log%.log}_nopic.log
  else
    outvars+=(ARCH_FLAGS="$ARCH" GCC_ExtraCompilerFlags="${own:+$own }$EXTRA")
  fi
  if [ "$TARGET" = objs ]; then mk="-f /tmp/objs.mak MAKEFILE_ARG=$mak objs"; else mk="-f $mak -f /tu_flags.mk all"; fi
  cd "/workspace/src/$projdir" || continue
  case "$mak" in
    engine_linux32*.mak|client_linux32_bms.mak|BlackMesaUI_linux32.mak)
      stamp="$objdir/.source-date-epoch"
      if [ -n "${SOURCE_DATE_EPOCH:-}" ] && [ "$(cat "$stamp" 2>/dev/null)" != "$SOURCE_DATE_EPOCH" ]; then
        mkdir -p "$objdir" && echo "$SOURCE_DATE_EPOCH" > "$stamp" || exit 1
      fi ;;
  esac
  start=$(date +%s)
  # The project's own GCC_ExtraCompilerFlags (e.g. vstdlib's -U_FORTIFY_SOURCE) come first.
  # shellcheck disable=SC2086
  make $mk -k -j"$JOBS" CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 BMS_MAK="$mak" \
    CC=gcc-4.8 CXX=g++-4.8 AR=/tmp/ar_fresh.sh CCACHE= STEAM_RUNTIME_PATH=/usr \
    OBJ_DIR="$objdir" BASE_CXXFLAGS="-std=$STD" "${outvars[@]}" < /dev/null > "$log" 2>&1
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

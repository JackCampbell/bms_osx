#!/bin/bash
# Compile TUs of a lane worktree to assembly once, then assemble each .s with both scout images'
# `as` (amd64 host and i386 host), for hostcmp.py.
# usage: hostas.sh <worktree> <projdir> <makefile> <outdir> <basename> ...
# Writes <outdir>/<b>.s, <b>.a64.o, <b>.i386.o. Existing .s files are reused (SKIP_CC=1 forces it).
# Env: CPUS (2), PAR (parallel compiles, 2), MAKSRC (see tu_asm.sh), CC_IMAGE (compiler image,
# default the amd64 one; the i386 one checks that cc1plus output doesn't depend on the host),
# OVERLAY ("<host file>=<path in tree> ..." mounted read-only over the tree, e.g. a patched header).
set -euo pipefail
W=$(cd "$1" && pwd); PROJ=$2; MAK=$3; OUT=$(mkdir -p "$4" && cd "$4" && pwd); shift 4
A64=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
I386=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
mounts=()
[ -f "$W/devtools/bytematch/bms/linux/fake_cpuinfo" ] && mounts=(-v "$W/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro)
for ov in ${OVERLAY:-}; do mounts+=(-v "${ov%%=*}":"/workspace/src/${ov#*=}":ro); done
MAKARG=$MAK
if [ -n "${MAKSRC:-}" ]; then
  mounts+=(-v "$(cd "$(dirname "$MAKSRC")" && pwd)/$(basename "$MAKSRC")":"/mak/$MAK":ro)
  MAKARG=/mak/$MAK
fi
todo=()
for b in "$@"; do [ -s "$OUT/$b.s" ] || todo+=("$b"); done
if [ ${#todo[@]} -gt 0 ] && [ -z "${SKIP_CC:-}" ]; then
  cat > "$OUT/.cc1.sh" <<EOF
#!/bin/bash
b=\$1
. /tmp/mk.sh
cmd=\$(mk -B -n /tmp/obj_x/\$b.o 2>/dev/null | grep 'g++-4.8' | tail -1 | grep -o 'g++-4.8 .*' \
  | sed -e "s| -o [^ ]*| -S -o /out/\$b.s.tmp|" -e 's| -MMD.*-MT [^ ]*||')
[ -n "\$cmd" ] || { echo "no command for \$b"; exit 0; }
eval \$cmd 2>&1 | grep -E 'error' | head -3
if [ -s /out/\$b.s.tmp ] && tail -1 /out/\$b.s.tmp | grep -q GNU-stack; then mv /out/\$b.s.tmp /out/\$b.s; else echo "failed \$b (no complete .s)"; rm -f /out/\$b.s.tmp; fi
EOF
  docker run --rm --name "hdr-r2-hostcc-$$" --cpus "${CPUS:-2}" --platform linux/amd64 \
    -v "$W":/workspace/src:ro "${mounts[@]}" -v "$OUT":/out -w "/workspace/src/$PROJ" "${CC_IMAGE:-$A64}" bash -c "
    [ -f /workspace/src/devtools/bytematch/bms/linux/image_env.sh ] && . /workspace/src/devtools/bytematch/bms/linux/image_env.sh
    printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n\$(CURDIR)/$MAK: ;\n' > /tmp/objs.mak
    printf 'mk() { make -f /tmp/objs.mak MAKEFILE_ARG=$MAKARG CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=/tmp/obj_x ARCH_FLAGS=\"-m32 -march=i686 -msse -mfpmath=sse\" GCC_ExtraCompilerFlags=\"-fPIC -finline-functions -fno-tree-vectorize\" BASE_CXXFLAGS=-std=gnu++11 \"\$@\"; }\n' > /tmp/mk.sh
    . /tmp/mk.sh
    pch=\$(grep -o '^\$(OBJ_DIR)/[^ ]*\.gch' $MAKARG | sort -u | sed 's|^\$(OBJ_DIR)|/tmp/obj_x|')
    [ -n \"\$pch\" ] && { mk \$pch > /tmp/pch.log 2>&1 || tail -5 /tmp/pch.log; }
    printf '%s\n' ${todo[*]} | xargs -P ${PAR:-2} -n 1 bash /out/.cc1.sh" || echo "some compiles failed"
fi
docker run --rm --name "hdr-r2-hosta64-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$OUT":/out -w /out "$A64" \
  bash -c 'for b in "$@"; do [ -s $b.s ] && as --32 -o $b.a64.o $b.s; done; true' _ "$@"
docker run --rm --name "hdr-r2-hosti386-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$OUT":/out -w /out "$I386" \
  bash -c 'for b in "$@"; do [ -s $b.s ] && as --32 -o $b.i386.o $b.s; done; true' _ "$@"

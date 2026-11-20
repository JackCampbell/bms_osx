#!/bin/bash
# Compile TUs of a lane worktree once per compiler-flag variant and assemble them with the i386
# scout image's `as`, for inlcmp.py.
# usage: inlvar.sh <worktree> <projdir> <makefile> <outdir> <variants file> <basename> ...
#   variants file: one "name flags..." line per variant (name "base" with no flags is the control)
# Writes <outdir>/<variant>/<b>.s and <b>.o; existing .s files are reused.
# Env: CPUS (2), PAR (parallel compiles, 2), MAKSRC (makefile to mount when the tree has none).
set -uo pipefail
W=$(cd "$1" && pwd); PROJ=$2; MAK=$3; OUT=$(mkdir -p "$4" && cd "$4" && pwd); VARS=$5; shift 5
A64=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
I386=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
cp "$VARS" "$OUT/variants.txt"
mounts=()
[ -f "$W/devtools/bytematch/bms/linux/fake_cpuinfo" ] && mounts=(-v "$W/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro)
MAKARG=$MAK
if [ -n "${MAKSRC:-}" ]; then
  mounts+=(-v "$(cd "$(dirname "$MAKSRC")" && pwd)/$(basename "$MAKSRC")":"/mak/$MAK":ro)
  MAKARG=/mak/$MAK
fi
: > "$OUT/.jobs"
while read -r v _; do
  [ -n "$v" ] || continue
  mkdir -p "$OUT/$v"
  for b in "$@"; do [ -s "$OUT/$v/$b.s" ] || echo "$b $v" >> "$OUT/.jobs"; done
done < "$OUT/variants.txt"
cat > "$OUT/.cc1.sh" <<'EOF'
#!/bin/bash
b=$1; v=$2
. /tmp/mk.sh
flags=$(awk -v v="$v" '$1 == v { $1 = ""; print }' /out/variants.txt)
cmd=$(mk -B -n /tmp/obj_x/$b.o 2>/dev/null | grep 'g++-4.8' | tail -1 | grep -o 'g++-4.8 .*' \
  | sed -e "s| -o [^ ]*| $flags -S -o /out/$v/$b.s.tmp|" -e 's| -MMD.*-MT [^ ]*||')
[ -n "$cmd" ] || { echo "no command for $b"; exit 0; }
if eval $cmd > /out/$v/$b.log 2>&1 && tail -1 /out/$v/$b.s.tmp | grep -q GNU-stack; then
  mv /out/$v/$b.s.tmp /out/$v/$b.s
else
  echo "failed $v/$b: $(grep -m1 -E 'error' /out/$v/$b.log)"; rm -f /out/$v/$b.s.tmp
fi
EOF
if [ -s "$OUT/.jobs" ]; then
  docker run --rm --name "hdr-r2-inl-$$" --cpus "${CPUS:-2}" --platform linux/amd64 \
    -v "$W":/workspace/src:ro "${mounts[@]}" -v "$OUT":/out -w "/workspace/src/$PROJ" "$A64" bash -c "
    [ -f /workspace/src/devtools/bytematch/bms/linux/image_env.sh ] && . /workspace/src/devtools/bytematch/bms/linux/image_env.sh
    printf 'include \$(MAKEFILE_ARG)\nobjs: \$(OBJS)\n\$(CURDIR)/$MAK: ;\n' > /tmp/objs.mak
    printf 'mk() { make -f /tmp/objs.mak MAKEFILE_ARG=$MAKARG CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=/tmp/obj_x ARCH_FLAGS=\"-m32 -march=i686 -msse -mfpmath=sse\" GCC_ExtraCompilerFlags=\"-fPIC -finline-functions -fno-tree-vectorize\" BASE_CXXFLAGS=-std=gnu++11 \"\$@\"; }\n' > /tmp/mk.sh
    . /tmp/mk.sh
    pch=\$(grep -o '^\$(OBJ_DIR)/[^ ]*\.gch' $MAKARG | sort -u | sed 's|^\$(OBJ_DIR)|/tmp/obj_x|')
    [ -n \"\$pch\" ] && { mk \$pch > /tmp/pch.log 2>&1 || tail -5 /tmp/pch.log; }
    xargs -P ${PAR:-2} -L 1 bash /out/.cc1.sh < /out/.jobs" || echo "some compiles failed"
fi
docker run --rm --name "hdr-r2-inlas-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$OUT":/out -w /out "$I386" \
  bash -c 'for s in */*.s; do o=${s%.s}.o; [ -s "$o" ] && [ "$o" -nt "$s" ] || as --32 -o "$o" "$s"; done; true'

#!/bin/bash
# Compile TUs of a frozen snapshot (cvsnap.sh) once per public/tier1/convar.h variant, with the build
# lane's recipe (project's own GCC_ExtraCompilerFlags first, PCH honoured). cc1plus runs in the amd64
# scout image (Rosetta; the i386 image runs under qemu and the compiler host doesn't change code,
# bms-headers-r2 session 9), the .s is assembled by the i386 image's `as` (retail's relaxation).
# usage: cvvar.sh <snapshot> <projdir> <makefile> <outdir> <variant dir> <variants> <basename>...
#   variants: comma list; "base" uses the snapshot's header, any other name mounts <variant dir>/<name>.h
#   read-only over public/tier1/convar.h, or, if <variant dir>/<name>.mounts exists, each of its
#   "<host file> <tree-relative path>" lines. One container per variant (PCH rebuilt per variant).
# Writes <outdir>/<variant>/<b>.s and <b>.o; existing .s files are kept. Env: CPUS (2), PAR (2).
set -uo pipefail
W=$(cd "$1" && pwd); PROJ=$2; MAK=$3; OUT=$(mkdir -p "$4" && cd "$4" && pwd); VD=$(cd "$5" && pwd); VARS=$6; shift 6
A64=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
I386=registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0
own=$(grep '^GCC_ExtraCompilerFlags=' "$W/$PROJ/$MAK" | tail -1 | cut -d= -f2-)
EXTRA="${own:+$own }-fPIC -finline-functions -fno-tree-vectorize"
cat > "$OUT/.run.sh" <<'EOF'
#!/bin/bash
# inside the amd64 image; env MAK EXTRA V PAR
[ -f /workspace/src/devtools/bytematch/bms/linux/image_env.sh ] && . /workspace/src/devtools/bytematch/bms/linux/image_env.sh
printf 'include $(MAKEFILE_ARG)\nobjs: $(OBJS)\n$(CURDIR)/%s: ;\n' "$MAK" > /tmp/objs.mak
mk() {
  make -f /tmp/objs.mak MAKEFILE_ARG="$MAK" CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 \
    CCACHE= STEAM_RUNTIME_PATH=/usr OBJ_DIR=/tmp/obj_x ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" \
    GCC_ExtraCompilerFlags="$EXTRA" BASE_CXXFLAGS=-std=gnu++11 "$@"
}
export -f mk
for b in $(cut -d' ' -f1 /out/$V/.jobs); do
  grep -F "\$(OBJ_DIR)/$b.o : TARGET_PCH_FILE = " "$MAK" | tail -1 | sed 's|.*= \$(OBJ_DIR)|/tmp/obj_x|'
done | sort -u | while read -r pch; do
  [ -n "$pch" ] && { mk "$pch.gch" > /tmp/pch.log 2>&1 || tail -5 /tmp/pch.log; }
done
cc1() {
  b=$1
  cmd=$(mk -B -n /tmp/obj_x/$b.o 2>/dev/null | grep 'g++-4.8' | tail -1 | grep -o 'g++-4.8 .*' \
    | sed -e "s| -o [^ ]*| -S -o /out/$V/$b.s.tmp|" -e 's| -MMD.*-MT [^ ]*||')
  [ -n "$cmd" ] || { echo "no command for $b"; return; }
  if eval $cmd > /out/$V/$b.log 2>&1 && tail -1 /out/$V/$b.s.tmp | grep -q GNU-stack; then
    mv /out/$V/$b.s.tmp /out/$V/$b.s
  else
    echo "failed $V/$b: $(grep -m1 -E 'error' /out/$V/$b.log)"; rm -f /out/$V/$b.s.tmp
  fi
}
export -f cc1
export MAK EXTRA V
cut -d' ' -f1 /out/$V/.jobs | xargs -P "${PAR:-2}" -I{} bash -c 'cc1 {}'
EOF
IFS=, read -ra vlist <<< "$VARS"
for v in "${vlist[@]}"; do
  mkdir -p "$OUT/$v"
  jobs=()
  for b in "$@"; do [ -s "$OUT/$v/$b.s" ] || jobs+=("$b $v"); done
  [ ${#jobs[@]} -gt 0 ] || continue
  printf '%s\n' "${jobs[@]}" > "$OUT/$v/.jobs"
  mounts=(-v "$W":/workspace/src:ro -v "$OUT":/out)
  if [ -f "$VD/$v.mounts" ]; then
    while read -r host rel; do [ -n "$host" ] && mounts+=(-v "$host":/workspace/src/$rel:ro); done < "$VD/$v.mounts"
  elif [ "$v" != base ]; then
    mounts+=(-v "$VD/$v.h":/workspace/src/public/tier1/convar.h:ro)
  fi
  [ -f "$W/devtools/bytematch/bms/linux/fake_cpuinfo" ] && mounts+=(-v "$W/devtools/bytematch/bms/linux/fake_cpuinfo":/proc/cpuinfo:ro)
  echo "== $v ${#jobs[@]} TUs $(date +%T)"
  docker run --rm --name "tier-cv-$v-$$" --cpus "${CPUS:-2}" --platform linux/amd64 "${mounts[@]}" \
    -e MAK="$MAK" -e EXTRA="$EXTRA" -e V="$v" -e PAR="${PAR:-2}" -w "/workspace/src/$PROJ" "$A64" bash /out/.run.sh \
    || echo "some compiles failed"
done
docker run --rm --name "tier-cvas-$$" --cpus "${CPUS:-2}" --platform linux/amd64 -v "$OUT":/out -w /out "$I386" \
  bash -c 'for s in */*.s; do o=${s%.s}.o; [ -s "$o" ] && [ "$o" -nt "$s" ] || as --32 -o "$o" "$s"; done; true'
echo "== done $(date +%T)"

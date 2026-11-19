#!/bin/bash
# Measurement-only link of a module whose real link fails: the makefile's own link line plus
# --unresolved-symbols=ignore-all and --allow-multiple-definition, written as <objdir>/<name>_measure.so
# so report.py's --linked picks it for COMDAT copy selection. Never ship or smoke-test the result.
#
# usage: measure_link.sh <variant> <projdir> <makefile> <objsuffix (- for none)> [obj to drop ...]
# Env: CNAME (container prefix), IMAGE, SRC, OUT, STANDINS (as build_tree.sh), MEASURE_STUBS (symbols
#      to define as hidden `ret` stubs: undefined file-statics reached through GOTOFF can't be ignored).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
LINUX=$HERE/../linux
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
OUT=${OUT:-$SRC/obj_bms}
VAR=$1 PROJ=$2 MAK=$3 SUF=$4; shift 4
[ "$SUF" = - ] && SUF=
V=$OUT/$VAR
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
. "$LINUX/standin_mounts.sh"
OBJDIR=obj_${VAR}${SUF}
NAME=$(basename "$MAK" .mak)
CMD=$V/measure_${NAME}.sh
docker run --rm --cpus 2 --platform linux/amd64 --name "${CNAME:-bms-int3}-measure-$$" \
  -v "$SRC":/workspace/src -v "$V/lib":/workspace/src/lib -v "$V/game":/workspace/game -v "$V":/out \
  "${MOUNTS[@]}" -v "$LINUX/image_env.sh":/image_env.sh:ro "$IMAGE" bash -c "
    . /image_env.sh; cd /workspace/src/$PROJ
    make -n -f $MAK all CFG=release VALVE_NO_AUTO_P4=1 MAKE_VERBOSE=1 CC=gcc-4.8 CXX=g++-4.8 CCACHE= \
      STEAM_RUNTIME_PATH=/usr OBJ_DIR=./$OBJDIR ARCH_FLAGS='-m32 -march=i686 -msse -mfpmath=sse' \
      BASE_CXXFLAGS=-std=gnu++11 GCC_ExtraCompilerFlags='-fPIC -finline-functions -fno-tree-vectorize' 2>/dev/null \
      | grep -m1 -E -- ' -shared .* -o [^ ]+\.so' > /out/measure_${NAME}.raw"
python3 - "$V/measure_${NAME}.raw" "$CMD" "$OBJDIR" "$NAME" "$@" <<'EOF'
import re, sys
raw, out, objdir, name, drop = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5:]
line = open(raw).read().strip().rstrip(';').strip()
if not line:
    sys.exit('no link line in make -n output')
for d in drop:
    line = re.sub(r'\S*/%s\b' % re.escape(d), '', line)
line = re.sub(r'-o \S+\.so', '-o ./%s/%s_measure.so' % (objdir, name), line)
line = re.sub(r'-Map,\S+', '-Map,%s/%s_measure.map' % (objdir, name), line)
line += ' -Wl,--unresolved-symbols=ignore-all -Wl,--allow-multiple-definition'
stubs = __import__('os').environ.get('MEASURE_STUBS', '').split()
if stubs:
    line += ' /out/measure_stubs_%s.o' % name
    asm = ''.join('.globl %s\n.hidden %s\n%s:\n\tret\n' % (s, s, s) for s in stubs)
    open(out, 'w').write("printf '.text\\n%s' | as --32 -o /out/measure_stubs_%s.o\n%s\n" % (
        asm.replace('\n', '\\n').replace('\t', '\\t'), name, line))
else:
    open(out, 'w').write(line + '\n')
EOF
docker run --rm --cpus 2 --platform linux/amd64 --name "${CNAME:-bms-int3}-measure-$$" \
  -v "$SRC":/workspace/src -v "$V/lib":/workspace/src/lib -v "$V/game":/workspace/game -v "$V":/out \
  "${MOUNTS[@]}" -v "$LINUX/image_env.sh":/image_env.sh:ro "$IMAGE" bash -c "
    . /image_env.sh; cd /workspace/src/$PROJ && bash /out/measure_${NAME}.sh" > "$V/logs/measure_${NAME}.log" 2>&1
ls -la "$SRC/$PROJ/$OBJDIR/${NAME}_measure.so"

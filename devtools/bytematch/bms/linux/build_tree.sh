#!/bin/bash
# Build, link, gendbg and strip Black Mesa Linux modules like retail, in the scout image.
#
# usage: build_tree.sh <variant> [id ...]     (ids from modules.tsv; default: every in-scope module)
#   e.g. build_tree.sh r3                     49 current modules
#        build_tree.sh full --all             include the legacy video module
#        build_tree.sh r3 engine_srv          one module plus its static/import libraries
# Env: JOBS (make -j, default 4; keep <= 6), TARGET (all = compile+link+gendbg+strip, default;
#      objs = compile only), ARCH / EXTRA (recipe r3 defaults, as build_batch.sh), STD (C++
#      dialect, default gnu++11), SRC (tree), OUT (default $SRC/obj_bms), STANDINS, IMAGE,
#      CNAME (container name prefix, e.g. the lane name; the container is $CNAME-<variant>-<pid>).
#
# Optional SDK mounts for the full tree: BMS_UI_INPUTS (rcc and xiph/install),
# BMS_QT_SDK (Qt 5.9.9 headers and moc), BMS_QT_LIB (32-bit shared libraries).
# SOURCE_DATE_EPOCH overrides the source commit time for build strings and Qt resources.
#
# Build flow (recipe r3 plus the tier lane's findings): -std=gnu++11 (strict c++11 disables the
# stpcpy builtin retail uses); each project's own GCC_ExtraCompilerFlags kept ahead of EXTRA;
# precompiled headers honoured by the leak VPC's makefiles (gen_makefiles.sh); archives rebuilt
# from scratch in $File order; no -ffunction-sections (retail keeps COMDAT/inline functions
# after the TU's own functions in .text).
# The two bug reporters, serverplugin_empty and video_services use VPC's own i386 flags instead
# of ARCH and EXTRA. Their static libraries use separate *_nopic.a archives.
#
# Objects: <projdir>/obj_<variant>/ (client makefiles) and <projdir>/obj_<variant>_srv/ (_srv).
# Per-variant output dir $OUT/<variant>/ (git-ignored):
#   lib/    static archives and import libs (mounted at /workspace/src/lib; stand-ins copied in)
#   game/   linked modules as Valve's makefiles install them: bin/*.so (stripped: -x -S client,
#           -S _srv), bin/*.so.dbg (gendbg.sh), bms/bin/{server,server_srv,client}.so,
#           srcds_linux, bms_linux; unstripped links stay in <projdir>/obj_<variant>*/
#   logs/   one make log per project (full compile lines), summary.tsv, plan.tsv
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${SRC:-$(cd "$HERE/../../../.." && pwd)}
VAR=${1:?usage: build_tree.sh <variant> [id ...]}; shift
OUT=${OUT:-$SRC/obj_bms}
STANDINS=${STANDINS:-/Volumes/Expansion/mac-ports/blackmesa-work/build/standins}
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
ARCH=${ARCH:--m32 -march=i686 -msse -mfpmath=sse}
EXTRA=${EXTRA:--fPIC -finline-functions -fno-tree-vectorize}
JOBS=${JOBS:-4}
TARGET=${TARGET:-all}
STD=${STD:-gnu++11}
V="$OUT/$VAR"
if [ "$TARGET" != objs ] && [ ! -f "$STANDINS/STANDINS.txt" ]; then
  echo "no stand-ins in $STANDINS; run standins.sh" >&2; exit 1
fi
mkdir -p "$V/lib" "$V/game" "$V/logs"
python3 "$HERE/plan.py" --src "$SRC" "$@" > "$V/plan.tsv"
[ -d "$STANDINS/lib" ] && cp -R "$STANDINS/lib/." "$V/lib/"
. "$HERE/standin_mounts.sh"
if grep -Eq '^(blackmesaui|engine|game/client)[[:space:]]' "$V/plan.tsv"; then
  epoch=${SOURCE_DATE_EPOCH:-$(git -C "$SRC" log -1 --format=%ct -- 'blackmesaui/win32/blit.*' \
    engine/sys_dll2.cpp game/client/bms/init_0292_bms_show_build_info.cpp)}
  [[ "$epoch" =~ ^[0-9]+$ ]] || { echo "set SOURCE_DATE_EPOCH for the build timestamps" >&2; exit 1; }
  MOUNTS+=(-e SOURCE_DATE_EPOCH="$epoch")
fi
if [ -n "${BMS_UI_INPUTS:-}" ]; then
  [ -d "$BMS_UI_INPUTS" ] || { echo "missing UI inputs: $BMS_UI_INPUTS" >&2; exit 1; }
  MOUNTS+=(-e BMS_UI_INPUTS=/bms-ui -v "$BMS_UI_INPUTS:/bms-ui:ro")
fi
if [ -n "${BMS_QT_SDK:-}" ]; then
  [ -d "$BMS_QT_SDK" ] || { echo "missing Qt SDK: $BMS_QT_SDK" >&2; exit 1; }
  MOUNTS+=(-e QT_SDK=/qt-sdk -v "$BMS_QT_SDK:/qt-sdk:ro")
fi
if [ -n "${BMS_QT_LIB:-}" ]; then
  [ -d "$BMS_QT_LIB" ] || { echo "missing Qt libraries: $BMS_QT_LIB" >&2; exit 1; }
  qtlib=/workspace/src/ui/thirdparty/qt-5.9.x-linux-x86-g++-32/lib
  MOUNTS+=(-e QT_LIB="$qtlib" -v "$BMS_QT_LIB:$qtlib:ro")
fi
# FASTAS=1: cc1plus runs natively (Rosetta) in the amd64 image and gcc assembles with the i386 image's
# `as` 2.22 from $I386AS (as.bin + its i386 libs; retail's jump relaxation); the i386 image runs under
# qemu, about 4x slower. Code and data sections are byte-identical; .debug_line differs by gcc's
# include-dir path. Compile only: the amd64 image's 32-bit libgcc isn't retail's, so link afterwards
# with a normal (i386) run.
if [ "${FASTAS:-0}" = 1 ]; then
  [ "$TARGET" = objs ] || { echo "FASTAS=1 needs TARGET=objs; link with a normal run" >&2; exit 1; }
  IMAGE=registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0
  MOUNTS+=(-v "${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}":/i386as:ro -e COMPILER_PATH=/i386as)
fi
echo "build $VAR: $(grep -c . "$V/plan.tsv") projects, JOBS=$JOBS TARGET=$TARGET STD=$STD; logs in $V/logs"
start=$(date +%s)
rm -f "$V/logs/summary.tsv"
docker run --rm --platform linux/amd64 --cpus "${CPUS:-4}" --name "${CNAME:-${CONTAINER_PREFIX:-bms-tree}}-$VAR-$$" \
  -v "$SRC":/workspace/src \
  -v "$V/lib":/workspace/src/lib \
  -v "$V/game":/workspace/game \
  -v "$V":/out \
  "${MOUNTS[@]}" \
  -v "$HERE/build_in_image.sh":/build_in_image.sh:ro \
  -v "$HERE/image_env.sh":/image_env.sh:ro \
  -v "$HERE/tu_flags.mk":/tu_flags.mk:ro \
  -e VAR="$VAR" -e JOBS="$JOBS" -e TARGET="$TARGET" -e ARCH="$ARCH" -e EXTRA="$EXTRA" -e STD="$STD" \
  "$IMAGE" bash /build_in_image.sh > "$V/logs/build.log" 2>&1 || {
    tail -30 "$V/logs/build.log" >&2
    exit 1
  }
awk -F'\t' 'BEGIN{printf "%-34s %-6s %3s %5s %5s %-7s %5s\n","project","config","rc","objs","fail","output","secs"}
  {printf "%-34s %-6s %3s %5s %5s %-7s %5s\n",$1,$3,$4,$5,$6,$7,$8; o+=$5; f+=$6; if($7=="missing")m++}
  END{printf "total: %d objects, %d failed TUs, %d outputs missing\n",o,f,m}' "$V/logs/summary.tsv"
echo "elapsed $(( $(date +%s) - start ))s"
# A missing summary or a partial run must never validate old outputs.
awk -F'\t' 'NR==FNR { expected[$1 FS $2 FS $4] = 1; next }
  { key=$1 FS $2 FS $3; if (!(key in expected) || $4 != 0 || $6 != 0 || $7 == "missing") bad=1
    delete expected[key] }
  END { for (key in expected) bad=1; exit bad }' "$V/plan.tsv" "$V/logs/summary.tsv"

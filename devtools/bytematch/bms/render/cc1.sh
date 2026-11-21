#!/bin/bash
# Re-run one TU's compile command from the last tu.sh log with extra gcc flags (dumps, --param probes),
# writing the object and dump files to obj_logs/cc1/<tu>/ instead of obj_<variant>.
# usage: cc1.sh <togl|shaderapidx9|dbg|dx9|shaderlib> <tu basename> [extra gcc flags...]
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE/../../../.."
export PATH="$HERE/bin:$PATH"
export FASTAS=${FASTAS:-1}
m=$1; t=$2; shift 2
case $m in
  togl) P=togl ;; shaderapidx9) P=materialsystem/shaderapidx9 ;; dbg|dx9) P=materialsystem/stdshaders ;;
  shaderlib) P=materialsystem/shaderlib ;; *) echo "unknown module $m"; exit 1 ;;
esac
cmd=$(grep -hE -- "-c /workspace/src/$P/([^ ]*/)?$t.cpp" obj_logs/tu/render_$m.log | tail -1 | sed 's/^.*mkdir -p [^&]*&& //')
[ -z "$cmd" ] && { echo "no compile line for $t in obj_logs/tu/render_$m.log (run tu.sh once)"; exit 1; }
cmd=$(echo "$cmd" | sed -E "s| -MMD -MP -MF [^ ]+ -MT [^ ]+||; s| -o [^ ]+\.o | -o /workspace/src/obj_logs/cc1/$t/$t.o |")
L=devtools/bytematch/bms/linux; mkdir -p obj_logs/cc1/$t
docker run --rm --cpus "${CPUS:-2}" --name render-r2-cc1-$t-$$ --platform linux/amd64 -v "$PWD":/workspace/src \
  -v "$PWD/$L/fake_cpuinfo":/proc/cpuinfo:ro -v "$PWD/$L/image_env.sh":/image_env.sh:ro \
  ${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0} \
  bash -c ". /image_env.sh; cd /workspace/src/obj_logs/cc1/$t && cd /workspace/src/$P && $cmd $*" 2>&1 | grep -E 'error' | head
ls obj_logs/cc1/$t

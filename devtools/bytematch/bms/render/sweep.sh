#!/bin/bash
# Run bms-cb-weapons3's sweep.py over a render module TU with FASTAS=1 (amd64 gcc + i386 as).
# usage: sweep.sh <togl|shaderapidx9|dx9|dbg|shaderlib> [sweep.py args...]
# Example:
#   sweep.sh dx9 materialsystem/stdshaders/cable_dx9.cpp _ZN5Cable7CShader14OnDrawElementsE...
# Env: FASTAS (default 1), JOBS (default 2), CPUS (default 2).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"
export PATH="$HERE/bin:$PATH"
export FASTAS=${FASTAS:-1}
export JOBS=${JOBS:-2}
export CPUS=${CPUS:-2}
export SWEEP_LANE=render-r2

mod=$1; shift
case $mod in
  togl) P=togl; L=libtogl ;;
  shaderapidx9) P=materialsystem/shaderapidx9; L=shaderapidx9 ;;
  dx9) P=materialsystem/stdshaders; L=stdshader_dx9 ;;
  dbg) P=materialsystem/stdshaders; L=stdshader_dbg ;;
  shaderlib) P=materialsystem/shaderlib; L=stdshader_dx9 ;;
  *) echo "unknown module $mod" >&2; exit 1 ;;
esac

SWDIR="$SRC/obj_logs/cbw3_sweep"
mkdir -p "$SWDIR"
# Export sweep.py, srcxf.py, fdiff.py from bms-cb-weapons3 into git-ignored obj_logs/cbw3_sweep/
if [ ! -f "$SWDIR/sweep.py" ] || [ ! -f "$SWDIR/srcxf.py" ] || [ ! -f "$SWDIR/fdiff.py" ]; then
  for f in sweep.py srcxf.py fdiff.py; do
    git show "bms-cb-weapons3:devtools/bytematch/bms/cb-weapons3/model/$f" > "$SWDIR/$f"
  done
  # Point fnmatch_named import at our tree's devtools/bytematch/bms/linux, source image_env.sh
  # (needed for SDL2 headers in togl/shaderapidx9), and ensure nested PCH dirs exist.
  python3 - "$SWDIR/sweep.py" "$SWDIR/srcxf.py" "$SWDIR/fdiff.py" "$SRC/devtools/bytematch/bms" <<'PY'
import sys
p, sp, fp, bms_dir = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
linux_dir = bms_dir + '/linux'
server_dir = bms_dir + '/server'
s = open(p).read()
s = s.replace("os.path.join(HERE, '..', '..', 'linux')", repr(linux_dir))
s = s.replace("os.path.join(HERE, '..', '..', 'server')", repr(server_dir))
s = s.replace("pre = []", "pre = ['. /workspace/src/devtools/bytematch/bms/linux/image_env.sh']")
s = s.replace(
    "pre.append('[ -s %s ] && { ln -f %s %s 2>/dev/null || cp %s %s; }' % (src_, src_, dst, src_, dst))",
    "pre.append('[ -s %s ] && { mkdir -p %s && (ln -f %s %s 2>/dev/null || cp %s %s); }' % (src_, os.path.dirname(dst), src_, dst, src_, dst))"
)
open(p, 'w').write(s)

f = open(fp).read()
f = f.replace("os.path.join(HERE, '..', '..', 'server')", repr(server_dir))
open(fp, 'w').write(f)

# Support MACRO:SHADER_DRAW (or MACRO:SHADER_DRAW:N) in srcxf.find_method for stdshader_dx9 files
sx = open(sp).read()
hook = """def find_method(lines, spec):
    \"\"\"-> (head line, open-brace line, close-brace line) of the definition\"\"\"
    if spec.startswith('MACRO:'):
        parts = spec.split(':')
        mname, idx = parts[1], int(parts[2]) - 1 if len(parts) > 2 else 0
        rx = re.compile(r'^\\s*%s\\b' % re.escape(mname))
        out = []
        for k, l in enumerate(lines):
            if rx.match(l):
                br = body_range(lines, k)
                if br:
                    out.append((k, br[0], br[1]))
        if idx >= len(out):
            raise SystemExit('macro %s not found' % spec)
        return out[idx]"""
assert 'def find_method(lines, spec):\n    """-> (head line, open-brace line, close-brace line) of the definition"""' in sx
sx = sx.replace('def find_method(lines, spec):\n    """-> (head line, open-brace line, close-brace line) of the definition"""', hook, 1)
sx = sx.replace("return bool(re.match(r'((virtual|inline|static|FORCEINLINE)\\s+)*void\\s', h))",
                "return bool(re.match(r'((virtual|inline|static|FORCEINLINE)\\s+)*void\\s|SHADER_DRAW\\b', h))")
open(sp, 'w').write(sx)
PY
fi

# Build compile_cmd.txt for this module from the last tu.sh log
CMDFILE="$SWDIR/cmd_${mod}.txt"
log="$SRC/obj_logs/tu/render_${mod}.log"
if [ ! -f "$log" ]; then
  echo "missing $log: run tu.sh $mod <tu> once first" >&2
  exit 1
fi
raw=$(grep -hE -- "g\+\+-4\.8.*-c /workspace/src/$P/" "$log" | tail -1 | sed 's/^.*mkdir -p [^&]*&& //')
if [ -z "$raw" ]; then
  echo "no compile line found in $log" >&2
  exit 1
fi
echo "$raw" | sed -E \
  's| -MMD -MP -MF [^ ]+ -MT [^ ]+||; s| -o [^ ]+\.o | -o @OBJ@ |; s| -c /workspace/src/[^ ]+\.cpp| -c @SRC@|' \
  > "$CMDFILE"

RETAIL="/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/${L}.so"
MAP=$("$HERE/maps/merged.sh" "$L")
PY="$SRC/devtools/bytematch/.venv-bms/bin/python"

exec "$PY" "$SWDIR/sweep.py" \
  --lane render-r2 \
  --cmd "$CMDFILE" \
  --retail "$RETAIL" \
  --map "$MAP" \
  --out "$SRC/obj_logs/sweep_${mod}" \
  "$@"

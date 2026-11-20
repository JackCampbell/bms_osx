#!/bin/bash
# Run bms-cb-weapons3's sweep.py over a stdshader_dx9 gb TU with FASTAS=1 (amd64 gcc + i386 as),
# strict_exact() matching, and render-gb's .r3c + .fix merged map.
# usage: sweep.sh [sweep.py args...]
# Example:
#   sweep.sh materialsystem/stdshaders/gbeyes.cpp _Z17DrawGBEyesRefract... --iterate 3
# Env: FASTAS (default 1), JOBS (default 2), CPUS (default 2), I386AS.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
cd "$SRC"

export FASTAS=${FASTAS:-1}
export JOBS=${JOBS:-2}
export CPUS=${CPUS:-2}
export I386AS=${I386AS:-/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as}
export SWEEP_LANE=render-gb

SWDIR="$SRC/obj_logs/rgb_sweep"
mkdir -p "$SWDIR"

# Export sweep.py, srcxf.py, fdiff.py from bms-cb-weapons3 and patch for strict_exact + FASTAS=1.
STAMP="$SWDIR/.patched_v1"
if [ ! -f "$STAMP" ]; then
  for f in sweep.py srcxf.py fdiff.py; do
    git show "bms-cb-weapons3:devtools/bytematch/bms/cb-weapons3/model/$f" > "$SWDIR/$f"
  done
  python3 - "$SWDIR/sweep.py" "$SWDIR/srcxf.py" "$SWDIR/fdiff.py" "$SRC/devtools/bytematch/bms" <<'PY'
import sys
p, sp, fp, bms_dir = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
linux_dir = bms_dir + '/linux'
server_dir = bms_dir + '/server'

s = open(p).read()
s = s.replace("os.path.join(HERE, '..', '..', 'linux')", repr(linux_dir))
s = s.replace("os.path.join(HERE, '..', '..', 'server')", repr(server_dir))

# Strict matching: load retail with targets=True, objects with refs=True, check via strict_exact()
old_key = "key = hashlib.md5(('%s %d %d %s' % (so, st.st_mtime, st.st_size, ' '.join(maps))).encode()).hexdigest()[:12]"
new_key = "key = hashlib.md5(('strict %s %d %d %s' % (so, st.st_mtime, st.st_size, ' '.join(maps))).encode()).hexdigest()[:12]"
assert old_key in s, 'key pattern missing'
s = s.replace(old_key, new_key, 1)

assert "R = load_retail(so, maps)" in s, 'load_retail pattern missing'
s = s.replace("R = load_retail(so, maps)", "R = load_retail(so, maps, targets=True)", 1)

old_imp = "from fnmatch_named import obj_functions, masked_eq, retail_bytes\n        self.fdiff, self.obj_functions, self.masked_eq, self.retail_bytes = fdiff, obj_functions, masked_eq, retail_bytes"
new_imp = "from fnmatch_named import obj_functions, strict_exact, retail_bytes\n        self.fdiff, self.obj_functions, self.strict_exact, self.retail_bytes = fdiff, obj_functions, strict_exact, retail_bytes"
assert old_imp in s, 'Scorer import pattern missing'
s = s.replace(old_imp, new_imp, 1)

old_exact = """    def exact(self, fn, rname):
        for addr, size in self.R['names'][rname]:
            if size == fn['size']:
                rb = self.retail_bytes(self.R, addr, size)
                if rb is None:
                    continue
                x = int.from_bytes(rb, 'little') ^ int.from_bytes(fn['code'], 'little')
                if not x or not x & int.from_bytes(fn['mask'].translate(self.FF), 'little'):
                    return True
        return False"""
new_exact = """    def exact(self, fn, rname):
        for addr, size in self.R['names'][rname]:
            if size == fn['size']:
                rb = self.retail_bytes(self.R, addr, size)
                if rb is not None and self.strict_exact(self.R, fn, addr, rb):
                    return True
        return False"""
assert old_exact in s, 'exact pattern missing'
s = s.replace(old_exact, new_exact, 1)

assert "for f in self.obj_functions(objpath):" in s, 'obj_functions pattern missing'
s = s.replace("for f in self.obj_functions(objpath):", "for f in self.obj_functions(objpath, refs=True):", 1)

# image_env.sh + nested PCH dirs
s = s.replace("pre = []", "pre = ['. /workspace/src/devtools/bytematch/bms/linux/image_env.sh']")
s = s.replace(
    "pre.append('[ -s %s ] && { ln -f %s %s 2>/dev/null || cp %s %s; }' % (src_, src_, dst, src_, dst))",
    "pre.append('[ -s %s ] && { mkdir -p %s && (ln -f %s %s 2>/dev/null || cp %s %s); }' % (src_, os.path.dirname(dst), src_, dst, src_, dst))"
)

# FASTAS=1 support in compile_all
old_run = """    subprocess.run(['docker', 'run', '--rm', '--cpus', str(os.environ.get('CPUS', '2')), '--name', name,
                    '--platform', 'linux/amd64', '-v', '%s:%s' % (tree, MOUNT), a.image, 'bash',
                    '%s/%s' % (MOUNT, os.path.relpath(driver, tree))], stdout=subprocess.DEVNULL)"""
new_run = """    fastas = []
    img = a.image
    if os.environ.get('FASTAS') == '1':
        i386as = os.environ.get('I386AS', '/Volumes/Expansion/mac-ports/blackmesa-work/int4/i386as')
        fastas = ['-v', '%s:/i386as:ro' % i386as, '-e', 'COMPILER_PATH=/i386as']
        img = 'registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0'
    subprocess.run(['docker', 'run', '--rm', '--cpus', str(os.environ.get('CPUS', '2')), '--name', name,
                    '--platform', 'linux/amd64', '-v', '%s:%s' % (tree, MOUNT)] + fastas + [img, 'bash',
                    '%s/%s' % (MOUNT, os.path.relpath(driver, tree))], stdout=subprocess.DEVNULL)"""
assert old_run in s, 'docker run pattern missing'
s = s.replace(old_run, new_run, 1)

open(p, 'w').write(s)

f = open(fp).read()
f = f.replace("os.path.join(HERE, '..', '..', 'server')", repr(server_dir))
open(fp, 'w').write(f)

# Support MACRO:SHADER_DRAW in srcxf.find_method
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
  touch "$STAMP"
fi

# Compile command for stdshader_dx9 (matching makefile release flags, without -g / depfile flags)
CMDFILE="$SWDIR/cmd_dx9.txt"
cat > "$CMDFILE" <<'EOF'
g++-4.8 -m32 -march=i686 -msse -mfpmath=sse -DVPC -DNDEBUG -DGNUC -DPOSIX -DCOMPILER_GCC -D_DLL_EXT=.so -D_LINUX -DLINUX -DPOSIX -D_POSIX -DDLLNAME=stdshader_dx9 -DBINK_VIDEO -DGL_GLEXT_PROTOTYPES -DDX_TO_GL_ABSTRACTION -DUSE_SDL -DDEV_BUILD -DFRAME_POINTER_OMISSION_DISABLED -DSTDSHADER_DX9_DLL_EXPORT -DFAST_MATERIALVAR_ACCESS -D_EXTERNAL_DLL_EXT=.so -DVPCGAMECAPS=VALVE -DPROJECTDIR=/workspace/src/materialsystem/stdshaders -D_DLL_EXT=.so -DSOURCE1=1 -DVPCGAME=valve -D_LINUX=1 -D_POSIX=1 -DLINUX=1 -DPOSIX=1 -D_GLIBCXX_USE_CXX11_ABI=0 -DVPROF_LEVEL=1 -DGNUC -DNO_HOOK_MALLOC -I/workspace/src/common -I/workspace/src/public -I/workspace/src/public/tier0 -I/workspace/src/public/tier1 -I/workspace/src/thirdparty/SDL2 -I/workspace/src/materialsystem/stdshaders/fxctmp9 -I/workspace/src/materialsystem/stdshaders/vshtmp9 -Wall -Wno-invalid-offsetof -Wno-multichar -Wno-overloaded-virtual -Wno-write-strings -Wno-unused-variable -Wno-unused-function -Winvalid-pch -Wswitch -Wno-unknown-pragmas -Wno-unused-parameter -Wno-unused-value -Wno-invalid-offsetof -Wno-float-equal -Wno-reorder -Werror=return-type -fdiagnostics-show-option -Wformat -Wformat-security -fvisibility=hidden -O2 -fno-strict-aliasing -ffast-math -fno-omit-frame-pointer -ftree-vectorize -fpredictive-commoning -funswitch-loops -pipe -fPIC -finline-functions -fno-tree-vectorize -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE -fpch-preprocess -std=gnu++11 -o @OBJ@ -c @SRC@
EOF

RETAIL="/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/stdshader_dx9.so"
MAP=$("$HERE/maps/merged.sh" stdshader_dx9)
PY="$SRC/devtools/bytematch/.venv-bms/bin/python"

exec "$PY" "$SWDIR/sweep.py" \
  --lane render-gb \
  --cmd "$CMDFILE" \
  --retail "$RETAIL" \
  --map "$MAP" \
  --out "$SRC/obj_logs/sweep_rgb" \
  "$@"

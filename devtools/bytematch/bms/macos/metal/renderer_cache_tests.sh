#!/bin/bash
# M7 fallback checks for damaged Metal caches on stage s5 (private bundle ID, saved renderer Metal), through
# mtlrun.py (nofocus launcher). The stage's archive and recipe list are backed up first and restored at the end.
set -u
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal
W=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-metal
R="python3 $W/devtools/bytematch/bms/macos/metal/mtlrun.py"
S=$L/s5
T=$L/m7/t
B=$T/s5_cache_backup
summary() { name=$1
  echo "== $name: $(tail -1 "$T/$name.log")"
  grep -h "^Renderer\|Renderer:\|\[tometal\] device\|pipeline recipes:\|pre-built" "$T/$name/stdout.log" | sort -u | sed 's/^/   /'
  echo "   archive shards rejected: $(grep -c 'unusable (' "$T/$name/stdout.log")"
  echo "   frames presented: $(grep -c 'GL_PRESENT' "$T/$name/stdout.log")"
  echo "   pending marker: $( [ -e "$S/bms/cfg/renderer_mac.pending" ] && echo yes || echo no); saved: $(head -1 "$S/bms/cfg/renderer_mac.cfg")"
  echo "   recipe list: $(stat -f %z "$S/bms/mtlpipelines.bin" 2>/dev/null || echo none) bytes; shards: $(ls "$S/bms/mtlpipelines" | wc -l | tr -d ' ')"
}
run() { name=$1; shift; rm -rf "${T:?}/$name"; $R "$S" "$T/$name" --frames 3000 --timeout 300 -- -gl_trace_frames "$@" > "$T/$name.log" 2>&1; summary "$name"; }

if [ ! -d "$B" ]; then
  mkdir -p "$B"
  cp -c -R "$S/bms/mtlpipelines" "$B/mtlpipelines"
  cp -c "$S/bms/mtlpipelines.bin" "$B/mtlpipelines.bin"
fi
printf 'renderer metal\n' > "$S/bms/cfg/renderer_mac.cfg"
rm -f "$S/bms/cfg/renderer_mac.pending"

# Every shard damaged: even-numbered ones get 4 KB of random bytes at the start, odd ones are cut to half.
python3 - "$S/bms/mtlpipelines" <<'EOF'
import os, sys
d = sys.argv[1]
for name in sorted(os.listdir(d)):
    p = os.path.join(d, name)
    idx = int(name.split(".")[0], 16)
    size = os.path.getsize(p)
    if idx % 2 == 0:
        with open(p, "r+b") as f:
            f.write(os.urandom(min(4096, size)))
    else:
        os.truncate(p, size // 2)
print("damaged", len(os.listdir(d)), "shards")
EOF
run t10-corrupt-shards                 # every shard damaged, recipe list intact: Metal starts, shards rebuilt
run t10b-after-rebuild                 # the next start reads the rebuilt shards
head -c 8192 /dev/urandom > "$S/bms/mtlpipelines.bin"
run t11-garbage-recipes                # recipe list replaced by random bytes: 0 recipes, Metal starts

# Restore the stage's caches.
rm -rf "${S:?}/bms/mtlpipelines" "${S:?}/bms/mtlpipelines.bin"
cp -c -R "$B/mtlpipelines" "$S/bms/mtlpipelines"
cp -c "$B/mtlpipelines.bin" "$S/bms/mtlpipelines.bin"
echo "restored the stage's archive and recipe list"

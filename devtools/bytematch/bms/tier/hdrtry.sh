#!/bin/bash
# Recompile a list of objects from another (read-only) build tree with one header replaced, to
# measure a shared-header change without rebuilding that tree.
# usage: hdrtry.sh <tag> <tree> <variant> <objlist> <header rel path> <alt header>
#   <objlist>: object paths relative to <tree> (e.g. ./game/server/obj_<variant>_srv_server_bms/x.o)
# The tree is mounted read-only at /workspace/src with <alt header> bound over <header>; compile
# lines come from <tree>/obj_bms/<variant>/logs/*.log. Objects go to obj_logs/hdr/<tag>/<same
# relative path>. Env: JOBS (default 3), IMAGE, XFLAGS (extra gcc flags; dumps go to the object's
# output dir). <header> may be '-' to compile without a replacement.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
T=$1; TREE=$(cd "$2" && pwd); V=$3; LIST=$4; HDR=$5
ALT=; [ "$HDR" = - ] || ALT=$(cd "$(dirname "$6")" && pwd)/$(basename "$6")
OUT=$SRC/obj_logs/hdr/$T; mkdir -p "$OUT"
JOB=$OUT/jobs.sh; : > "$JOB"
while read -r o; do
  o=${o#./}; od=$(dirname "$o"); proj=$(dirname "$od"); objdir=$(basename "$od"); b=$(basename "$o")
  line=$(grep -h -m1 -F -- "-o $objdir/$b -c " "$TREE"/obj_bms/"$V"/logs/*.log | sed -E 's/^echo "[^"]*"; //; s/^mkdir -p [^&]*&& //') || true
  # objects make did not rebuild in <variant> have their compile line in an earlier variant's log
  [ -n "$line" ] || line=$(grep -h -m1 -E -- "-o obj_[^ /]*${objdir#obj_$V}/${b//./\\.} -c " "$TREE"/obj_bms/*/logs/"${proj//\//_}"__*.log | sed -E 's/^echo "[^"]*"; //; s/^mkdir -p [^&]*&& //') || true
  # last resort: flags from any TU of the same object dir, source path from another config's line
  if [ -z "$line" ]; then
    csrc=$(grep -h -m1 -oE -- "-o obj_[^ /]*/${b//./\\.} -c [^ ]+" "$TREE"/obj_bms/*/logs/"${proj//\//_}"__*.log | head -1 | sed -E 's/.* -c //') || true
    any=$(grep -h -m1 -E -- "-o obj_[^ /]*${objdir#obj_$V}/[^ ]+\.o -c " "$TREE"/obj_bms/*/logs/"${proj//\//_}"__*.log | head -1 | sed -E 's/^echo "[^"]*"; //; s/^mkdir -p [^&]*&& //') || true
    [ -n "$csrc" ] && [ -n "$any" ] && line=$(echo "$any" | sed -E "s# -c [^ ]+# -c $csrc#")
  fi
  [ -n "$line" ] || { echo "no compile line for $o" >&2; continue; }
  # a force-included PCH (.gch) was built with the original header and would hide the change
  case "$line" in *" -include "*) echo "skipped (PCH) $o" >&2; continue;; esac
  mkdir -p "$OUT/$od"
  line=$(echo "$line" | sed -E "s# -MMD -MP -MF [^ ]+ -MT [^ ]+ -o [^ ]+ # -o /out/$o #")
  [ -z "${XFLAGS:-}" ] || line="$line $XFLAGS -dumpdir /out/$od/"
  printf 'cd /workspace/src/%s && %s > /out/%s.log 2>&1 || echo "FAIL %s"\n' "$proj" "$line" "$o" "$o" >> "$JOB"
done < "$LIST"
echo "$(wc -l < "$JOB") compiles"
MNT=(-v "$TREE":/workspace/src:ro -v "$OUT":/out)
[ -z "$ALT" ] || MNT+=(-v "$ALT":/workspace/src/"$HDR":ro)
docker run --rm --platform linux/amd64 --cpus "${CPUS:-2}" --name "tier-hdr-$T-$$" "${MNT[@]}" "$IMAGE" \
  bash -c "tr '\n' '\0' < /out/jobs.sh | xargs -0 -P ${JOBS:-3} -I{} bash -c '{}'"

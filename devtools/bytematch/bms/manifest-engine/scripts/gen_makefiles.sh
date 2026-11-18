#!/bin/bash
# Copy the pristine 2018 leak and generate its linux32 VPC makefiles (client and /dedicated variants)
# inside the scout SDK image. vpc_linux comes from the Linux lane's build of external/vpc; it exits
# silently unless /proc/cpuinfo reports SSE, hence the fake cpuinfo mount.
#
# usage: gen_makefiles.sh [workdir]   (default /Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine)
set -euo pipefail
W=${1:-/Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine}
LEAK=/Users/yashsingh/p/sco/source-engine-2018-hl2_src
LANE_LINUX=/Volumes/Expansion/mac-ports/blackmesa-work/linux/leak/src/devtools/bin
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk:0.20221019.0}
mkdir -p "$W/leak"
rsync -a --exclude .git "$LEAK/" "$W/leak/src/"
cp "$LANE_LINUX/vpc_linux" "$W/leak/src/devtools/bin/"
cp /Volumes/Storage/sco/bms-survey/linux-scratch/fake_cpuinfo "$W/fake_cpuinfo"
# ivp is not in the leak; projects that pull it as a dependency stop vpc, so run in two batches
A="+tier0 +vstdlib +tier1 +tier2 +tier3 +mathlib +appframework +bitmap +vtf +dmxloader +choreoobjects +bzip2
   +matsys_controls +vgui_controls +shaderlib +particles +replay_common +vpklib +engine +dedicated +datacache"
B="+materialsystem +studiorender +soundemittersystem +scenefilecache +replay +shaderapiempty +filesystem_stdio
   +jpeglib +lzma"
docker run --rm --platform linux/amd64 -v "$W/leak/src":/workspace/src -v "$W/fake_cpuinfo":/proc/cpuinfo:ro \
  -w /workspace/src "$IMAGE" bash -c "
    for d in '' /dedicated; do
      ./devtools/bin/vpc_linux /linux32 \$d /f /nop4 $(echo $A) /mksln me_a > /tmp/a.log 2>&1 || true
      ./devtools/bin/vpc_linux /linux32 \$d /f /nop4 $(echo $B) /mksln me_b > /tmp/b.log 2>&1
      grep -h 'Saving makefile' /tmp/a.log /tmp/b.log | wc -l
    done"

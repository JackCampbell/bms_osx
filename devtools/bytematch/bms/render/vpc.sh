#!/bin/bash
# Regenerate the makefiles of render projects only (after adding $File entries to their .vpc),
# with the leak VPC the build lane uses. usage: vpc.sh [project ...]  (default stdshader_dx9)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$(cd "$HERE/../../../.." && pwd)
LB=$SRC/devtools/bytematch/bms/linux
IMAGE=${IMAGE:-registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0}
VPCBIN=${VPCBIN:-/Volumes/Expansion/mac-ports/blackmesa-work/build/vpc/vpc_linux_leak}
PROJS=${*:-stdshader_dx9}
plus=$(for p in $PROJS; do printf '+%s ' "$p"; done)
mkdir -p "$SRC/obj_logs"
docker run --rm --cpus "${CPUS:-2}" --name render-vpc-$$ --platform linux/amd64 -v "$SRC":/workspace/src -v "$VPCBIN":/vpc_linux:ro \
  -v "$LB/fake_cpuinfo":/proc/cpuinfo:ro "$IMAGE" bash -c \
  "cd /workspace/src && /vpc_linux /linux32 /f /nop4 $plus /mksln render_vpc" > "$SRC/obj_logs/vpc_render.log" 2>&1
grep -E 'Saving makefile|ERROR|missing' "$SRC/obj_logs/vpc_render.log" | head
rm -f "$SRC"/render_vpc*.mak

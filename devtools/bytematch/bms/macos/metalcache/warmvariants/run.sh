#!/bin/bash
set -euo pipefail
lane=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r11-warmvariants
docker run --rm --platform linux/amd64 --cpus 2 --name "bms-r11-warmvariants-linux-$$" \
  -v /Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r11-warmvariants:/workspace/src:ro -v "$lane/linux:/out" \
  registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0 bash /out/rebuild.sh

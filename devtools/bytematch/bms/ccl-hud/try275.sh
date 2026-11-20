#!/bin/bash
# Recompile TU 275 and print the number of differing lines for each function regex given.
# usage: try275.sh REGEX [...]
cd "$(dirname "$0")/../../../.." || exit 1
devtools/bytematch/bms/ccl-hud/cc.sh game/client/bms/init_0275_bms_ui_controllerinfo.cpp || exit 1
for re in "$@"; do
  out=$(devtools/bytematch/.venv-bms/bin/python devtools/bytematch/bms/ccl-hud/fd.py \
    game/client/obj_hud/init_0275_bms_ui_controllerinfo.o "$re" 3000 2>&1)
  printf '%-40s %s  diff lines %s\n' "$re" "$(echo "$out" | grep -m1 '^==' | grep -o 'ours=[0-9]*')" \
    "$(echo "$out" | grep -c '^\*')"
done

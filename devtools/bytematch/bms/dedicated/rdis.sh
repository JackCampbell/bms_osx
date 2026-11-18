#!/bin/bash
# Intel-syntax disassembly of a retail address range (default dedicated_srv.so).
# usage: rdis.sh <lo> <hi> [module.so]
R=${3:-/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/dedicated_srv.so}
/opt/homebrew/opt/llvm/bin/llvm-objdump -d -C --no-show-raw-insn --x86-asm-syntax=intel \
  --start-address=$1 --stop-address=$2 "$R" | tail -n +7 | grep -vE '^\s+[0-9a-f]+:\s+nop$'

#!/bin/bash
# od.sh OBJ SYM : intel disassembly of one symbol, no addresses noise
/opt/homebrew/opt/llvm/bin/llvm-objdump -d --no-show-raw-insn -r -M intel --disassemble-symbols="$2" "$1" | sed -n '/^[0-9a-f]* </,$p' | sed -E 's/<[^>]*\+(0x[0-9a-f]+)>/<+\1>/'

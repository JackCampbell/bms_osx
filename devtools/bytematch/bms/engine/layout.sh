#!/bin/bash
# Dump clang record layouts (i386 Linux, engine_srv defines) of the classes a TU sees.
# usage: layout.sh <engine/file.cpp> <ClassRegex>
#        VTABLE=1 layout.sh <engine/file.cpp> <Class>   -> "slot name" lines of Class's vtable group
# Prints "*** Dumping AST Record Layout" blocks whose record name matches the regex.
# Env: MAK (makefile for the defines, default engine_linux32_srv.mak), SYSROOT (scout headers, default the manifest lane's export), CLANG (Homebrew LLVM).
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
S=${SYSROOT:-/Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine/sysroot}
CLANG=${CLANG:-/opt/homebrew/opt/llvm/bin/clang++}
SRC=$1; PAT=$2
DEFS=$(grep -E '^DEFINES *\+?= .*-DNDEBUG' "$L/engine/${MAK:-engine_linux32_srv.mak}" | head -1 | sed -E 's/^DEFINES *\+?= *//')
INCS="-I$L/common -I$L/public -I$L/public/tier0 -I$L/public/tier1 -I$L/engine -I$L/engine/audio -I$L/engine/audio/private -I$L/engine/audio/public -I$L/vgui2/include -I$L/vgui2/controls"
if [ -n "$VTABLE" ]; then DUMP="-Xclang -fdump-vtable-layouts -fdelayed-template-parsing -S -emit-llvm -o /dev/null"; else DUMP="-fsyntax-only -Xclang -fdump-record-layouts-complete -Xclang -fdump-record-layouts"; fi
cd "$L/engine"
$CLANG -target i386-pc-linux-gnu -std=gnu++11 -w -ferror-limit=0 $DUMP \
  $DEFS -DGNUC -DNO_HOOK_MALLOC -D_GLIBCXX_USE_CXX11_ABI=0 -DVPROF_LEVEL=1 -D__restrict= -D__restrict__= \
  -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE $INCS \
  -isystem "$S/usr/include/c++/4.8" -isystem "$S/usr/include/x86_64-linux-gnu/c++/4.8/32" \
  -isystem "$S/usr/include/c++/4.8/backward" -isystem "$S/usr/include/i386-linux-gnu" -isystem "$S/usr/include" -isystem "$S/usr/include/SDL2" -isystem "${SDLSHIM:-/Volumes/Expansion/mac-ports/blackmesa-work/engine-r3/sdlshim}" \
  -nostdinc++ "$L/$SRC" 2>${ERRLOG:-/dev/null} | if [ -n "$VTABLE" ]; then python3 "$HERE/vtfilter.py" "$PAT"; else
  awk -v pat="$PAT" '
  /^\*\*\* Dumping AST Record Layout/ { buf=$0; keep=0; next }
  buf!="" && /^ *0 \| / && !hdr { hdr=1; name=$0; sub(/^ *0 \| /,"",name); keep=(name ~ pat) }
  { if (buf!="") buf=buf "\n" $0 }
  /^ *\| \[sizeof=/ { if (keep) print buf "\n"; buf=""; hdr=0; keep=0 }'
fi

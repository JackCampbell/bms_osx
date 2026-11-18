#!/bin/bash
# Dump clang record layouts (i386 Linux, engine_srv defines) of the classes a TU sees.
# usage: layout.sh <engine/file.cpp> <ClassRegex>
# Prints "*** Dumping AST Record Layout" blocks whose record name matches the regex.
# Env: SYSROOT (scout headers, default the manifest lane's export), CLANG (Homebrew LLVM).
HERE=$(cd "$(dirname "$0")" && pwd)
L=$(cd "$HERE/../../../.." && pwd)
S=${SYSROOT:-/Volumes/Expansion/mac-ports/blackmesa-work/manifest-engine/sysroot}
CLANG=${CLANG:-/opt/homebrew/opt/llvm/bin/clang++}
SRC=$1; PAT=$2
DEFS=$(grep -m1 '^DEFINES += ' "$L/engine/engine_linux32_srv.mak" | sed -n '2p;' ; sed -n '/^else/,/^endif/p' "$L/engine/engine_linux32_srv.mak" | grep '^DEFINES' | sed 's/^DEFINES += //')
INCS="-I$L/common -I$L/public -I$L/public/tier0 -I$L/public/tier1 -I$L/engine -I$L/engine/audio -I$L/engine/audio/private -I$L/engine/audio/public -I$L/vgui2/include -I$L/vgui2/controls"
cd "$L/engine"
$CLANG -target i386-pc-linux-gnu -std=gnu++11 -fsyntax-only -w -ferror-limit=0 \
  -Xclang -fdump-record-layouts-complete -Xclang -fdump-record-layouts \
  $DEFS -DGNUC -DNO_HOOK_MALLOC -D_GLIBCXX_USE_CXX11_ABI=0 -DVPROF_LEVEL=1 \
  -Usprintf -Ustrncpy -UPROTECTED_THINGS_ENABLE $INCS \
  -isystem "$S/usr/include/c++/4.8" -isystem "$S/usr/include/x86_64-linux-gnu/c++/4.8/32" \
  -isystem "$S/usr/include/c++/4.8/backward" -isystem "$S/usr/include/i386-linux-gnu" -isystem "$S/usr/include" \
  -nostdinc++ "$L/$SRC" 2>/dev/null | awk -v pat="$PAT" '
  /^\*\*\* Dumping AST Record Layout/ { buf=$0; keep=0; next }
  buf!="" && /^ *0 \| / && !hdr { hdr=1; name=$0; sub(/^ *0 \| /,"",name); keep=(name ~ pat) }
  { if (buf!="") buf=buf "\n" $0 }
  /^ *\| \[sizeof=/ { if (keep) print buf "\n"; buf=""; hdr=0; keep=0 }'

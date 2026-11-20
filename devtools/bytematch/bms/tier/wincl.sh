#!/bin/bash
# Compile tier1/convar.cpp variants with win-r1's MSVC 2013 tier1 command line (bms-win-r1 bd3ee2c93,
# tier1/Release/_build.log) under wine, from the cvz snapshot. usage: wincl.sh <variant>...
# "base" is the snapshot's file; others are variants/cvz_<v>/tier1/convar.cpp (or variants/cvz for "zero").
set -euo pipefail
C=/Volumes/Expansion/mac-ports/blackmesa-work/tier-r3/cv
S=$C/snap/cvz
T=~/.cache/source-bytematch/toolchain/win32
VS=$T/vs2013u5
WB="$T/wine-stable-11.0_1/Wine Stable.app/Contents/Resources/wine/bin"
CI=/Users/yashsingh/.t3/worktrees/source-engine/bms-win-r1/devtools/bytematch/bms/win/compat-include
export WINEPREFIX=/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
export WINEDLLOVERRIDES="msvcr120,msvcp120=n;msxml6=n,b;mscoree,mshtml=;winemenubuilder.exe=d"
zp() { echo "Z:$1" | tr / '\\'; }
export INCLUDE="$(zp $VS/VC/include);$(zp $VS/sdk71a/Include);$(zp $CI)"
export LIB="$(zp $VS/VC/lib);$(zp $VS/sdk71a/Lib)"
unset CL _CL_ LINK _LINK_
mkdir -p $C/out/win
FLAGS='/nologo /c /O2 /Ob2 /Oi /Ot /GF /MT /Gy /arch:SSE /fp:fast /Zc:forScope /GR /Gd /TP /FC /Z7 /W4 /Zc:wchar_t /GS /wd4316 /Zo /Oy- /Gw /Zc:inline /DVPC /DWIN32 /D_WIN32 /DNDEBUG /D_LIB /D_CRT_SECURE_NO_DEPRECATE /D_CRT_NONSTDC_NO_DEPRECATE /D_ALLOW_RUNTIME_LIBRARY_MISMATCH /D_ALLOW_ITERATOR_DEBUG_LEVEL_MISMATCH /D_ALLOW_MSC_VER_MISMATCH /DCOMPILER_MSVC32 /DCOMPILER_MSVC /D_DLL_EXT=.dll /DLIBNAME=tier1 /DBINK_VIDEO /DAVI_VIDEO /DWMV_VIDEO /DDEV_BUILD /DFRAME_POINTER_OMISSION_DISABLED /DTIER1_STATIC_LIB /D_USING_V110_SDK71_ /D_MBCS /DRAD_TELEMETRY_DISABLED /I..\common /I..\public /I..\public\tier0 /I..\public\tier1 /errorReport:none'
for v in "$@"; do
  case $v in base) src=$S/tier1/convar.cpp ;; zero) src=$C/variants/cvz/tier1/convar.cpp ;; *) src=$C/variants/cvz_$v/tier1/convar.cpp ;; esac
  cp "$src" "$S/tier1/convar_w_$v.cpp"
  bat=$S/tier1/wincl_$v.bat
  printf '@echo off\r\ncd /d %s\r\n"%s" %s /Fo%s convar_w_%s.cpp\r\nexit /b %%ERRORLEVEL%%\r\n' \
    "$(zp $S/tier1)" "$(zp $VS/VC/bin/cl.exe)" "$FLAGS" "$(zp $C/out/win/$v.obj)" "$v" > "$bat"
  "$WB/wine" cmd /c "$(zp $bat)" 2>&1 | grep -v '^convar_w_' | tail -5 || true
  rm -f "$bat" "$S/tier1/convar_w_$v.cpp"
  ls -la $C/out/win/$v.obj
done

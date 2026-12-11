# Win32 rebuild of the skipped modules

I compared 40 linked x86 images against depot 362894, build 26713286. The build used MSVC 18.00.40629, SDK 7.1A and a headless Wine prefix. I ran the compiler and linker only. I did not run the game, exercise graphics or audio, or test the tools at runtime.

## Results

The matcher searches the retail image for each rebuilt function after masking address fields. The percentage uses rebuilt function bytes as the denominator. Strict matches also require a name and compatible targets. A missing map prevents that check. These figures cannot establish whole-file identity.

| Module | Previous result | Functions found | Bytes found | Coverage | Strict |
|---|---|---:|---:|---:|---:|
| GameUI2 | Failed to link | 3,191/3,237 | 418,594/430,833 | 97.1592% | 2,221 |
| BlackMesaUI | No Win32 build | 405/457 | 69,433/93,623 | 74.1623% | 50 |
| vaudio_vorbis | No Win32 build | 40/43 | 1,854/3,090 | 60.0000% | 35 |
| soundsystem | Missing mss32.lib | 282/305 | 29,197/29,355 | 99.4618% | No map |
| dmxedit | Missing Lua library | 7,281/8,233 | 1,175,717/1,213,159 | 96.9137% | No map |
| hlfaceposer | 87/94 sources compiled | 5,764/6,144 | 1,125,532/1,143,612 | 98.4190% | No map |
| dedicated | 99.9830%, one compile failure | 4,118/4,119 | 575,090/575,188 | 99.9830% | 4,055 |
| elementviewer | 94.4712%, incomplete sfmobjects | 11,277/12,767 | 1,763,944/1,867,176 | 94.4712% | No map |
| GameUI | 99.0134%, 6,067 strict | 6,496/6,592 | 1,067,396/1,077,207 | 99.0892% | 6,068 |
| filesystem_stdio | 99.9968%, 1,355 strict | 1,446/1,448 | 219,309/219,414 | 99.9521% | 1,361 |
| 30 SDK tools | 96.5805%, 1,289 strict | 25,103/28,020 | 4,647,864/4,811,248 | 96.6041% | 1,332 |

Integration 9 measured the 30 tools at 25,034/27,958 functions and 4,644,256/4,808,688 bytes. All changes in those totals come from vpk. Linking the cached Crypto++ library and its existing channel adapter replaced forced links in vpk and filesystem_stdio. The vpk count went from 689/806 to 758/868. Against integration 12, filesystem_stdio gained 1,599 matching bytes and 1,697 total bytes. The two misses are the Crypto++ and ConCommand destructors.

The SDK bitmap archive supplied the actual S3TC encoder objects. The vtf2tga link map assigns S3TCencode to nvtc_S3_intrf.obj. The sound system has no Miles references and the retail DLL imports no Miles library. Faceposer now uses the engine's localization interface and defines the camera state required by the shared model renderer. The SDK headers supply the missing phoneme extractor declarations. All six sfmobjects sources compile. The VPC reader now honors the file-level exclusion of sys_linux.cpp in dedicated.

I compared the same integration 12 GameUI image with both matchers. Only vgui::TreeNode::OnKeyCodeTyped changed, gaining 817 bytes. The old decoder treated inline switch data as a relative branch. The regression test changes an unrelocated index byte and checks that the matcher rejects it.

The three new DLLs export CreateInterface. All 559 imports outside kernel32.dll resolve against the supplied DLLs, including six EGL ordinals. Import libraries use names and ordinals only. The Qt build compiles the project sources, four generated moc files and newly written GLES shaders. It uses the supplied Qt 5.9.9 headers and generated sources, so the Win32 Qt configuration and ANGLE shared texture path still need runtime testing.

The first linked Vorbis build scored 38/43 functions, 1,618/3,090 bytes and 33 strict matches with the same local map. The cleanup and decoder factory changes recovered two functions. Init and Decode still differ, and the compiler emits ReadMore separately. The decoder keeps its bounds and null checks.

## Reproduction

Run in Bash from a clean, dedicated checkout. The builder replaces project Release directories with links into the output directory. The local toolchain cache, survey maps, SDK 2013 public headers, Xiph headers, Qt 5.9.9 source tree, Qt 5 rcc, LLVM, pefile and Capstone must be present. The default paths are in the builders. Set BMS_QT_MOC to a native Qt 5.9.9 moc to regenerate the four files instead of using the cached project sources.

```bash
set -eo pipefail
B=devtools/bytematch/bms
W=/Volumes/Expansion/mac-ports/blackmesa-work/windows
D=$(mktemp -d /tmp/bms-win.XXXXXXXX)
export BMS_INT9_PREFIX="$D/prefix" BMS_WINEPREFIX="$D/prefix"
export BMS_INT9_PDB="$D/pdb" BMS_INT9_OUT="$D/out"
cp -R "$W/prefix-int12" "$D/prefix"
grep -F '"Graphics"="null"' "$D/prefix/user.reg"
ln -sfn "$PWD" "$D/prefix/drive_c/Jenkins/workspace/bms_win32/src"

python3 -m unittest discover -s "$B/win" -p test_win.py -v
main=(gameui2 vaudio_vorbis dedicated gameui blackmesaui)
sdk=($(PYTHONPATH="$B/win9" python3 -c 'import check_rebuild as c; print(*c.SDK)'))
# Skip the next two commands if lib/common/lua.lib already exists.
curl -fsSL https://www.lua.org/ftp/lua-5.1.1.tar.gz -o "$D/lua.tar.gz"
python3 "$B/win9/build_lua.py" "$D/lua.tar.gz"
tools=("${sdk[@]}" elementviewer filesystem_stdio soundsystem hlfaceposer dmxedit)
python3 -u "$B/win9/build9.py" --no-ftol3 "${main[@]}" | tee "$D/main.log"
python3 -u "$B/win9/measure9.py" "${main[@]}"
python3 -u "$B/win9/build9.py" --no-ftol3 --r1 --reuse-deps "${tools[@]}" | tee "$D/tools.log"
python3 -u "$B/win9/measure9.py" --r1 "${tools[@]}"
if grep -E 'rc=[1-9]|FAILED|missing (source|object)' "$D/main.log" "$D/tools.log"; then exit 1; fi
python3 "$B/win9/check_rebuild.py" --int9 "$W/int9-out/FD/measure"
```

The commands omit the legacy ftol3 extraction and use no forced links. The checker reads the JSON measurements, checks the output paths and resolves imports while the Release links are in place.

## Lua and the three remaining blocked tools

The version in common/lua.h matches Lua 5.1.1. The helper checks the [official archive checksum](https://www.lua.org/ftp/) and compiles the 29 library units as C++ for the linkage used in dmxedit. The C build left 31 unresolved symbols. The C++ build linked without forced symbols.

The Express toolchain lacks MFC. Each StdAfx.cpp fails with C1083 for afxwin.h.

```bash
python3 "$B/win9/build9.py" --r1 --no-ftol3 --no-deps --files StdAfx.cpp hammer_dll filesystemopendialog qc_eyes
grep C1083 {hammer,utils/FileSystemOpenDialog,utils/qc_eyes}/Release/_build.log
```

# Win32 whole-file comparison for build 26713286

**No file matches the retail SHA-256.** The clean rebuild and follow-up links produced 77 of 98 files, up from 74 at `6ae6e47cf`. The number of files whose sections differ only in debug and export metadata rose from 11 to 26. All 11 earlier results held. In total, 28 files have identical raw `.text` payloads.

The [ledger](windows-raw.tsv) compares every file byte, including headers, alignment padding, certificates and overlays. Only SHA-256 equality earns `exact`. A missing, invalid or different file makes the comparison return 1.

| Inventory | Exact | Linked | Missing |
|---|---:|---:|---:|
| Original 84 survey targets in depot 362894 | 0 | 75 | 9 |
| Six other game and Valve files in depot 362894 | 0 | 2 | 4 |
| Platform files in depot 362891 | 0 | 0 | 8 |
| Total | 0 | 77 | 21 |

The [redistributable inventory](windows-redistributables.tsv) lists 122 other executables and DLLs including one x64 file. These vendor and runtime dependencies are outside the 98 targets.

## Section results

The `section_status` column compares section names, layout, flags and raw contents. The `metadata-only` classification requires every differing section byte to fall in the same recognized fields on both sides. Those fields are the debug and export directory timestamps and the CodeView RSDS GUID and age. PDB paths and section padding still count. This separate diagnostic leaves both SHA-256 inputs unchanged.

| File under bin | Previous code differences | Whole-file differences now | Retail certificate bytes |
|---|---:|---:|---:|
| mysql_wrapper.dll | 45,731 | 160 | 0 |
| shadercompile.exe | 0 | 161 | 0 |
| vrad.exe | 0 | 161 | 0 |
| vvis.exe | 0 | 161 | 0 |
| vtex_dll.dll | 164,372 | 185 | 0 |
| vtex.exe | 0 | 333 | 0 |
| mdllib.dll | 6,621 | 339 | 0 |
| soundsystem.dll | 56,730 | 340 | 0 |
| unitlib.dll | 0 | 345 | 0 |
| glview.exe | 115,263 | 348 | 0 |
| shaderapiempty.dll | 0 | 361 | 0 |
| splitskybox.exe | 0 | 370 | 0 |
| pfm2tgas.exe | 80,395 | 379 | 0 |
| vtf2tga.exe | 144,894 | 380 | 0 |
| height2normal.exe | 149,088 | 381 | 0 |
| height2ssbump.exe | 106,639 | 381 | 0 |
| mksheet.exe | 150,617 | 382 | 0 |
| normal2ssbump.exe | 149,278 | 408 | 0 |
| stdshader_dbg.dll | 1,114 | 10,384 | 10,344 |
| unicode.dll | 49,096 | 10,677 | 10,344 |
| scenefilecache.dll | 0 | 10,685 | 10,344 |
| launcher.dll | 82,797 | 10,688 | 10,344 |
| vstdlib.dll | 0 | 10,689 | 10,344 |
| soundemittersystem.dll | 0 | 10,711 | 10,344 |
| sourcevr.dll | 60,970 | 10,717 | 10,344 |
| tier0.dll | 0 | 10,732 | 10,344 |

The SDK tools now use separate math archives for the two generations of dispatch declarations. Their bitmap archive includes the local SDK compression libraries. VTF declares its byte-swap types before the header data maps. Other changes restore project library order, the x86 SourceVR interface slots, the defaulted ray tracer destructor and the declaration order used for shader constants and string literals. The Windows launcher uses its default game directory for the singleton mutex.

In mdllib.dll, moving the vertex accessor after the strip routines reduced the code differences from 6,621 bytes to 911. Both strip routines now store the vertex format flag in a local boolean before they calculate buffer offsets. That eliminated the remaining differences in the offset fixup loops.

Captioncompiler.exe and motionmapper.exe have exact code. Their startup banners contain dates emitted by `__DATE__`, so both stay outside the metadata-only count. Including the buffer header before the filesystem headers in motionmapper restored the order of the buffer and symbol table code.

## Remaining code differences

The counts below compare bytes at corresponding offsets and include any length difference. Moving a function can change thousands of offsets.

| File | Previous code differences | Current code differences | Current .rdata differences |
|---|---:|---:|---:|
| bms.exe | 9 | 9 | 53 |
| datacache.dll | 655 | 655 | 1,325 |
| vgui2.dll | 48,684 | 986 | 6,133 |
| inputsystem.dll | 10,474 | 7,988 | 7,280 |
| vbspinfo.exe | 96,208 | 10,303 | 6,670 |
| studiorender.dll | 113,887 | 112,034 | 763 |
| dmxconvert.exe | 370,915 | 197,310 | 5,814 |
| ServerBrowser.dll | 409,685 | 408,224 | 7,405 |

Code differences increased in dmxedit.exe by 6, engine.dll by 1, GameUI.dll by 305, materialsystem.dll by 6, stdshader_dx6.dll by 8, stdshader_dx9.dll by 3, vpk.exe by 6, vrad_dll.dll by 3, client.dll by 211 and server.dll by 235. The ledger includes these results.

- In bms.exe all nine differing code bytes point to seven reordered KERNEL32 imports. Compiler and library ordering experiments did not recover the order. The source resource script supplies a Valve icon group and no corresponding version resource. Its resource section has 32,632 virtual bytes versus 413,944 in retail. Hammer also lacks the retail icons.
- Datacache has the same code length and relocations. All differing code bytes are in 276 references to 69 studio byte-swap maps and 69 references to their names. The compiler still emits them in a different order.
- VGUI and the material surface use the wide Windows glyph API. The x86 surface methods use the texture dictionary naming convention. All 986 remaining differing code bytes in vgui2.dll are part of addresses. The language strings and scheme data still appear in a different order. Inputsystem still has differences in its controller methods.
- The client, server and engine have extensive code and data differences. The UI uses cached Qt 5.9.9 headers and locally generated moc files. The build uses local Lua, the existing Crypto++ adapter and Win32 stand-ins. Vendor import libraries use export names and ordinals, without extracting implementation code from the game.

## Whole-file blockers

All 77 linked images differ in COFF time and PDB ID. The PDB age differs in 69 files and the Rich header inputs differ in 75. The original PDB history and link times are unavailable. In the earlier comparison at `6ae6e47cf`, two links of shadercompile.exe with identical objects differed at 23 offsets. Their SHA-256 digests were `d19c6b923395db233517d4c8fb4627de738576e18b7da3a9fb1ba7522aff7e34` and `e9483bf40258ac819e4798efbadd080aed7a5a8f8711a9e3b970f9d65c67f0c8`.

The DX9 and debug shader DLLs have the same Rich header inputs as retail. In the debug shader project, linking `oldnames.lib` between `libcmt.lib` and `kernel32.lib` restored the input order. That leaves 40 differing bytes in the whole file outside the missing 10,344-byte certificate table.

The Win32 builders take the unmodified x86 conversion object from the local MSVC 2013 Update 5 `libcmt.lib`. Its SHA-256 is `0d9d9c83fa9aa01977abababe9019ce8c9f0ba36194deb8136e1c04b9beb9d70`. The assembler build is 21005. The original private object used 21210. The difference can also move the PE header.

Retail has 10,344-byte Authenticode tables in 28 of these files. The rebuilt images are unsigned. I did not copy reference bytes, timestamps, PDB identifiers, certificates or Rich records into the builds or patch any binaries.

## Available sources and missing projects

The build now links demoinfo.exe and sqlwrapper.dll from the older project sources with VS2013. A separate Win32 datamodel.dll project exposes the existing data model and element framework singletons through CreateInterface. These three builds differ from the VS2003 originals. The current data model lacks the original Parsifal dependency.

The [target manifest](../win9/win32-targets.tsv) lists the 21 remaining gaps. The Express installation lacks MFC. Hammer DLL, FileSystemOpenDialog and QC_Eyes stop in StdAfx.cpp with C1083 for afxwin.h. The QuickTime sources compile but LINK reports LNK1181 for QTMLClient.lib. An isolated dmserializers DLL probe left 80 unresolved symbols including private CDmAttribute methods. Linking a second private copy of the data model would give it separate global state. The old vtex.dll interface differs from the current vtex_dll.dll. The other missing entries lack the corresponding source projects or older toolchains.

## Reproduction

Run from the repository root on a case-insensitive filesystem with the local Wine, VS2013 Update 5, SDK 7.1A, LLVM, Qt and SDK caches described in the [Win32 recheck](windows-recheck.md). The driver creates disposable source trees, copies a headless Wine prefix, checks and builds Lua 5.1.1, then runs both project readers. It prints the build directory and pinned source revision.

```bash
B=devtools/bytematch/bms
python3 -m unittest discover -s "$B/win" -p test_win.py -v
python3 -m unittest discover -s "$B/win9" -p 'test_*.py' -v
bash "$B/win9/build_raw.sh" /tmp/bms-win-4a4f852d/lua.tar.gz
```

The legacy shaders use the public, common, tier1 and materialsystem trees from `3bf9df6b2785fa6d951086978a3e66f49427166a` with the current project readers and rebuilt base libraries. Their objects are separate from DX9.

The first clean build reproduced the previous 74 links and 11 metadata-only results. An edit to the running driver interrupted the transition to the legacy stage. Running that stage separately completed the baseline. The driver now parses both stages up front and pins the revision used by both archives and the comparison. A failed compilation stops the driver before it can link old objects. Compile-only dependency probes still report missing headers.

The second run started with a new archive at `df3dd6abd` and an empty output tree. I applied the later source changes through `91399d6e8` in the disposable archive, then recompiled the affected launcher, debug shader, VGUI, server browser, material surface, datacache and motionmapper projects and linked the additional data model project. After the combined run finished, I rebuilt the debug shader once more with the library order from `81077a812`. The ledger includes these follow-up builds. I did not repeat the entire clean build at the final revision. The earlier incremental survey supplied no objects. I checked all 98 retail and 77 rebuilt hashes independently with `shasum -a 256`. I also checked each of the 26 metadata-only results byte by byte against the debug and export directory offsets. These are static file comparisons. I did not run the game.

To repeat the comparison while the disposable outputs remain available, run the following command.

```bash
B=devtools/bytematch/bms
D=/tmp/bms-raw.W7y8SPGu
python3 "$B/win9/raw_pe.py" --out "$D/out" --legacy-out "$D/legacy-out" \
  --unlisted "$D/windows-redistributables.tsv" > "$D/windows-raw.tsv"
```

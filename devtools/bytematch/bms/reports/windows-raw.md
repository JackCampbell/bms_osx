# Win32 whole-file comparison for build 26713286

No rebuilt file has the retail SHA-256. The [file ledger](windows-raw.tsv) records each retail digest, the rebuilt digest when available, both lengths, byte differences and the missing inputs or differing PE fields. The comparison includes headers, padding, debug records, certificates and all bytes after the last section. It returns status 1 for any difference, missing project or invalid build.

| Inventory | Exact | Linked | Missing |
|---|---:|---:|---:|
| Original 84 survey targets in depot 362894 | 0 | 73 | 11 |
| Six other game and Valve files in depot 362894 | 0 | 1 | 5 |
| Platform files in depot 362891 | 0 | 0 | 8 |
| Total | 0/98 | 74 | 24 |

The [redistributable inventory](windows-redistributables.tsv) lists the other 122 DLLs and executables in the Windows depot, including one x64 file. These are vendor and Steam runtime dependencies. They contribute no matches to the count.

## Closest rebuilds

All 11 files below have the retail bytes in every section except `.rdata`. I checked the differing section offsets against the PE debug and export directory timestamps and the CodeView GUID and age fields. These fields account for all 25 or 29 differing bytes in each `.rdata`. The whole-file count also includes the headers and any certificate bytes.

| File under bin | Different bytes in the complete file | Retail certificate bytes |
|---|---:|---:|
| shadercompile.exe | 161 | 0 |
| vrad.exe | 161 | 0 |
| vvis.exe | 161 | 0 |
| vtex.exe | 333 | 0 |
| unitlib.dll | 345 | 0 |
| shaderapiempty.dll | 361 | 0 |
| splitskybox.exe | 370 | 0 |
| scenefilecache.dll | 10,681 | 10,344 |
| vstdlib.dll | 10,689 | 10,344 |
| soundemittersystem.dll | 10,711 | 10,344 |
| tier0.dll | 10,732 | 10,344 |

The launcher manifests come from the project's XML and the SDK resource compiler. The scene and sound caches depended on the order in which MSVC saw the buffer, checksum, expression evaluator and console variable declarations. In shaderapiempty, the order of the interface and tier0 archives determined the Windows import table. Making the two-argument shadow filter override private in the implementation class put its decorated name before the public overload. Calls through the public interface retain the same slots. In tier0 and datacache the Darwin additions had shifted source lines that Windows records in the executable. The Win32 builds now use the earlier line numbers.

## Inputs that prevent identity

Every linked image has a different COFF timestamp and PDB identifier. I repeated the shadercompile launcher link with the same object files. The two unsigned executables differed at 23 positions. The first digest was `d19c6b923395db233517d4c8fb4627de738576e18b7da3a9fb1ba7522aff7e34` and the second was `e9483bf40258ac819e4798efbadd080aed7a5a8f8711a9e3b970f9d65c67f0c8`. The retail digest is `61aeba1034714b465e3c58fe90e37548dbc715bfd2702e13969b6d9e74d5d5e9`. The PDB age differs in 62 of the 74 links. The original Jenkins PDB history and link times are unavailable. The recreated project paths agree with retail.

The linker also records the compiler and assembler inputs in the Rich header. The builders now extract the unmodified x86 conversion object from the local MSVC 2013 Update 5 `libcmt.lib`. Its SHA-256 is `0d9d9c83fa9aa01977abababe9019ce8c9f0ba36194deb8136e1c04b9beb9d70`. It carries MASM build 21005. The private object used by Jenkins carried 21210. That distinction changes the Rich entries and can move the start of the PE header. I removed an empty debug marker object from 16 Release links whose C++ input counts were one too high. This restored the DX9 shader Rich entries. Of the 74 links, only the DX9 and debug shader DLLs now agree on those entries. The change increased the raw difference count for six files, including the three editors. The ledger keeps those results. The old retail extraction and PE rewriting helpers were not used.

For 28 linked files, retail includes a 10,344-byte Authenticode certificate table. The builds are unsigned. The original signing and timestamping inputs are unavailable. No certificate, timestamp, GUID or Rich record was transplanted.

Another 63 linked files still have code differences. The ledger counts unequal bytes at corresponding offsets plus any length difference. A single layout change can move many bytes. Some specific remaining differences follow.

- The nine code bytes in bms.exe are references to reordered KERNEL32 imports. The launcher resource section has 32,632 bytes of virtual data against 413,944 in retail. The source icon group and version resources differ. Hammer also lacks the retail icon set.
- In datacache.dll the compiler emits the studio byte-swap data maps in a different order. The first code differences in mdllib.dll occur in CMdlStripInfo::StripOptimizedModelBuffer. Both DLLs match retail in code section length.
- The modern shader interfaces no longer declare the fixed-function methods used by the DX6 through DX8 projects. I built them with the older source snapshot below. These links still differ in code and data. The engine, client and server also have substantial code and data differences.
- The UI build uses cached Qt 5.9.9 headers and project-generated moc files. The tools use SDK bitmap encoder objects, locally built Lua and the existing Crypto++ adapter. The builders use vendor export names and ordinals for import libraries. They do not take code from the game images. The client still uses the existing Win32 stand-ins.

The 24 missing entries have individual reasons in the [target manifest](../win9/win32-targets.tsv). Hammer DLL, FileSystemOpenDialog and QC_Eyes fail at StdAfx.cpp with C1083 for afxwin.h. The Express installation lacks MFC. QuickTime compiles but LINK reports LNK1181 for QTMLClient.lib. The 20 other entries lack matching projects or older toolsets. The current datamodel and dmserializers projects produce static libraries. The current vtex_dll project builds vtex_dll.dll. The older vtex.dll came from a different toolchain.

## Reproduction

Run from the repository root with the local Wine, VS2013 Update 5, SDK 7.1A, LLVM, Qt and SDK caches described in the [Win32 recheck](windows-recheck.md). The build script archives committed sources into a fresh temporary directory, copies a headless Wine prefix, builds Lua from the checked 5.1.1 archive and calls both VPC builders. It prints the build directory. Use a case-insensitive filesystem for the source archives.

```bash
B=devtools/bytematch/bms
python3 -m unittest discover -s "$B/win" -p test_win.py -v
python3 -m unittest discover -s "$B/win9" -p test_raw_pe.py -v
bash "$B/win9/build_raw.sh" /tmp/bms-win-4a4f852d/lua.tar.gz
```

I built the recorded outputs in batches. I reused available object, resource and static library inputs from the previous Win32 recheck and relinked all measured executables and DLLs in private prefixes. This was an incremental build. The combined script's full clean route has not run end to end. I ran its legacy stage separately with `--legacy-only /tmp/bms-raw-0aa0802e/out`. The stage uses the public, common, tier1 and materialsystem trees from commit `3bf9df6b2785fa6d951086978a3e66f49427166a`, the current project readers and the rebuilt base libraries. It keeps those shader objects separate from DX9.

This command repeats the recorded comparison while the scratch directories remain. I also checked all 172 target digests independently with `shasum -a 256`. A fresh link will normally have a different digest. No runtime or gameplay tests were run.

```bash
B=devtools/bytematch/bms
python3 "$B/win9/raw_pe.py" --out /tmp/bms-raw-0aa0802e/out \
  --legacy-out /tmp/bms-raw.DyQYmixM/legacy-out \
  --unlisted /tmp/bms-raw-0aa0802e/extras.tsv > /tmp/bms-raw-0aa0802e/windows-raw.tsv
```

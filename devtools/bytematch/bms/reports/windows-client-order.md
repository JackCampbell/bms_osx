# Win32 client link order and startup code

Against depot 362894 build 26713286, the scoped client link removed 290,889 differing bytes in .text (7.54%) and 282,730 in the whole file. Both links used the corrected DMX suffix table and the same SDK encoders. The comparison counts bytes at fixed offsets, including section length differences.

| Client build | File differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| [Integration 12, FB](windows-layout.md) | 5,886,668 | 4,102,833 | 1,086,714 | 110,841 | 519,099 |
| [Full raw ledger](windows-raw.tsv) at `b3f2b81a5` | 5,682,585 | 3,892,830 | 1,118,603 | | |
| Cached FB objects linked at `2cfda54c2` | 5,511,148 | 3,857,080 | 911,565 | 102,032 | 489,710 |
| Control with current bm_params_manager.obj | 5,572,523 | 3,857,016 | 979,821 | 102,038 | 492,987 |
| Revised Win32 client | 5,289,793 | 3,566,127 | 817,548 | 99,491 | 490,705 |

Only the last two rows measure this change. SHA-256 checks against FB confirmed that 648 of the 653 final project objects came from the cache unchanged. The initial relink still had FB's old DMX object. The control and final DLLs both contain a null entry followed by the pointer to `_multiplayer` at `_s_suffix`. The [raw ledger](windows-raw.md) used a separate full build. I left the ledger, survey and matcher unchanged.

## Project order and constructors

The [Win32 builder](../win2/build2.py) places six objects among their Source Files peers before sorting the BMS group. For example, the Workshop importer precedes beam_shared and Steam Input follows in_mouse. The numbered filenames came from the reconstruction. Their numbers alone do not give the project order. I used the retained procedure pairs, object boundaries and the order of registrations in the retail startup table. For example, the zombie HEV flashlight registration falls between the human assassin and ground sentry groups. Some adjacent objects lack distinct evidence, so the ordering remains an inference.

The [Windows client stand-ins](../win2/client_standins_win.cpp) used to register two HL2 joystick variables and an Antlion effect manager absent from the retail table. Removing them eliminated 208 bytes of aligned initializer code. The input object and weapon parser stand-ins remain. In the x86 client, the Tau beam's network vector adds the constructor call at member offset 24 that appears in retail. Its initializer grows by 16 aligned bytes. Together the changes move the start of .text$mn from `0x100558c0` to `0x10055800`.

MSVC inlines the client mode constructor into the initializer at `0x10048420` and calls the postprocessing manager constructor separately. The internal manager name puts its initializer at `0x10048410` in the compiler's symbol order. Keeping the player animation event constructor out of line shortens its initializer at `0x1004da50`. The two changes cancel in total size. They restore the addresses between these initializers. The shared source changes require `BMS_WIN32`, `CLIENT_DLL` and `_M_IX86`.

The initializer matches do not extend to every callee. The Tau beam vector constructor matches the three-byte retail target at `0x1022a600`. In a separate trial I added the channel reset after SetLessFunc and the null player handle assignment after the two event fields. The 173-byte postprocessing manager and 108-byte animation event constructors then matched their retail targets at `0x1020c1e0` and `0x1025de00` after address masking. That trial moved later code and raised .text differences to 3,574,858, an increase of 8,731. I kept the better fixed-offset link. Its two constructor bodies remain different.

## Preservation checks

I read .CRT$XCU as 32-bit pointers starting at .rdata offset `0x328`. The control had 3,340 entries. Retail and the new link each have 3,337. Same-index pointer matches rose from 204 to 3,173, with all 204 retained. The three standard library error object initializers changed owners from hud_deathnotice to bms_proxyuimessage. The only missing registrations are the three removed stand-ins.

For 3,330 entries the project PDB supplied a length and the body matched the retail entry at the same index after [winmatch](../win/winmatch.py) masked address fields. The four SDK encoder entries at indices 3059 through 3062 also matched over their 32-byte spans. In tier1 the expression evaluator and two string conversion initializers at indices 3277, 3278 and 3279 matched retail indices 3279, 3277 and 3278 respectively. These comparisons do not establish startup behavior.

The private tier1 archive includes Rpcrt4. The client uses wsock32 for ntohl and gethostbyname. All 188 imported names or ordinals now agree with retail at their offsets from the first import slot, up from 88. The first slot stays at `0x10408000`, 8,192 bytes before retail. No slots agree at absolute addresses. Of 2,797 code references, 147 now resolve to the retail import at the same code offset, up from 11. Two previous matches moved 32 bytes earlier. Both GetXogParams implementations still reference tier0's DevMsg, now at `0x100d1a96` and `0x100d1f22`. Import reference counts per function agree between builds after accounting for the socket DLL change.

I paired procedures by size, name and owner, using linker symbols to resolve addresses and allowing ownership changes. I treated the renamed mode manager as the same internal object. Of 25,411 control and 25,401 final project procedures, 25,395 paired across 3,625,388 bytes. The 16 control and six final exceptions cover the removed stand-ins and their helpers, three resized initializers, constructors and two one-byte network callbacks. All 36,998 changed direct branch displacements in paired procedures led to corresponding targets. HIGHLOW positions agreed within every pair. I checked 80,092 absolute references by mapped destination and 1,685 by local offset. Another 9,518 unpaired references kept their values. The remaining 11,753 changed references map 8,222 distinct addresses one to one. No other bytes differed within the pairs.

For the 11,753 changed references I compared section contributions from `llvm-pdbutil dump --modules --section-contribs`. For 11,647 references the offset matched within contributions paired by object, section, size, flags, data CRC and relocation CRC. I required a unique descriptor or identical contribution sequences in the same order. HIGHLOW positions and bytes outside the fields agreed, including zero-filled storage. Of the other 106 references, 102 kept the same offset from the preceding unique symbol. Two refer to the local g_GameUI in hl2_clientmode.obj. The last two use the indexed ImpactCallback arrays at their respective bases minus 260 bytes, matching the source index `iMaterial - 'A'` at four bytes per element. These checks leave the contents of nested pointers unverified.

All 20,771 historical strict rows could be traced by name, owner and length or by decorated symbol into the paired procedures. Of those, 37 started at the saved retail address in the control and 2,527 do now. All 37 retained their addresses. This checks alignment against an earlier survey. It does not rerun the matcher or award credit.

I also decoded the 92 saved field diagnostics for 88 historical wrong-target callers. All 88 caller bodies still match after masking. Both private links give the same result at the actual destinations. Of 50 absolute fields, 47 have matching masked destination spans, two differ and one lacks a project procedure. Of 42 relative fields, 20 match and 22 differ. This leaves the historical conflicts open.

At fixed addresses, literal project procedure matches rose from 23 (92 bytes) to 405 (15,155 bytes). Fourteen previous matches moved. All fourteen kept their exact bytes, including the 31-byte CInterpolatedVarArrayBase::NoteChanged and thirteen bodies of six bytes or less. Literal intervals between consecutive .text map addresses rose from 342 to 748 with 13 losses. Matching HIGHLOW fields at identical code addresses rose from 208 to 379 with zero losses. Across the common .text span 399,998 bytes gained a match and 109,033 lost one. The shorter tail cost another 76 matches.

A separate scan found 1,760 fixed-address body candidates in the control and 5,764 in the new link after masking fields. It used a quick byte filter before decoding possible matches, so these counts need not be exhaustive. Of the control candidates, 336 no longer match at the old start. All but the two removed joystick exit thunks still have corresponding bodies in the new link. A masked candidate alone cannot establish the identity of a function.

## Reproduction

Use a private copy of the VS2013 Update 5 Wine prefix and point its Jenkins src link at a private source tree. Set `BMS_WINEPREFIX` before importing the builder. I used `/tmp/bms-build-slot.4TT41yoz/run-win` separately for every compile, link and audit, with one job, /cgthreads1, /CGTHREADS:1 and no /MP. These steps rebuild five client files in total.

1. Start with the sources at `2cfda54c2`. Under `/Volumes/Expansion/mac-ports/blackmesa-work/windows/int12-out/FB/Release`, copy all 653 game_client objects to game/client/Release. Copy the libraries of bitmap, choreoobjects, dmxloader, interfaces, mathlib, particles, tier0, tier1, tier2, tier3, utils/jpeglib, vgui2/matsys_controls, vgui2/vgui_controls, vstdlib and vtf to their project Release directories. The cache replaces directory separators with underscores. Copy the steam_api, libcurl, libpng, libprotobuf and libz libraries from devtools_bytematch_bms_win9 to devtools/bytematch/bms/win9/Release.
2. Set [build2](../win2/build2.py)'s `STANDIN2_DIR` and `B.STANDIN_DIR` to `devtools/bytematch/bms/win9/Release`. Let the builder supply crt_ftol3.obj and bundle bitmap.lib with sdk_s3tc.lib and ATI_Compress_MT_VC10.lib. Use `Builder2.build("client")` with `no_compile=True`, `deps_existing=True`, `jobs=1` and the normal /DEBUG /OPT:REF /OPT:NOICF options. This reproduces the cached-object link. Save each DLL, map, PDB, import library, export file and link command outside Release.
3. Compile bm_params_manager.cpp using `Builder2.compile("client_bms", module)` on the module from `M.module(resolve_module_name("client_bms"))` plus `EXTRA_SOURCES["client_bms"]`. Select the file through `args.files`, set `skip_existing=False`, `zi=False` and set each selected source's `pch` to `None`. This keeps /Z7 and avoids replacing the cached stdafx.obj with a different PCH signature. Repeat the same link for the control.
4. Apply the revised client sources and builder. Repeat the selective compile for client_standins_win.cpp, hl2_clientmode.cpp, bms_player_shared.cpp and te_tau_beam.cpp. Keep the control's bm_params_manager.obj. Run the revised builder with the same link settings. It creates the private tier1.lib in game/client/Release. The control uses the original archive. Neither link uses the FB texture compression stub.
5. Compare the two DLLs with the same retail file. For procedure lengths, stream `llvm-pdbutil dump --symbols` and use the project object filter in winmatch. Compare startup spans at their own pointer values with `winmatch.pe_fields` and `winmatch.compare`. For historical pairs use `FB/measure/client_bms.json` only with the FB map. Trace those names through the private maps and PDBs.

The following commands repeat the byte comparison while the private outputs remain available. The two test suites passed 68 and six tests respectively. I also checked that the engine and server object orders agree with `2cfda54c2` and that selecting the original branches in all four guarded C++ files reproduces their original source bytes.

```sh
B=devtools/bytematch/bms
RUN=/tmp/bms-build-slot.4TT41yoz/run-win
D=/tmp/client-win.YDyo5ti0
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286/bms/bin/client.dll
"$RUN" python3 -B -m unittest discover -s "$B/win9"
"$RUN" python3 -B -m unittest discover -s "$B/win"
PYTHONPATH="$B/win9" "$RUN" python3 -B - "$R" "$D" <<'PY'
import hashlib, raw_pe, sys
from pathlib import Path
retail = Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(retail).hexdigest() == "82170c81cbf09b46c413b859fa7defa16cd8f1c76d77d5ddf486fa7a37e8d2dc"
sections = raw_pe.describe(retail)[1]
for label in ("retained", "control", "dmxcontrol", "final"):
    data = (Path(sys.argv[2]) / label / "client.dll").read_bytes()
    ours = raw_pe.describe(data)[1]
    print(label, hashlib.sha256(data).hexdigest(), hashlib.sha256(ours[".text"]).hexdigest())
    print(raw_pe.difference(retail, data), {s: raw_pe.difference(sections[s], v) for s, v in ours.items()})
PY
```

| Saved image | Whole-file SHA-256 | Raw .text SHA-256 |
|---|---|---|
| Integration 12 | `98ad34da6e3436b6017dee3b535aafb92043ea993812930a5e5abb9a3d519f47` | `958d05dc01c8f8c82dac88695b8503a0915401375e505af75cd8a3028bb417de` |
| Cached relink | `1fcaba5cf9eb4f39df1a535554342428c440ba69d8817c2decf425c34e29b3f3` | `b50ccae1d317d7cfa4fe8f0a4ef78b647581a32553249df12ed7c05fbeb1196c` |
| DMX control | `28af1637b2c1a108075cc4fd170c62b33fabfa0383fa79ed03cc0b8474c1ae83` | `7692ec5687fd531d74f5172622fae891e983ed9fb3b833855a2c8e31d61c367f` |
| Revised client | `72a99e45ca893780534a273f29f8f19566bbe5e30a3587d116f80471723fe070` | `002f4e166c23c20e7c7ec13f4d311048b3ae02324af06862f443efca15774909` |

Fresh timestamps and PDB identifiers can change file hashes. These results cover the cached objects and selective rebuilds only. A full build and runtime behavior remain untested. The largest unresolved offsets include 912 bytes through much of the physics group and 944 bytes from recvproxy through much of viewrender. The final raw .text is 6,656 bytes shorter than retail.

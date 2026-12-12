# Win32 whole-file comparison for build 26713286

## Win32 Speex at `969c65d36`

Two clean links of `bin/vaudio_speex.dll` match all 109,056 raw code bytes, 17,408 writable data bytes and 6,144 relocation bytes. The whole DLL still differs. The remaining section differences are two debug timestamps, the PDB identifier and age, and the export timestamp. Each build also differs in 188 header bytes and lacks the 4,800 bytes beyond retail's last section. These scoped links leave the complete ledgers unchanged.

| Build | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Retained control at `541f95482` | 6,137 | 910 | 41 | 0 | 15 |
| Both Release methods in the encoder object, int12 tier0 | 5,203 | 0 | 32 | 0 | 0 |
| Clean link with SDK tier0 from Git | 5,017 | 0 | 29 | 0 | 0 |
| Clean link with the same archive supplied by path | 5,016 | 0 | 28 | 0 | 0 |

### Retail bytes after the last section

The 4,800 trailing bytes in retail Speex contain a `WIN_CERTIFICATE` record. Its length is 4,800, its revision is `0x0200` and its type is 2. OpenSSL parsed the PKCS#7 payload and listed a Valve certificate and two Symantec timestamp certificates. The PE security directory has a zero offset and size, which explains the zero in the ledger's `retail_certificate_bytes` field. The whole-file comparison includes all 4,800 bytes. This check identifies the record without verifying a signature.

Retail `parsifal.dll` and `video_quicktime.dll` also have 4,800-byte records beyond their last sections. The record in `haptics.dll` spans 7,592 bytes. All three have empty security directories. To inspect the Speex record, set `RETAIL` to the original Win32 DLL from build 26713286.

```sh
tail -c 4800 "$RETAIL" | tail -c +9 | openssl pkcs7 -inform DER -print_certs -noout
```

### How MSVC folded Release

The control put one 11-byte `delete this` method in each codec object. Reversing the objects also reversed the surrounding functions and left 3,714 code differences. Putting both objects in a library and extracting the frame wrapper first reproduced the 910 differences. Moving the empty Release build's `debug_dll_check.obj` before `pointeroverride.obj` moved the shared method to the right address but changed which allocator bodies LINK kept. That link differed in 1,071 code bytes.

The [frame wrapper](../../../../engine/voice_codecs/frame_encoder/voice_codec_frame.h) now declares Release out of line only for Win32 x86 Speex. The [factory source](../../../../engine/voice_codecs/speex/VoiceEncoder_Speex.cpp) defines both virtual methods. MSVC 2013 Update 5 emits two adjacent COMDATs in `VoiceEncoder_Speex.obj`, each 11 bytes long with no relocations. A private `/OPT:NOICF` link kept both at RVAs `0xd270` and `0xd280`. The normal `/OPT:ICF` link folds them at `0xd160`. The vtable slots at `0x1c250` and `0x1c288` both point there. This reproduces the retail layout. The retail image alone cannot identify the original source arrangement or which symbol survived.

A separate `/VERBOSE:ICF` link reported that LINK kept the frame wrapper's method and replaced the encoder's. The diagnostic switch also changed the `realloc` fold and introduced 201 code differences. The clean links used the normal VPC flags. With `BMS_WIN_SPEEX` absent, all 24 non-debug sections of the frame object matched the previous source in name, flags, contents and relocations.

### Import hints and verification

The [builder](../win/build.py) reads the unmodified `mp/src/lib/public/tier0.lib` from Source SDK 2013 commit `55ed12f8d1eb6887d348be03aee5573d44177ffb`. That October 2014 archive supplies retail's hints for `g_pMemAlloc`, `WriteMiniDump` and `Plat_IsInDebugSession` at 395, 378 and 327. The int12 archive supplied 431, 415 and 359. The SDK's current public archive and September 2015 MP archive also missed all three hints. Only Speex uses the older library.

Run the [Speex comparison commands](#reproducing-the-speex-comparison) below with the SDK history available locally, or set `BMS_SPEEX_TIER0_LIB` to a copy of that archive. The builder checks its SHA-256 in either case. Speex now takes only interfaces and vstdlib from int12. The [probe](../win9/probe_runtime.py) requires exact raw code, writable data and relocations. It rejects the former shifted layout and the build with differing hints. Both clean builds passed the checks for CreateInterface, both Release slots, 21 direct calls, 2,851 relocations and 59 import slots. The raw whole-file comparison still returns status 1.

| Input or output | SHA-256 |
|---|---|
| October 2014 MP tier0.lib | `75099891cbffd5b5da13d32b0c4c3f094b3ab2785d3fecf1baf7d437996f8469` |
| Clean DLL using SDK history | `62a9d43164f9485c4355649482ded27b917f09e0bddeae565cfbd4b51fa275ec` |
| Clean DLL using the archive path | `ac9ecf22a5877e23c421fecc3135ba1c4cde7d68d53c6eac84ff9e50fbca0463` |
| Retail and both builds, .text | `b910d7695548a32de5070fe554026189f061f14d2c82a2d98098adccac71860d` |
| Retail and both builds, .data | `7ab7b68cc9c802bada4e664bb821bf83cd35b433c3febc3b943272b4d7f6e784` |
| Retail and both builds, .reloc | `2407fdfdd1ec6d8ff008e0479eee3942d45b84831016a7187295c1a4c50020be` |

Both builds matched retail on 80 generated frames across five qualities, 1,712 encoded bytes and 12,800 decoded samples each. Both decoders still warn about request 4. All 43 win and win9 tests passed. A fresh Vorbis link reproduced 631 Decode differences, 466 Init and ReadMore differences, zero other code differences and all 84 import slots.

The launcher still differed at nine KERNEL32 operands after a fresh build and an explicit CRT link. Resolving `GetSystemTimeAsFileTime` early increased that count to 117. InputSystem retained 118 differing code bytes. Resolving either `QueryPerformanceCounter` or `DeleteCriticalSection` early reduced that count to 39 but raised the read-only differences from 152 to 853 or 829 respectively. Neither project changed.

## Win32 Speex at `0e19429ad`

Two clean builds of `bin/vaudio_speex.dll` reduced the raw code differences from 63,826 bytes to 910. All 17,408 bytes of writable data match. The DLL still differs from build 26713286. The complete ledgers remain unchanged.

| Build | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Control at `0c6ae84da` | 125,199 | 63,826 | 31,307 | 14,761 | 5,142 |
| Clean link | 6,137 | 910 | 41 | 0 | 15 |
| Repeat | 6,138 | 910 | 42 | 0 | 15 |

The control linked the bundled Win32 Release Speex archive, six project objects and the int12 FD dependencies. Its first 45,664 bytes of code already placed the Speex functions at retail addresses. The current tier1 string helpers brought in two CUtlBuffer conversion initializers. Those initializers shifted the code that followed by 144 bytes.

The [Win32 builder](../win/build.py) now evaluates the VPC with `$RETAIL` for Speex and its private string archive. This selects `/GS-`, `/OPT:ICF` and `/DYNAMICBASE`. The SDK 2013 prebuilt tier1 archive left 21,877 different code bytes with libspeex first and 42,450 with tier1 first. Compiling the SDK's strtools.cpp with its own headers and linking that archive after libspeex reduced the count to 2,106. The final build also compiles SDK interface.cpp and memoverride.cpp against this checkout's headers. It keeps the local no-argument Plat_IsInDebugSession declaration. Only the Win32 x86 Speex build indexes the supplied packet directly in [Decompress](../../../../engine/voice_codecs/frame_encoder/voice_codec_frame.h). The narrowband decoder reads every byte of a full packet.

The linker folded the two identical Release methods at RVA `0xcdc0`. Retail chose `0xd160`. This shifts the intervening functions by 16 bytes. The [probe](../win9/probe_runtime.py) counts every raw difference before checking the correspondence. It verifies every code byte by function, including 21 direct call targets, all 2,851 relocations and their targets, all 59 import slots and CreateInterface at `0xc720`. The remaining read-only differences include vtable pointers, three tier0 import hints and build metadata. Retail has 4,800 trailing bytes beyond its last section and a zero certificate directory size.

Two further builds reproduced the same code hash and all 910 differences. Of those, 909 fall between RVA `0xcdc0` and `0xd170` (end excluded). The remaining byte at `0xc286` belongs to a relocated pointer to `CreateSpeexVoiceCodec`. Its target moves from `0xce80` to `0xce90`. The 16 bytes of the shared `Release` function, including its alignment padding, match at the two addresses.

### Reproducing the Speex comparison

Use the existing VS2013 Update 5 toolchain, int12 FD interfaces and vstdlib archives, and the SDK 2013 source tree. For `969c65d36` and later, use the October 2014 tier0 archive described above. Earlier builds used int12 FD tier0. Set `BMS_SDK2013_PUBLIC` to the SDK's public directory if it differs from `/Volumes/Storage/sco/source-sdk-2013/src/public`. Run each command separately from the checkout. Set `OUT` to the Release directory printed by the probe. The probe exits with status 1 for a whole-file difference. Each invocation uses a private null-graphics Wine prefix.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win mkdir -p "$PWD/.scratch"
/tmp/bms-build-slot.4TT41yoz/run-win env TMPDIR="$PWD/.scratch" python3 -B -u devtools/bytematch/bms/win9/probe_runtime.py vaudio_speex
/tmp/bms-build-slot.4TT41yoz/run-win env TMPDIR="$PWD/.scratch" python3 -B -u devtools/bytematch/bms/win9/check_speex.py "$OUT/vaudio_speex.dll"
```

The [audio check](../win9/check_speex.cpp) compared both clean builds against retail through IVoiceCodec. Each build matched 80 frames across the five quality settings, totaling 1,712 encoded bytes and 12,800 decoded samples. The test covers silence, a generated waveform with seeded noise, split input, multiple frames per call, a short final frame, reset and output guards. A 319-byte buffer stayed untouched. Both DLLs warned that the decoder did not recognize request 4, SPEEX_SET_QUALITY. The encoder accepts it.

| Input or output | SHA-256 |
|---|---|
| Retail DLL | `d465b9d361c2112cd453847dfcda75fea64907a650c878c32b57b360fccac92c` |
| Control DLL | `cfcc54eea2ac75fa98ee9ae598d0abc94959337e0cc3220f7a183cb9244fdace` |
| Clean DLL | `f5cd58656b2ad3c3ff9275de0ec4f291b27010f4ede8dc931d8595d11cd26635` |
| Repeat DLL | `5a9fdd9109889cdabddab322b11cef980636fb5fe9f48fac753aeff0509f9f09` |
| Both rebuilt .text sections | `2109df7ae148d188ac09bb4b9905351e9b2e913d0b35539a23b551590b8512c6` |
| Win32 Release libspeex.lib | `dcaee618add666664d51f40d6089f5c83d667a000c9bfd511f434ac739f58d89` |
| SDK tier1/interface.cpp | `01bb3129b86fa26709e10d85a74b6617dc1f66245ff69c779162822079405e81` |
| SDK tier1/strtools.cpp | `6afdf4c0ba4b1c9d36dc56fe5580723393281d6ac1eed869b84e147b63d0d2aa` |
| SDK public/tier0/memoverride.cpp | `311257226614b5bd721ff509f47813a308b30f1e3f576b857b569d7e1cc97d20` |

The Win32 and win9 suites passed all 41 tests. A fresh Vorbis probe retained 631 Decode differences, 466 Init and ReadMore differences and zero differences elsewhere in code. All 84 import slots passed.

## Win32 Vorbis at `5ba1edb29`

Two clean builds reduced the code differences by 58 bytes against `3663f556d`. The first `ogg_sync_pageout` call in Decode now matches at RVA `0x1a49`. The 21 bytes from `0x1a3e` through `0x1a52` match, including argument setup and the result test. The branches around that sequence still differ. The decoder checks the output size before consuming input and keeps the per-block limit. It discards pending PCM when skipping to another page.

| Build | Decode | Init and ReadMore | Other code | Whole file | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|---:|---:|
| Control at `3663f556d` | 673 | 482 | 0 | 11,869 | 29 | 0 | 5 |
| Clean link | 631 | 466 | 0 | 11,811 | 29 | 0 | 5 |
| Repeat | 631 | 466 | 0 | 11,810 | 28 | 0 | 5 |

The MSVC x86 build keeps one copy of ReadMore. It checks the event pointer alongside the Ogg buffer before calling the source. A null event now reaches Ogg sync initialization and cleanup. The header loop waits for a complete page before requesting the next packet. Both builds match all 84 import slots, the five PCM targets and their values, and all relocation sites outside Decode. Their `.text`, `.data` and `.reloc` sections are identical to each other. The differences between their `.rdata` sections are debug and export timestamps and the PDB GUID. The complete ledgers are unchanged.

Run the [scoped build](#reproduction) and the [audio check](#decoded-audio) below for each clean link. The probe returns 1 for the remaining whole-file differences. Both DLLs matched retail on 711 nonempty calls each and reassembled the first packet with 129-byte requests. The [extended check](../win9/check_vorbis.cpp) also rejects a null event and invalid initial read results of -1, 0, 1 and 4,097 bytes. A one-byte output request returns zero and leaves the guard intact.

The new seek check uses two instances of the rebuilt decoder. One consumes the first packet and the other consumes only its first 128 bytes. After seeking to the second audio page, both instances returned identical PCM, positions and guards on the next call. They returned 1,152 mono bytes at granule 38,592 and 2,304 stereo bytes at granule 23,232. Retail only runs the pre-decode seek comparison. All 36 win9 unit tests passed. Clang preprocessing with includes left unexpanded matched `3663f556d` for Win64, Darwin and Linux. I did not rebuild those targets or run the game.

| Build | SHA-256 |
|---|---|
| Control | `813607edead76451fe19810dc42d457c690cb17c4b158bb419339d6e9688cda8` |
| Clean link | `64cff15874322bffc2f9103f3e4d65870a1679f344dacac28a5c7b52e75fae55` |
| Repeat | `34ed9867bda9438678396f00beea048633cc88523d203f5263628a043c5e28e9` |

## Win32 Vorbis and Video Services at `e8e58108f`

Two clean scoped builds of `vaudio_vorbis.dll` reduced the code differences from 48,927 bytes to 1,155. All 5,120 bytes of writable data match. The DLL still differs in 11,869 bytes, including 10,344 bytes in the retail certificate table. Both complete ledgers and the four-file BSP and datacache comparison remain unchanged.

| Vorbis link | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Control at `915275d5d` | 85,395 | 48,927 | 13,985 | 760 | 4,181 |
| Codec libraries before sorted project references | 85,507 | 49,037 | 14,016 | 760 | 4,166 |
| Same order with `floorf` | 67,293 | 48,428 | 5,479 | 669 | 2,037 |
| Named factory, bounded PCM loop and no algorithm header | 61,264 | 48,114 | 99 | 10 | 2,361 |
| Shared header loop and output cursor | 11,869 | 1,155 | 29 | 0 | 5 |

The MSVC x86 decoder rounds with `floorf` and clips each sample before copying it to the output cursor. It limits each block to the smaller of the output space and 4,096 samples, then divides by the frame size. The stream still checks short reads, failed initialization and pending PCM on a forward seek. The first page must supply the identification packet. Later pages can supply either or both remaining headers.

The math change raised the VC feature count from 165 to the retail 169. Removing the algorithm header moved the CRT square root and dispatch routines after the rounding routines. The named factory starts at RVA `0x19d0`. The first Ogg thunk starts at `0x1f4a`, immediately after `SetPosition`. The [runtime probe](../win9/probe_runtime.py) verifies all 84 import slots and checks each raw code byte outside the two spans in the [retail map](../../../../vaudio_vorbis/retail.win.map).

| RVA range, end excluded | Differing bytes |
|---|---:|
| Decode, `0x19f0` to `0x1cc0` | 673 |
| Init and ReadMore, `0x1d20` to `0x1f30` | 482 |
| All other code | 0 |

The five relocation differences come from moved loads in Decode. The targets and their 32-bit contents match in order at RVAs `0xe314`, `0xe310`, `0xe30c`, `0xe304` and `0xe308`. All other HIGHLOW sites match. The remaining 29 read-only differences are in the debug and export fields.

### Decoded audio

The [audio check](../win9/check_vorbis.py) loads retail and rebuilt DLLs through VAudio002 in a private headless Wine prefix. It generates four seconds each of 44.1 kHz mono and stereo audio with NumPy and SoundFile. Run it with the DLL path printed by the Vorbis build probe.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3.11 -B devtools/bytematch/bms/win9/check_vorbis.py "$OUT/vaudio_vorbis.dll"
```

Both builds matched retail on 711 nonempty calls each across eight runs through EOF. The check compares output format, return values, reported positions, PCM bytes and a 16-byte guard. It covers 4,096-byte buffers with input reads capped at 257 bytes, 8,193-byte and 16,384-byte buffers, and 8,192-byte buffers after a forward seek to the second audio page before decoding.

Small buffers have a deliberate difference. On a separate 12-second tone, retail returned 1,152 mono bytes and 2,304 stereo bytes for a 513-byte request with extra backing space. The rebuild returned 512 bytes in both cases. The repeatable test gives retail 4,096 bytes and the rebuild 129 bytes per call. The rebuild reproduced the first 256 mono bytes and 512 stereo bytes across multiple calls without changing the guard. This check does not cover midstream seeks with pending samples or the game mixer.

### Video Services dependency check

The scoped `video_services.dll` link reproduced the ledger's 119,432 whole-file and 79,221 code differences. Placing system libraries before sorted project references restored the order of the three import descriptors and left 79,183 code differences. Enabling identical COMDAT folding on that link left 78,577. Neither trial removed the extra `ReadFile` and `ReadConsoleW` imports.

The int12 tier1 archive supplies `ConVar::InternalSetVectorFromString`, which calls `sscanf`. Its three-float format string is absent from retail. In a private comparison I compiled `tier1/convar.cpp` from `3bf9df6b2` with that revision's `public/tier1/convar.h` and `iconvar.h`. I used the current `icvar.h`, rebuilt the archive with the other int12 objects and compiled `videoservices.cpp` with the same header selection. With sorted references and folding disabled, the DLL shrank from 125,440 to 107,520 bytes. All 80 imported names matched by DLL, and 65,649 code bytes still differed. The older `ConVarRef::GetFloat` reads a float field directly. The current interface calls a virtual getter that handles the encoded value. I kept the current interface and left the Video Services build unchanged.

### Reproduction

Run each command separately from the repository root. The probe creates a private null-graphics Wine prefix and checks the retail SHA-256 against the complete ledger. Both targets return 1 for the whole-file difference. Vorbis uses the local Xiph headers, import libraries generated from the codec export names and ordinals, and int12 FD archives. Video Services also uses the int10 FD pointer override and debug marker objects. Each compiler invocation takes one source.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_runtime.py vaudio_vorbis
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_runtime.py video_services
```

| Build | SHA-256 |
|---|---|
| Vorbis control | `262bb8f89119680f1c2f7f0285cdc95ae5d06b2b4d790d63e6b3acdac4bd9495` |
| Vorbis clean link | `4ca5382431687e6328a3e77af58001ae6b6f0d820f8f47e3b621c13e0dbfc45c` |
| Vorbis repeat | `f558b0ad6a9ec622283273d8218c2ab06b8a3fffb6447c21459e87af6b692d92` |
| Video Services control | `2d21e3961ce619f9436db8d810b15d98541810d656a8b8f5bd11f0d010368de8` |
| Video Services with the older ConVar trial | `cb8db4edae525897b4d91ea094d3895d73e4d033f8193fcedcd6f799b8a85fef` |

All 55 tests passed across win, win9 and linux. The four retained BSP and datacache builds reproduced every field in their ledger and passed the map checks. Clang preprocessing with includes left unexpanded gave identical output words for Win64, Darwin and Scout against `915275d5d`. I did not rebuild those platforms.

A native Clang test compared the original decoder and the new x86 branch with local libogg and libvorbis, omitting interface registration. It used generated mono and stereo streams with read limits of 128, 2,048 and 4,096 bytes. PCM, return counts, positions, input consumption and output guards matched across 300 decode calls, including short buffers and forward seeks. Both implementations rejected negative, zero and one-byte initial reads. I did not run the Windows DLLs or the game.

## BSP tools and datacache recheck

The [four-file comparison](windows-bsp-datacache.tsv) records the latest retained probe outputs described below. I reran the raw comparison and reference checks on each file after merging BSPPack and BSPZip. The four builds used cached dependencies and came from separate runs. The complete 98-file ledger remains unchanged.

All four match the retail code and writable data. The DLLs also match the relocation sections. Both executables match the resources. The raw checker counts differences in the embedded build date, so it classifies both executables as `different`. No whole-file SHA-256 matches.

| File | Header bytes differing | Debug and export bytes differing | Build date bytes differing | Missing certificate bytes | Total |
|---|---:|---:|---:|---:|---:|
| bsppack.dll | 324 | 29 | 0 | 10,344 | 10,697 |
| bspzip.exe | 326 | 29 | 4 | 0 | 359 |
| vbspinfo.exe | 330 | 29 | 4 | 0 | 363 |
| datacache.dll | 344 | 28 | 0 | 10,344 | 10,716 |

## Win32 BSPPack

Two scoped links of `bsppack.dll` matched all 228,864 bytes of `.text`, 30,720 bytes of `.data` and 15,872 bytes of `.reloc`. The 10,697 whole-file differences include 10,344 bytes in the retail certificate table, 29 debug and export bytes in `.rdata` and 324 header bytes. Neither ledger changed.

| Scoped build | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Control at `34e31e094` with cached LZMA | 145,456 | 130,808 | 1,128 | 205 | 2,647 |
| Control with current LZMA encoder | 13,706 | 1,872 | 970 | 185 | 11 |
| Grouped reader with direct callback stores | 176,115 | 161,585 | 224 | 23 | 3,615 |
| Separate callback and file globals | 14,634 | 3,903 | 30 | 33 | 0 |
| Grouped reader with local callback references | 10,697 | 0 | 29 | 0 | 0 |

The retail DLL places the same 60 names and writable records as the inspector at RVAs `0x39434` and `0x49008`. Only BSPPack uses all three conversion callbacks. Direct stores to the grouped members grew the stack frame in `SwapBSPFile` from `0x480` to `0x484` bytes and moved the next function by 16 bytes. Separate globals restored the instructions but moved the header pointer to `0x54e71c`. Local references to the grouped members restored the frame and the header pointer at `0x54d724`.

The [probe](../win9/probe_vbspinfo.py) checks each name, record, map field and reference site against the retail file. It found 329 map operands, 60 name operands, six embedded pointers and nine accesses to the three lighting pointers. It also checks the five file state fields in declaration order.

| Tool | VTF conversion | VHV fixup | Compression | Header | File handle |
|---|---:|---:|---:|---:|---:|
| BSPPack | 2 | 3 | 4 | 364 | 120 |
| BSPZip | 0 | 0 | 0 | 96 | 21 |
| VBSPInfo | 0 | 0 | 0 | 90 | 0 |

Use the same caches as BSPZip below. The DLL also uses the int10 FD debug marker object. The probe returns 1 for the remaining whole-file difference.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_vbspinfo.py bsppack
```

| File | SHA-256 |
|---|---|
| Retail | `23e0e0677c95c734f86ae94821c310c5859dd47175c2c4473fffc475e22ea0d3` |
| Control with current encoder | `a4327e85368f5e3356d016bb3ce1f05d1ef81a12d354db791dde4ef295363a67` |
| Local references | `9f31c5716fe8df526316ad4ff1d43841b7944d9a1b4c54254c778109d8cfa409` |
| Repeat probe in an empty directory | `bc4a8d5e1b6be845024de1f5ecf420b6655a6cb7eeed22894f6bd34dcb0a64aa` |

All 52 tests passed across win, win9 and linux. The earlier inspector and datacache binaries still matched the same sections and map references. I compared Clang preprocessor tokens for the four edited C++ files against `34e31e094`, expanding the BSP inline file and omitting unrelated includes. Tokens matched for the inspector, datacache, other Win32 projects, Win64 with the packer define, Darwin and Scout BSPPack. I did not rebuild those targets.

## Win32 BSPZip

The scoped `bspzip.exe` link matches all 238,080 bytes of `.text`, 30,720 bytes of `.data` and 2,048 bytes of `.rsrc`. The file still differs in 359 bytes. The 33 differences in `.rdata` include the banner's build date at RVA `0x3db34` and debug and export fields. Both ledgers retain their previous results.

| Scoped build | Whole file | .text | .rdata | .data | .rsrc |
|---|---:|---:|---:|---:|---:|
| Control at `34e31e094` with cached LZMA | 164,001 | 153,751 | 9,336 | 588 | 0 |
| Control with current LZMA encoder | 11,688 | 1,640 | 9,166 | 556 | 0 |
| Current encoder and grouped BSP reader | 359 | 0 | 33 | 0 | 0 |

The int12 FC archive predates the x86 change to `GetOptimum` in `925a2f153`. Recompiling `LzmaEnc.c` moved `GetOptimumFast` and the code after it back 16 bytes. The inspector does not link the encoder.

The retail name block starts at RVA `0x3c484` and the writable maps at `0x4d008`. Both have the same relative order as the inspector. The [probe](../win9/probe_vbspinfo.py) compares all 60 records, 299 map operands, 60 name operands, six embedded pointers and six accesses to three lighting pointers at the original addresses.

Run from the repository root. The probe checks the retail SHA-256 against the complete ledger and returns 1 for the whole-file difference.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_vbspinfo.py bspzip
```

The probe refreshes the inspector's four dependency sources and the LZMA encoder. It compiles the tool's main source, BSP reader, cmdlib, filesystem helpers, filesystem initialization, filesystem tools and ZIP utilities individually. The remaining tool objects come from int10 FD. The other dependency inputs come from int12 FD and the four retained LZMA objects from int12 FC.

| File | SHA-256 |
|---|---|
| Retail | `71620344df616c002607fac33dd398e2b3a77501f3f7aaa944286a48a7fd19da` |
| Control with current encoder | `b9445834660b1f7427b595e6b8459884355361498e83905149559f0a6d38f393` |
| Recompiled reader | `605cf0895d1840e53e8dcd71894cd7b4b15f13275bef9f8d76f4285e206a7f16` |
| Repeat probe in an empty directory | `b767d779afe72b409e908bf472b127f2741c62efc117a40266c5e3b25c61b203` |

## Win32 BSP inspector maps and reader state

The scoped build of `vbspinfo.exe` matches all 194,048 bytes of `.text`, 30,720 bytes of `.data` and 2,048 bytes of `.rsrc`. The comparison still finds 363 differences in the 293,376-byte file. Both ledgers retain their earlier results.

| Scoped build | Whole file | .text | .rdata | .data | .rsrc |
|---|---:|---:|---:|---:|---:|
| Control at `3156ab5f8` | 1,159 | 625 | 39 | 165 | 0 |
| Control with current `KeyValues.cpp` | 1,151 | 623 | 33 | 165 | 0 |
| Recompiled BSP reader with current KeyValues | 363 | 0 | 33 | 0 | 0 |
| Fresh compile of all 12 inspector sources | 363 | 0 | 33 | 0 | 0 |

Only the MSVC x86 inspector groups the 60 writable byte-swap records with the three active lighting pointers. The class references and swap functions use the same records. The six embedded fields name their records directly so the compiler can initialize the pointers at link time. Grouping the file handle and conversion callbacks with the BSP header put the header pointer at retail RVA `0x5457a4`.

The [inspector probe](../win9/probe_vbspinfo.py) now compares the addresses of the records and pointer slots as well as their contents. The slots at RVAs `0x41068`, `0x4151c` and `0x41520` point to the LDR lighting data, world light count and world light array. Each slot has two code references. Both builds matched all 60 name addresses, 294 map operands, 60 name operands and six embedded pointers at the retail sites.

The 33 differing bytes in `.rdata` come from the build date at RVA `0x32d22`, the two debug timestamps, the PDB identifier and age, and the export timestamp. The remaining 330 differences are in the headers. For product 223, the retail Rich header counts 40 inputs at build 21005 and one at 21210. The rebuild counts 41 at 21005 and none at 21210. Its PE signature starts at file offset `0x108`, eight bytes earlier than retail. The probe checks the retail digest and returns 1 for the whole-file difference.

Run from the repository root with the int12 dependency cache. The probe recompiles `interfaces.cpp`, `convar.cpp`, `KeyValues.cpp` and `mathlib_base.cpp` before building the inspector. Recompiling KeyValues restores the order of the empty wide string and the float format string.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_vbspinfo.py
```

| File | SHA-256 |
|---|---|
| Retail | `3de52b2fc22948741d8aa54001ab29fc5ce5cbd97d8a2cb91b085053d35882c9` |
| Control | `c94d4c2f55c0de251a33ab9e1dc0b2df5068278e376e8efe61c3bcef8aa006d6` |
| Control with current KeyValues | `c80fcfc3f7116039447e7f1868a24cbafa8c5465ea953dd91a7ca5208c16f66c` |
| Recompiled BSP reader | `f2b9be01e0f52df7f9860dbfcdee2751d90d29727906864c297adf5f75cb4e91` |
| Fresh build | `3fa3aab634b5daa9fdd291b5ad8dd387ec06c83e340ce2d8950df872070323e1` |

All 51 tests passed across win, win9 and linux. I compared Clang preprocessor tokens against `3156ab5f8` for the six public headers and both BSP files, expanding the inline file and omitting unrelated includes. Darwin, Scout BSPPack, Win64 with the inspector define, other Win32 tools and Win32 datacache all retained their token sequences. I did not rebuild those targets.

## Win32 BSP inspector at `fa75dbb90`

A clean scoped build of `vbspinfo.exe` cut the number of differing bytes from 7,714 to 1,159. The control used the current default math archive. The 4,911 code differences in the full ledger predate the intervening BSP changes. Neither ledger has changed.

| Scoped link | Whole file | .text | .rdata | .data | .rsrc |
|---|---:|---:|---:|---:|---:|
| Control | 7,714 | 1,348 | 5,533 | 503 | 0 |
| New names and reader declarations | 1,159 | 625 | 39 | 165 | 0 |
| Fresh compile of all 12 project sources | 1,159 | 625 | 39 | 165 | 0 |

The Win32 builder defines `BMS_WIN_VBSPINFO` only for the inspector. Its BSP reader declares the world light counts, header and lump storage before the texture globals. This moved the header pointer from RVA `0xcb57b4` to `0x545798`, 12 bytes before its retail position. The reader also gives each byte-swap class one name array in the order used by the tool. The compiler puts the empty string immediately after the last name at RVA `0x31853`. This restores the field strings and the constants that follow them. The writable maps still differ in order. The remaining read-only differences include build dates and debug and export fields.

The [inspector probe](../win9/probe_vbspinfo.py) checks the retail digest and compares the full files. It separately checks all 60 class names and addresses, the rest of each 24-byte record and the three reader pointers interleaved with the records. This executable has no base relocation directory. A scan of absolute addresses in the code found the same class and field at 294 sites and the same name at 60 sites. All six aligned embedded map pointers in the data descriptors matched by class. The two changed links had identical code, writable data and resources.

The probe uses the int12 FD cache and the FC LZMA archive. It refreshes `interfaces.cpp`, `convar.cpp` and the default `mathlib_base.cpp` before compiling the eleven C++ files and assembling the pointer overrides. Run from the repository root. Exit 1 reports the outstanding whole-file difference.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_vbspinfo.py
```

| File | SHA-256 |
|---|---|
| Retail | `3de52b2fc22948741d8aa54001ab29fc5ce5cbd97d8a2cb91b085053d35882c9` |
| Control | `dd85b7825c5066d477801ef89ae3ac206adf3d0ff23ed9be820c8ec091d602a8` |
| First changed link | `7f0f385d37c598e7424abf2f4a61a77d10774cfd5ce837cdc539ed33eef4ab3c` |
| Fresh build | `bcee97c6bb23b3e47ee0a12fa0701484d8ab739712a40d1e2dbe211d2ed8858b` |

All 50 tests passed across win, win9 and linux. With the new inline file expanded and unrelated includes omitted, the two BSP files produced the same 27,875 tokens as the control under Darwin, Scout, Win64 and other Win32 project definitions. I did not rebuild those targets.

The StudioRender recheck retained 3,791 differing code bytes in the mesh routine and none in either earlier matched span. InputSystem retained 118 code differences across 53 KERNEL32 slots. A verbose link traced `QueryPerformanceCounter` to the CRT's gs_support object and `DeleteCriticalSection` to ioinit, mlock and closeall. The linker loaded the latter import just before the former. The rebuilt Rich record for product 1, build 0 counts 125 inputs against 126 in retail. The record does not identify the missing input. Recompiling the current launcher main source with retained assembly and resources reproduced the nine code differences in seven KERNEL32 slots in `bms.exe`. All nine operands still resolve to the same functions. I kept both import layouts unchanged.

## Fresh Win32 datacache build with the probe at `85d6a8f66`

The [datacache probe](../win9/probe_datacache.py) rebuilt all nine Release objects in an empty directory. The VPC lists ten sources. Builder2 omits the debug marker and assembles `pointeroverride.asm` separately. The C++ inputs were `datacache.cpp`, `mdlcache.cpp`, `memoverride.cpp`, `precachesystem.cpp`, `resourceaccesscontrol.cpp`, `studio.cpp`, `studio_virtualmodel.cpp` and `studiobyteswap.cpp`. The probe copied only the tier0, tier1, tier2, tier3, interfaces and vstdlib archives from the earlier probe. It extracted the usual ftol3 member from the compiler's CRT.

All 164,864 bytes of `.text`, 41,984 bytes of `.data` and 12,800 bytes of `.reloc` matched retail. All 69 class names and writable records matched at their original addresses. The checks passed for the other 20 bytes of each record, 276 class and field operands, 69 name operands and three embedded pointers. The rebuilt SHA-256 was `88fc27e364e3b43c48bc6842a15fdeeed7f79d6f527cba3913876ee6491a811a`. The whole files differed in 10,716 bytes, including 28 debug and export bytes in `.rdata` and the 10,344-byte retail certificate table.

Run the default probe below once to produce the archives, or reuse its private output directory. Set `previous` to that directory. Both modes return 1 while the whole files differ.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_datacache.py --fresh "$previous/src"
```

All 47 tests passed across win, win9 and linux. The token checks against `ea791e17d` passed again for Darwin, Scout, Win64 and Win32 outside datacache. These checks omit unrelated includes. I did not rebuild the other platforms or change either ledger.

## Win32 datacache at `4f5a9984c`

Two scoped links matched all 164,864 bytes of `.text`, 41,984 bytes of `.data` and 12,800 bytes of `.reloc`. The 29 differing bytes in `.rdata` are debug and export metadata. Both DLLs still differ from retail in the PE headers and lack its 10,344-byte certificate table. The full and partial ledgers are unchanged.

| datacache link | Whole-file differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Grouped class names at `ea791e17d` | 11,372 | 519 | 29 | 136 | 0 |
| Grouped writable maps, first link | 10,716 | 0 | 29 | 0 | 0 |
| Grouped writable maps, second link | 10,717 | 0 | 29 | 0 | 0 |

With `/Gw`, MSVC emitted the 69 class statics in separate COFF sections. LINK kept their order. Moving the definitions into retail order at the end of the source file left every map in its old position. Putting those definitions in one data section also preserved the compiler's order within that section.

The Win32 datacache build now groups the writable records independently of the names. Each of the 69 classes refers to its own record. The initializers use those records directly because loading through the class references kept 69 extra pointers in the DLL. Only the studio byte-swap declarations in this build use references. No other datacache object in the scoped link referenced an `m_DataMap` symbol.

The [probe](../win9/probe_datacache.py) found all 69 records and class names at their retail addresses. It checks all 20 bytes outside the relocated name in each 24-byte record. It also checks the class and field at each of the 276 code operands. Each class has two references to offset zero, one to offset four, one to offset twelve and one to its name. The three embedded pointers target the model vertex data, mesh vertex data and bone weights maps.

Run the probe twice from the repository root with the int12 cache and null graphics prefix described below. It returns 1 because the whole-file comparison still differs.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_datacache.py
```

| DLL | SHA-256 |
|---|---|
| Retail | `5bafda36329490986d8a2eaad70b62c6ab97709c4c3d677d1627a4df35e31114` |
| First link | `5c9c2a07e2f149285894b8b96cd3c887e072115e9e99e499386a4a01100a03da` |
| Second link | `1199ffb101ebbf701d7d04749e326316de9d8a9aa587477de119a213ddb89acb` |

All 44 tests passed across win, win9 and linux. I compared preprocessed tokens for the five edited C++ files against `ea791e17d` with unrelated includes omitted. They matched under Win64, Darwin, Scout and Win32 without `MDLCACHE_DLL_EXPORT`. I did not rebuild those targets.

Four StudioRender object trials changed the size of the mesh routine. Subtracting two indices in a separate conditional extended the mesh routine by 16 bytes. Caching the second strip limit shortened it by 16. Reusing the vertex format flag shortened it by 32, and reading the normal by reference shortened it by 48. Splitting the tangent tests produced identical code. I kept the existing StudioRender source.

## Scoped Win32 links after `5a2d4b774`

StudioRender has 225 fewer differing code bytes and datacache has 136 fewer. InputSystem still has 118. These links used private copies of cached int12 dependencies and the retail files for build 26713286. The full and partial ledgers are unchanged.

| Image | Whole-file differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| StudioRender control | 14,761 | 4,016 | 29 | 0 | 59 |
| StudioRender with a local index limit | 14,532 | 3,791 | 28 | 0 | 56 |
| datacache control | 12,798 | 655 | 1,325 | 130 | 0 |
| datacache with grouped class names | 11,372 | 519 | 29 | 136 | 0 |
| InputSystem | 10,956 | 118 | 152 | 0 | 0 |

The first Win32 validation loop in `R_StudioBuildMeshGroup` computes the exclusive index limit once per strip. The stride stays in the loop increment. This keeps the retail stack allocation of `0x348` bytes and the 6,880-byte span starting at RVA `0x715b0`. All code outside that span still matches, including both vertex routines. Each image has 51 HIGHLOW sites absent from the other, down from 54, all inside the span. The branch at `0x717e2` still targets `0x71aa3` instead of `0x71a8c`. Keeping the strip mask as an integer gave 3,770 differing bytes but increased the stack allocation to `0x358`. I discarded that change. StudioRender still links the separate `mathlib_studio` archive.

Win32 datacache now stores the 69 studio class names in one structure. Both the byte-swap map and its generated name holder use the same string. The class names match at every retail address and all remaining read-only data differences are debug and export fields. The compiler still orders the 69 writable maps differently. That leaves 519 differing bytes in 276 code operands and adds six differences in `.data`. I checked the class and field at both ends of every map operand, all 69 code references to names and three embedded map pointers. A linker order file put the maps in sequence but moved them ahead of unrelated data. I discarded that trial. Two links of each changed DLL produced identical `.text`, `.data` and `.reloc` bytes.

I rechecked the datacache control and changed link by class. Of the 136 differing writable bytes, 130 are in class name pointers and six are in embedded map pointers. The control had 125 and five respectively. All 69 records match across the other 20 bytes of each record. The probe now checks those bytes by class and rejects missing name relocations.

In InputSystem, loading the thread declarations before the Windows headers left the import table unchanged. Moving tier0 after tier1 disturbed USER32. Explicitly placing libcmt, oldnames and kernel32 after the project libraries left the same two KERNEL32 rotations. LINK reported LNK4065 when asked to order the import pointers. I kept the original inputs. I verified all 230 relocated code references to 96 imports by DLL and function. All 14 USER32 slots match. The remaining 118 differences refer to 53 KERNEL32 slots.

### Repeat the scoped probes

Run each command separately from the repository root. Both probes return 1 while the whole files differ. The [datacache probe](../win9/probe_datacache.py) uses the same Win32 builder as the full datacache link. It recompiles `interfaces.cpp`, `convar.cpp` and `studiobyteswap.cpp`. The StudioRender measurements used the [StudioRender probe](../win9/probe_studiorender.py) with an incremental compile of `studiorendercontext.cpp` against the private control objects.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_datacache.py
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_studiorender.py --inputsystem
```

| Scoped output | SHA-256 |
|---|---|
| InputSystem control | `45e05c94c878d6cd53c25409de2641800714931880e811c2c2f3f03559fbb4bc` |
| StudioRender control | `383b02eedb14cf022e478a25f4ebf86c06497cc2b81d9c4c67436846ddd43979` |
| StudioRender | `d7d5fb107aa7b8eadb165db2f6d1aa8918409c8be5b5766ccb23494a3c3947b8` |
| datacache control | `07c9dace363fa043aa4fb3e245d7c369f42f116bc5f7b886556d5a99fd3656c0` |
| datacache | `d06be495bb304981c39f45ff50e74e8b4b7f8c01b0c5cf65672f062b19767615` |

All 40 tests passed across win, win9 and linux. I compared preprocessed tokens for the edited C++ files against `5a2d4b774` under Win64, Darwin and Scout definitions with unrelated includes omitted. Those checks cover the guards. I did not rebuild those platforms or run the game.

## Separate StudioRender math library

The retail StudioRender `MathLib_Init` reads the MMX flag 15 bytes after the initialization flag. The same instruction sequence uses a distance of two bytes in 12 earlier code matches, including MotionMapper, SoundSystem and SourceVR. The Win32 builder now selects `mathlib_studio` only for StudioRender. This archive has its own output directory and defines `BMS_WIN_STUDIO_MATH`. The default, legacy and fixed-function archives keep the original declaration order.

I reran the scoped probe below with the separate archive. StudioRender retained 4,016 differing code bytes, all in the mesh group routine. InputSystem retained 118. I also compiled the default `mathlib_base.obj` and compared all 295 sections outside debug and linker directives with the saved object from before the flag change. Section names, sizes, flags, contents and relocations matched. I did not relink the 12 other binaries. All 50 tests passed across win, win9, linux and the macOS installer.

## Win32 lighting, mathlib and input imports at `c4429ae15`

StudioRender now matches the retail `.data` section and every code byte outside `R_StudioBuildMeshGroup`. InputSystem matches all 14 USER32 import slots. Both DLLs still differ from the retail files. These scoped links leave the full and partial ledgers unchanged.

| Image | Whole-file differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| StudioRender at `c3656c1d2` | 14,783 | 4,032 | 29 | 6 | 59 |
| StudioRender with the mathlib change | 14,772 | 4,021 | 29 | 6 | 59 |
| StudioRender with both changes | 14,761 | 4,016 | 29 | 0 | 59 |
| InputSystem at `c3656c1d2` | 11,158 | 130 | 342 | 0 | 0 |
| InputSystem with the getter declaration | 10,956 | 118 | 152 | 0 | 0 |

Declaring the private mathlib initialization flag before `vec3_origin` puts it at RVA `0x40e9ea`. The 3DNow, MMX, SSE and SSE2 flags follow the vector at `0x40e9f8` through `0x40e9fb`. This fixes 11 code operands. Grouping the lighting pointers in one Win32 structure fixes the other five and all six differing data bytes. The three pointers at `0x991f0`, `0x991f4` and `0x991f8` address the ordinary, constant directional and distance falloff tables at `0x9b4d0`, `0x9b8d8` and `0x99210`. Each table still uses its own generated functions.

Both `R_AddVertexToMesh` spans match across all 4,896 bytes. The 6,880-byte mesh group span at `0x715b0` still has 4,016 differing bytes. Each StudioRender image has 54 HIGHLOW relocation sites missing from the other, all in that span. Reversing the dot product arguments left the count unchanged. Adding the existing tangent into the temporary before storing it raised the count to 4,840. Using `VectorAdd` for both accumulations extended the span by 16 bytes and disturbed both vertex matches. Testing the normal rebuild flag before the tangent flag shortened the span by 32 bytes. I discarded those trials.

In InputSystem, declaring `GetWindowLongW` before the SDK header moved its import nine slots later to RVA `0x18138`. The [probe](../win9/probe_studiorender.py) checks the DLL and function at both ends of each changed import operand using the HIGHLOW sites common to both images. The remaining 118 code differences reference 53 KERNEL32 slots. Relative to retail, `QueryPerformanceCounter` moved 38 slots later and `DeleteCriticalSection` moved 13 later. These diagnostics leave the whole-file comparison unchanged.

### Repeat the comparison

Run at the repository root with the local caches described below. Exit 1 means the whole files still differ.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_studiorender.py --inputsystem
```

The two private runs produced identical `.text`, `.data` and `.reloc` sections for each changed DLL. I verified the retail hashes against the full ledger and checked the files with `shasum -a 256`. The following hashes identify the fresh run. All remaining StudioRender `.rdata` differences fall in the debug and export timestamps or CodeView ID and age.

| Rebuilt DLL | SHA-256 |
|---|---|
| StudioRender | `dba5522e6c5db860f2cd8be02966ff605683a57f71613ce2cf8bdf57747c8202` |
| InputSystem | `44b680d858445bc48122cb1eb5ffc37fafddd708659a2fcb69290709f5aebf88` |

All 38 tests passed across win, win9 and linux. I compared preprocessed tokens with `c3656c1d2` for Win64, Darwin and Scout, expanding the function table macros and omitting unrelated includes. The default Win32 table macro also expanded identically in a standalone test. The retail Win32 `MathLib_Init` prologue from StudioRender had no match in AdminServer, ServerBrowser, VGUI2 or VGuiMatSurface when I skipped its first flag address and compared the other 14 bytes before the first call operand. I did not rebuild VGUI, Darwin or Scout.

## Scoped Win32 links at `c0cedee8b`

Moving the eye material caches before the two hull caches and the five validation declarations after the material strings removed 38 differing code bytes and 425 differing read-only data bytes in StudioRender. The changes apply only to MSVC x86. Both vertex routines still match. Neither DLL matches the retail SHA-256.

I linked the parent and the change against the same private copies of the November int12 objects, with three library members rebuilt from current source. These are scoped comparisons. The complete and partial ledgers are unchanged.

| Image | Whole-file differences | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| StudioRender at `670bb0f32` | 15,246 | 4,070 | 454 | 6 | 59 |
| StudioRender at `c0cedee8b` | 14,783 | 4,032 | 29 | 6 | 59 |
| InputSystem at `c0cedee8b` | 11,158 | 130 | 342 | 0 | 0 |

The StudioRender map puts the seven eye caches at RVAs `0x9b234` through `0x9b24c` and the hull caches at `0x9b250` and `0x9b254`. The validation names now start at `0x8b1cc`, immediately before the group of mesh strings starting with `Model Verts` at `0x8b290`. All 29 remaining differences in `.rdata` fall in the debug and export timestamps or CodeView ID and age.

| StudioRender code span | Start RVA | Bytes compared | Differing bytes |
|---|---:|---:|---:|
| Compressed `R_AddVertexToMesh` | `0x6cf20` | 2,640 | 0 |
| Uncompressed `R_AddVertexToMesh` | `0x6d970` | 2,256 | 0 |
| `R_StudioBuildMeshGroup` through the start of `R_StudioBuildMeshStrips` (exclusive) | `0x715b0` | 6,880 | 4,016 |

The mesh group routine first differs in a stack slot at the instruction at `0x715d9`. The first strip scan branches to `0x71a8c` in retail and `0x71aa3` in the rebuild. The next routine starts at the same RVA in both. Each image has 54 HIGHLOW relocation sites absent in the other. All of those sites are inside this span. Using the normal accessor produced the same object code. Moving the strip limit and step into locals shortened the span by 32 bytes. Separate tangent and bitangent helpers lengthened it by 48 bytes. I discarded those trials.

The other 16 code differences are address operands. Five reference the three lighting tables in `r_studiolight.obj`. Their pointer order also accounts for all six differing bytes in `.data`. Retail puts the ordinary, constant directional and distance falloff tables in that order. The rebuild puts the ordinary table last. Eleven code differences reference flags in `MathLib_Init` and `MathLib_SSEEnabled`. The retail initialization flag is at RVA `0x40e9ea` and the rebuilt flag at `0x40e9f8`.

InputSystem reproduces the 130 differing code bytes in the complete ledger. I checked each operand against both import tables. All 118 KERNEL32 and 12 USER32 references resolve to the same DLL and function. Three rotations explain the 63 moved slots. Relative to retail, `QueryPerformanceCounter` moved 38 slots later, `DeleteCriticalSection` moved 13 later and `GetWindowLongW` moved nine earlier. Explicitly linking kernel32.lib before shell32.lib raised the code count to 183. I kept the existing link order.

### Repeat the scoped links

Run the [probe](../win9/probe_studiorender.py) at the repository root on the case-insensitive Mac volume. The command below uses the shared low-priority lock for this session. It needs the local Wine and VS2013 cache, the int12 FD Release directory on Expansion and depot 362894 for build 26713286. The probe clones the local null-graphics prefix, prints its private output directory and runs one source per compiler process. It passes `/cgthreads1` to CL and `/CGTHREADS:1` to LINK.

```sh
/tmp/bms-build-slot.4TT41yoz/run-win python3 -B -u devtools/bytematch/bms/win9/probe_studiorender.py --control --inputsystem
```

The probe recompiles interfaces.cpp, mathlib_base.cpp and convar.cpp in private archives. It uses the cached bitmap archive directly. Neither StudioRender map lists a member from that archive. The control uses r_studiodraw.cpp and studiorendercontext.cpp from `670bb0f32`. Both links share a freshly compiled r_studiolight.cpp. The optional InputSystem link recompiles inputsystem.cpp, inputsystem_win32.cpp, key_translation.cpp and steamcontroller.cpp. The probe checks the retail digests against the full ledger and uses the existing whole-file comparison. Expect exit 1 while the DLLs differ.

I verified the digests with `shasum -a 256`. A second private run gave identical `.text`, `.data` and `.reloc` bytes for each corresponding image. Link timestamps and PDB IDs vary. The hashes below identify the recorded probe run.

| Image | SHA-256 |
|---|---|
| StudioRender retail | `d84feb29f4d94e7e9fb4ad87e19f938efeadf0f161471dd33a2ed1b617b2eca2` |
| StudioRender control | `d61d8798a1de7c189c920913950f638d2a27f2b772900d868b4c7838fe16eed1` |
| StudioRender changed | `29f277a68bd25b6525c53c4dac8496089c112acae619890b1123fc3f4861c0aa` |
| InputSystem retail | `02cffe18fb4bf79e43a639d49dea579b0ac02fe6bae5af9943e7fd25e9fbeb23` |
| InputSystem rebuilt | `4e8016c02eb5b05e1f216ac01825b68517fa3fbf0ed99743a66ae616c273ee3a` |

All 29 tests passed. Preprocessing the two edited sources with the validation include expanded and unrelated includes omitted gave the same tokens as `670bb0f32` for Win64, Darwin and Scout. This checks the guards only. I ran no other platform builds or game processes.

## StudioRender after the tangent fixes at `e7c6a126e`

The incremental link before the December 12 reboot had 4,072 differing code bytes, down from 110,060. Both aligned spans of `R_AddVertexToMesh` matched in full. The compressed span starts at RVA `0x6cf20` and covers 2,640 bytes. The uncompressed span starts at RVA `0x6d970` and covers 2,256 bytes. Of the remaining code differences, 25 precede these routines and 4,047 follow them.

The comparison log recorded 15,248 differing bytes across the file and a rebuilt SHA-256 of `3376654d85559540bb676fef76ab8873b04934c615dc039941fa0f42c3fdb1c8`. The temporary build directory was lost in the reboot. Both ledgers retain their earlier measurements.

I checked the five validation defaults against the retail DLL after the reboot. The initializer for `r_studio_validate_triangles` passes the string `0` at VA `0x1008a7cc`. The other four pass `1` at `0x1008a508`. The MSVC x86 default change came after the measured link. The interrupted experiments with declaration order are excluded.

## Scoped StudioRender link at `b6f1eac97`

Keeping the tangent sign integral on MSVC x86 reduced the differing code bytes in studiorender.dll from 112,034 to 110,060. The [partial results](windows-raw-partial.tsv) record 189,623 whole-file differences, down from 191,572 in the earlier project archive build. The relocation count fell from 5,822 differing bytes to 4,774. The counts rose from 763 to 771 in `.rdata` and from 41 to 42 in `.data`.

Only five bytes differ across the 2,640-byte aligned span of the compressed `R_AddVertexToMesh`. They belong to four relative calls. I compared the targets at both sets of addresses. The bodies of `V_strnicmp`, `V_strncpy`, `V_FixupPathName` and `__security_check_cookie` match. The uncompressed routine starts at the retail address but leaves the next function 96 bytes early.

I recompiled studiorendercontext.cpp, relinked with the existing project objects and verified all eight hashes in the partial results with `shasum -a 256`. All 25 tests passed again. The Win64, Darwin and Scout guard checks passed after accounting for the local variable rename in the tangent helper.

## Scoped VGUI links at `0a26516d9`

All three DLLs now match the retail `.text` and `.reloc` sections. None matches the whole-file SHA-256. The [partial results](windows-raw-partial.tsv) record the six digests separately from the last complete ledger.

| DLL | Previous differing code bytes | Matching code bytes | Matching relocation bytes | Whole-file differences |
|---|---:|---:|---:|---:|
| VGuiMatSurface | 24 | 852,480 | 67,072 | 10,741 |
| ServerBrowser | 136 | 670,720 | 80,896 | 10,755 |
| AdminServer | 14 | 625,152 | 76,800 | 364 |

On MSVC x86, Panel now declares the key names before the reset methods and omits the unused minidump header. This restores the order of the pooled key labels, pin names and panel messages. EditablePanel omits the unused formatting header. With the original linkage for the leaf array and index, the compiler places the factory helper 5,124 bytes later. The private virtual base restores the RTTI access flags from `0x50` to `0x5d`.

Each DLL still has 19 differing bytes in `.data`. They are in the anonymous namespace names for GripPanel, CaptionGripPanel and ScrollBarButton. The 29 differing bytes in each `.rdata` section are confined to debug and export timestamps and the CodeView ID and age. The compiler feature counters match. The section classification remains `different`.

I reused private copies of the earlier Win32 objects and libraries, recompiled the linked objects that emit the Panel base descriptor and linked each target separately. I checked the raw sections, verified both digests per DLL with `shasum -a 256` and checked the retail hashes against the complete ledger. All 25 tests in the win, win9 and linux suites passed. Preprocessing the changed files with Win64, Darwin and Scout definitions gave the same results as `188d545ef` after expanding the key table and leaving other includes unexpanded. I did not rebuild the other platforms or rerun all 98 targets.

## Partial follow-up through `aa1d2f5b2`

The Win32 builds stopped on request before the final comparison. The ledger below still records `b3f2b81a5`. No new whole-file match was verified.

- A separate recheck of the completed project archive build at `5b276f96a` verified all 98 retail and 77 rebuilt hashes independently. All earlier section matches held. Dmxconvert and Replay brought the raw code count to 31. Dmxconvert also raised the metadata-only count to 28. Replay still differs in the compiler feature counters.
- In clean intermediate links, VGuiMatSurface went from 754 differing code bytes to 522 at `18e5b8f8c` and 24 at `55a6cbbbd`. ServerBrowser went from 636 to 136. A separate AdminServer trial reached 14. All remaining differing code bytes in those three trial images fall within relocated references to Panel or EditablePanel data.
- The new serializer DLL linked against the companion data model and resolved 80 imports. An isolated Wine test checked both factories and the shared singleton. This adds a 78th working link with a different ABI from the retail pair.
- Trial links with the SDK zlib archive reduced VRAD code differences by 189,240 bytes and increased ShaderCompile DLL differences by 348. Reconstructing project folders reduced server and client code differences by 57,422 and 11,202 bytes respectively. These trial results still need a complete clean comparison.
- All 22 unit tests passed. The shared-source guard checks passed for Win64, Darwin and Scout. No game was launched.

## Last complete ledger in this tree

**0 of 98 files match the retail SHA-256.** The clean build at `b3f2b81a5` linked 77 targets. All 28 earlier raw `.text` matches and all 26 earlier metadata-only results held. VGUI2 raised those counts to 29 and 27.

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

| File under bin | Previous code differences | Current whole-file differences | Retail certificate bytes |
|---|---:|---:|---:|
| mysql_wrapper.dll | 0 | 160 | 0 |
| shadercompile.exe | 0 | 161 | 0 |
| vrad.exe | 0 | 161 | 0 |
| vvis.exe | 0 | 161 | 0 |
| vtex_dll.dll | 0 | 185 | 0 |
| vtex.exe | 0 | 333 | 0 |
| mdllib.dll | 0 | 339 | 0 |
| soundsystem.dll | 0 | 340 | 0 |
| unitlib.dll | 0 | 345 | 0 |
| glview.exe | 0 | 346 | 0 |
| shaderapiempty.dll | 0 | 361 | 0 |
| splitskybox.exe | 0 | 370 | 0 |
| pfm2tgas.exe | 0 | 379 | 0 |
| height2normal.exe | 0 | 381 | 0 |
| height2ssbump.exe | 0 | 381 | 0 |
| vtf2tga.exe | 0 | 381 | 0 |
| mksheet.exe | 0 | 382 | 0 |
| normal2ssbump.exe | 0 | 408 | 0 |
| stdshader_dbg.dll | 0 | 10,384 | 10,344 |
| unicode.dll | 0 | 10,677 | 10,344 |
| scenefilecache.dll | 0 | 10,685 | 10,344 |
| launcher.dll | 0 | 10,688 | 10,344 |
| vstdlib.dll | 0 | 10,689 | 10,344 |
| soundemittersystem.dll | 0 | 10,711 | 10,344 |
| sourcevr.dll | 0 | 10,717 | 10,344 |
| vgui2.dll | 986 | 10,726 | 10,344 |
| tier0.dll | 0 | 10,731 | 10,344 |

The earlier SDK fixes still apply. Older tools use a separate math archive for their vector dispatch declarations. The bitmap archive includes the SDK compression libraries. VTF declares its byte-swap types before the header data maps. In mdllib.dll the vertex accessor follows the strip routines, which save the vertex format flag before calculating buffer offsets.

Captioncompiler.exe and motionmapper.exe also have identical code. Their startup banners include `__DATE__`, which keeps both outside the metadata-only count.

## Code and data changes

Compared with the ledger at `cfdf0fbf7`, 12 files have fewer differing code bytes, 11 have more and 54 have the same count. The total fell by 11,608 bytes, from 37,930,005 to 37,918,397. Each count includes bytes that differ at the same offset and any difference in length. Moving a function can change thousands of offsets.

| File | Previous code differences | Current code differences | Current .rdata differences |
|---|---:|---:|---:|
| vgui2.dll | 986 | 0 | 28 |
| bms.exe | 9 | 9 | 53 |
| inputsystem.dll | 7,988 | 130 | 342 |
| datacache.dll | 655 | 655 | 1,325 |
| vbspinfo.exe | 10,303 | 4,911 | 5,593 |
| bsppack.dll | 106,157 | 106,062 | 35,460 |
| BlackMesaUI.dll | 108,850 | 108,850 | 51,585 |
| studiorender.dll | 112,034 | 112,034 | 762 |
| dmxconvert.exe | 197,310 | 197,310 | 5,814 |
| ServerBrowser.dll | 408,224 | 408,224 | 7,389 |
| GameUI2.dll | 552,566 | 552,554 | 125,842 |

- In vgui2.dll, the x86 build now declares the IME language table before the VGUI headers. The scheme declarations and surface format strings also follow the original order. The 267,776 bytes of `.text` match, as do `.data` and `.reloc`. Only debug and export fields differ inside the sections.
- All nine differing bytes in bms.exe point to seven reordered KERNEL32 imports. The callers are in six LIBCMT objects. Changing library order, compiler flags and linker options did not reproduce the import order. The source icon and missing version resource leave 32,632 virtual bytes in `.rsrc` against 413,944 in retail. Hammer also lacks its retail icons.
- The x86 inputsystem build reorders controller methods and action strings, moves the mouse helper to the Win32 source and links the Steam import library after the Windows libraries. The Scout and Win32 menu action arrays remain writable. `.data` and `.reloc` match. All 130 differing code bytes refer to 63 moved import slots. I checked the DLL and function names at each site. KERNEL32 accounts for 118 references and USER32 for 12.
- In datacache.dll, all 655 differing code bytes belong to 276 references to 69 studio byte-swap maps and 69 references to their names. I checked the class names through both sets of map pointers. Header and declaration order trials did not restore the compiler's order of maps and strings.
- Including the interface and buffer headers before cmdlib in the Win32 BSP reader places the byte-swap and buffer code before CUtlString. In vbspinfo.exe this puts those functions back at their retail offsets. The same change reduced bsppack.dll's count by 95. The counts rose by 27 in bspzip.exe, 4 in vbsp.exe and 5 in vvis_dll.dll.
- The client, server, engine and UI still differ in code and data. The UI uses cached Qt 5.9.9 headers and locally generated moc files. The build uses local Lua, the existing Crypto++ adapter and Win32 stand-ins.

## Ten earlier increases in code differences

| File | 6ae6e47cf | Previous ledger | Clean build |
|---|---:|---:|---:|
| dmxedit.exe | 1,345,042 | 1,345,048 | 1,345,044 |
| engine.dll | 3,015,133 | 3,015,134 | 3,015,140 |
| GameUI.dll | 1,334,040 | 1,334,345 | 1,334,040 |
| materialsystem.dll | 589,464 | 589,470 | 589,470 |
| stdshader_dx6.dll | 149,868 | 149,876 | 149,867 |
| stdshader_dx9.dll | 720,980 | 720,983 | 720,983 |
| vpk.exe | 467,691 | 467,697 | 467,697 |
| vrad_dll.dll | 987,909 | 987,912 | 987,910 |
| client.dll | 3,892,816 | 3,893,027 | 3,892,830 |
| server.dll | 5,832,591 | 5,832,826 | 5,832,590 |

The earlier include change selected the Windows minimum macro in `QuaternionScale`. Calling `(std::min)` on MSVC x86 restored the 232-byte function and the 423-byte inlined path in `RotationDeltaAxisAngle`. I checked the instructions in 11 linked copies of the former and both copies of the latter. The remaining differences in those functions are call displacements and addresses. These checks help diagnose the layout and do not affect the ledger.

The fix moved later symbols by 32 bytes in dmxedit and GameUI, and by 48 bytes in the client and server. It also moved code in the SDK tools. Compared with the previous ledger, the counts rose by 2,227 in pet.dll, 951 in vmt.dll, 187 in hlfaceposer.exe, 122 in hlmv.exe, 42 in studiomdl.exe and 16 in commedit.dll. The linker maps show the larger math function and the change in trailing padding. Elementviewer.exe improved by 100.

The first full build exposed a separate 16-byte shift in the client. Inlining the Win32 compatibility wrappers changed how MSVC generated the texture lock, controller binding and HUD hint code. Direct calls to the same virtual slots reduced the client count from 3,895,182 to 3,892,830. Compared with `6ae6e47cf`, only two mapped client functions now start at different addresses.

The two functions are `SinCos` and `cosf`. Their bodies match retail byte for byte. In the earlier comparison these were also the only two symbols that moved in engine, materialsystem, the DX6 and DX9 shaders, vpk and vrad_dll. Retail DX6, DX7 and DX8 put `cosf` first. A separate math archive restores that order, reducing DX6's count by nine and increasing DX8's by one. Engine, materialsystem, DX9, vpk and vrad_dll put `SinCos` first in both retail and the clean build. All 1,235 bytes that changed in engine's code since the previous ledger are in relocation fields.

## Whole-file blockers

All 77 linked images differ in COFF time and PDB ID. The PDB age differs in 69 files and the Rich header inputs differ in 75. The original PDB history and link times are unavailable. In the earlier comparison at `6ae6e47cf`, two links of shadercompile.exe with identical objects differed at 23 offsets. Their SHA-256 digests were `d19c6b923395db233517d4c8fb4627de738576e18b7da3a9fb1ba7522aff7e34` and `e9483bf40258ac819e4798efbadd080aed7a5a8f8711a9e3b970f9d65c67f0c8`.

The DX9 and debug shader DLLs have the same Rich header inputs as retail. In the debug shader project, linking `oldnames.lib` between `libcmt.lib` and `kernel32.lib` restored the input order. That leaves 40 differing bytes in the whole file outside the missing 10,344-byte certificate table.

The Win32 builders take the unmodified x86 conversion object from the local MSVC 2013 Update 5 `libcmt.lib`. Its SHA-256 is `0d9d9c83fa9aa01977abababe9019ce8c9f0ba36194deb8136e1c04b9beb9d70`. The assembler build is 21005. The original private object used 21210. The difference can also move the PE header.

Retail has 10,344-byte Authenticode tables in 28 of these files. The rebuilt images are unsigned. I did not copy reference bytes, timestamps, PDB identifiers, certificates or Rich records into the builds or patch any binaries.

## Available sources and missing projects

The build now links demoinfo.exe and sqlwrapper.dll from the older project sources with VS2013. A separate Win32 datamodel.dll project exposes the existing data model and element framework singletons through CreateInterface. These three builds differ from the VS2003 originals. The current data model lacks the original Parsifal dependency.

The [target manifest](../win9/win32-targets.tsv) lists the 21 remaining gaps.

- The Express installation lacks MFC. Hammer DLL, FileSystemOpenDialog and QC_Eyes stop in StdAfx.cpp with C1083 for afxwin.h.
- The QuickTime sources compile but LINK reports LNK1181 for QTMLClient.lib. A separate link without the library left 76 unresolved externals. The retail DLL has no ordinary or delayed QuickTime import. A generated import library would not supply the missing loader.
- The isolated dmserializers DLL probe left 80 unresolved symbols, including private CDmAttribute methods, the data model singleton and element factory registration. Linking a second private copy of the data model would give it separate global state.
- The old vtex.dll interface differs from the current vtex_dll.dll. The other missing entries lack the corresponding source projects or older toolchains.

## Reproduction

Run from the repository root on a case-insensitive filesystem with the caches described in the [Win32 recheck](windows-recheck.md). The build driver archives the committed revision into an empty scratch directory and copies a headless Wine prefix. The verified build used the local Lua 5.1.1 archive and a private copy of the template prefix.

```bash
B=devtools/bytematch/bms
python3 -m unittest discover -s "$B/win" -p 'test_*.py' -v
python3 -m unittest discover -s "$B/win9" -p 'test_*.py' -v
python3 -m unittest discover -s "$B/linux" -p 'test_*.py' -v
BMS_PREFIX_TEMPLATE=/tmp/bms-raw.pkp9Um3R/main-prefix \
  bash "$B/win9/build_raw.sh" /tmp/win-bms.9H5TPdCQ/lua.tar.gz
```

The driver also accepts the default prefix and any copy of the same Lua archive. It checks the archive digest. The legacy shaders use the public, common, tier1 and materialsystem trees from `3bf9df6b2785fa6d951086978a3e66f49427166a` with the pinned builders and freshly built libraries. The main, tools and legacy stages completed. The dependency probes reported the MFC and QuickTime failures above. The driver exited 1 at the whole-file comparison.

To repeat the comparison while the outputs remain available, run the following commands. Both comparisons should return the same ledgers.

```bash
B=devtools/bytematch/bms
D=/tmp/bms-raw.h1GlpgcT
python3 "$B/win9/raw_pe.py" --out "$D/out" --legacy-out "$D/legacy-out" \
  --unlisted "$D/recheck-redistributables.tsv" > "$D/recheck.tsv"
cmp "$B/reports/windows-raw.tsv" "$D/recheck.tsv"
cmp "$B/reports/windows-redistributables.tsv" "$D/recheck-redistributables.tsv"
```

I verified all 98 retail and 77 rebuilt digests with `shasum -a 256` and checked each differing section byte in the 27 metadata-only files against the directory offsets. The comparison used static files. I did not launch the game. I also compared the edited C++ source under Darwin and Scout preprocessor definitions against `cfdf0fbf7`, expanding the moved inline files and omitting unrelated includes. That check covers the guards only. I did not rebuild the Mac or Linux game.

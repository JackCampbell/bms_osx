# Linux raw hashes for Black Mesa 26713286

**0 of 50 installed files match retail.** The 49 default modules all differ. The additional file, `bin/video_services.so`, differs too. [The TSV](linux-raw.tsv) gives both SHA-256 digests for each file, the changed sections and byte counts. A matching digest of two independent files is the only passing result. The checker reads the entire file, including ELF headers, padding, the GNU build ID and debug link. It rejects missing files and comparisons of the same inode.

The final incremental Scout run completed 101 project rows with 4,330 objects, zero failed compilations and all outputs present. All 50 built debug companions have the same build ID as their own installed binary and the CRC named by that binary. An independent `shasum -a 256 -c` check verified all 100 digest entries in the TSV. The two runs of the checker agreed on all 49 shared files.

## Thirteen files differ only in two fields

I compared file offsets for each differing byte. Eleven files differ in all 20 bytes of the build ID descriptor and all four bytes of the debug-link CRC. Two share one byte of the build ID with retail. File sizes, companion filenames, code, data, headers and padding match in this group.

| Differing bytes | Files |
|---:|---|
| 23 | `bms_linux`, `bin/bugreporter_filequeue.so` |
| 24 | `srcds_linux`, `bin/sourcevr.so`, `bin/bugreporter_public.so`, `bin/serverplugin_empty.so`, `bin/stdshader_dbg.so` |
| 24 | `bin/libtier0.so`, `bin/libtier0_srv.so`, `bin/scenefilecache.so`, `bin/scenefilecache_srv.so`, `bin/shaderapiempty.so`, `bin/shaderapiempty_srv.so` |

The linker computes its ID before stripping. The debug-link checksum covers the separate debug file. The depot manifests surveyed for this build contain no matching debug companions. The stripped executables lack the original DWARF line tables, compiler records and include paths. The checkout has reconstructed source, changed line numbers and replacement headers. The two hashes cannot identify which combination produced the missing records.

Two independent Scout i386 builds of `srcds_linux` gave `d6021c106de37f450993871dc15ab7498104f7d35477cd9f1a17c3212ba3f89e`. Retail is `9bf1d9ba290c2307e3febcd68270663b3e4e19e680c586e7372aead695a5d5ae`. The cached full-tree build has a third digest, recorded in the TSV. Using the earlier `dedicated_main/main.cpp` from `2669e1044` changed the native ID and CRC again with identical code. I tried DWARF 2, debug levels 0, 1 and 3, GNU C++98 and C++0x, strict C++11, and two changes to optimization flags. None recovered the retail digest. The native sidecar contains compilation units for both `main.cpp` and GCC's `crtfastmath.c`.

## The other 37 files

The delta is the built `.text` size minus retail, in bytes. Where both variants share the same finding, the row lists both. The table identifies a concrete difference to investigate in each file. A change in one archive can shift thousands of addresses. The TSV counts unequal bytes at equal offsets, including any trailing bytes in the longer file. It compares `.text` separately at section-relative offsets.

| File under the game root | Delta | Remaining evidence |
|---|---:|---|
| `bin/libvstdlib.so`, `bin/libvstdlib_srv.so` | -48 | Two PIC KeyValues save routines are short by 16 and 32 bytes. |
| `bin/soundemittersystem.so`, `bin/soundemittersystem_srv.so` | -48 | Both have the same KeyValues gaps and 796 unwind ranges per file on each side. |
| `bin/launcher.so`, `bin/libtogl.so`, `bin/vtex_dll.so` | -48 | The first size discrepancy is the 3,080-byte KeyValues helper against 3,096. The main saver is 4,804 against 4,836. |
| `bin/ServerBrowser.so`, `bin/vguimatsurface.so` | -64 | Both have the KeyValues gaps and a 706-byte `Frame::OnFrameFocusChanged` against 724. The texture dictionary in the latter also puts five methods in a different order. |
| `bin/bsppack.so` | -32 | The BSP swapper, KeyValues and the LZMA encoder differ. See the compiler trials below. |
| `bin/inputsystem.so` | 0 | 2,341 code bytes differ. App-system methods are out of order. The two Steam action-origin routines measure 493 and 469 bytes against 482 and 477. |
| `bin/datacache.so`, `bin/datacache_srv.so` | +32 | Studio byte swapping emits `ProcessMDLFields` before `ByteswapVVD`. Their lengths and the size of `ByteswapIKRules` differ. |
| `bin/materialsystem.so`, `bin/materialsystem_srv.so` | -32 | Color-correction method order differs. In the client, `FindMaterialEx` is 1,706 bytes against 1,705. Several queued render calls occupy different positions. |
| `bin/studiorender.so`, `bin/studiorender_srv.so` | -32 | `R_StudioBuildMeshGroup` is 8,475 bytes against 8,452. Both include the KeyValues code. |
| `bin/vphysics.so`, `bin/vphysics_srv.so` | +1,280 | Each has 5,208 unwind ranges against 5,201. `RemoveObjectPair` is 864 bytes against 896. The client Voronoi solver is 5,124 against 4,247. |
| `bin/shaderapidx9.so` | +384 | The shader shadow startup code and hardware configuration methods differ in order. |
| `bin/stdshader_dx9.so` | -32 | The flare shader fallback and draw methods occur in different positions even after restoring the base shader entry. |
| `bin/vgui2.so` | -448 | Two fewer unwind ranges. The scheme manager methods differ in order and `ReloadFontGlyphs` is 3,044 bytes against 3,080. |
| `bin/GameUI.so` | +843,712 | 13,804 unwind ranges against 9,142. The available GameUI source set differs from the shipped BaseModUI implementation. |
| `bin/GameUI2.so` | -336 | After restoring public object order, retail still has an extra 123-byte vector initializer and four more bytes in `.init_array`. Its source file is unknown. |
| `bin/BlackMesaUI.so` | -1,360 | Qt-generated code differs. The checkout's blit shaders and source timestamps also produce a different resource table. |
| `bin/vaudio_vorbis.so` | -208 | 632 unwind ranges against 631. The stream decoder, initialization and factory differ in size and inlining. |
| `bin/video_services.so` | +11,968 | Retail carries GCC 4.8.1 Steam Runtime tags. The available 4.8.4 build has 600 unwind ranges against 562. |
| `bin/filesystem_stdio.so` | -27,360 | The Crypto++ archive differs. There are 5,928 unwind ranges against 6,371. |
| `bin/dedicated.so`, `bin/dedicated_srv.so` | -31,792 | Both link replacement Crypto++ and libedit inputs. Each has 6,638 unwind ranges against 7,091. |
| `bin/replay.so`, `bin/replay_srv.so` | -225,376 and -216,704 | The available curl archives differ from retail's embedded 7.39.0. The dedicated image has 529 fewer unwind ranges. |
| `bin/engine.so`, `bin/engine_srv.so` | -1,620,848 and +2,096 | Replacement static libraries, different startup code and source-derived build strings. The two links have 17,450 and 7,783 unwind ranges against 22,464 and 7,684. |
| `bms/bin/client.so` | +17,440 | The build has 418 more unwind ranges. The first PLT range is 8,192 bytes against 8,288. The build string uses the source epoch. |
| `bms/bin/server.so`, `bms/bin/server_srv.so` | +4,672 and +5,504 | Both have 31 more unwind ranges. Near the start of each image the 91-byte `CRandSimTimer::Set` clone occupies a different position from retail's 209-byte range at the same index. |

## What changed and what failed

- The Linux i386 shader library now emits the five-byte modulation shadow function. The legacy non-PIC tier1 archive uses the older ConVar constructor order and KeyValues branch layout. These changes brought `stdshader_dbg.so`, `bugreporter_filequeue.so` and `serverplugin_empty.so` into the two-field group. Recompiling the ordinary PIC KeyValues and ConVar objects produced the same bytes as before.
- The bsppack LZMA wrapper now calls libc and omits the unused opportunistic compressor in this build. The module's code size went from 960 bytes over to 32 under. It has 1,641 unwind ranges on each side. `LzmaEnc_CodeOneBlock` still measures 10,700 bytes against 10,702.
- The call sites at `0x24780` and `0x248be` identify the edge and brush helpers for lump IDs 12 and 18. GCC's inlining dump reports the large-function growth limit for the area-portal and cubemap copies. The retained `SwapBSPFile` is 13,553 bytes against 13,537. I compared 154 object builds including the control, changes to branch prediction, template instantiation order, specializations and separate copy paths. Explicitly instantiating 14 copy helpers gave the correct helper set and no differences outside relocations in the swapper. It also shrank `LoadBSPFile` from 11,164 to 8,181 bytes, grew `PrintBSPFileSizes` from 4,182 to 7,040 and grew `RepackBSP` from 2,588 to 2,652. I rejected that change. None of the trials preserved all four functions.
- I tried 25 additional PIC KeyValues branch and expression variants and 51 Steam Input control-flow variants. None matched both affected routines in its pair. Recompiling the texture dictionary with the pre-Darwin handle types and header produced the same incorrect method order. The port's pointer-width changes remain intact.
- GameUI2 now links the allocator and VGUI objects first. This recovered the dynamic string table and reduced differing file bytes by 3,256. The first 535-byte project initializer and the allocator functions now occur in retail order. The remaining vector initializer stores twelve floats, like the per-translation-unit vector constants in several neighboring objects.
- The video build uses private non-PIC archives. Its code size fell from 144,120 to 104,884 bytes against 92,916. The relocation table for the PLT is now 88 bytes on both sides. The Qt and Vorbis builds generate their own separate debug files. The Vorbis link now includes GCC's floating-point startup code. The headless decoder probe reproduced the 114-line retail trace. GameUI2 and BlackMesaUI factory checks agreed with the prior retail probes, and both checkout shaders loaded by resource name. No game or macOS runtime tests ran.

## Reproduction

The scope is the 50 first-party targets in `linux/modules.tsv`. I checked the two depot binary directories for omissions. The nine other unversioned shared libraries are Steam, OpenVR and DXVK dependencies. The 82 suffixed `.so.rNNNNN` files are older revisions. None of those copies contains a `.debug_info` section.

Use Bash in a fresh checkout with the Scout images, VPC, i386 assembler, Python with pyelftools, and the staged SDK and substitute libraries. Use an unused variant for a fresh compile. The existing link substitutes are listed in `$W/build/standins/STANDINS.txt`. They include curl, Crypto++, OpenSSL, protobuf and libedit. Their bytes count in the verdict.

```bash
L=devtools/bytematch/bms/linux
W=/Volumes/Expansion/mac-ports/blackmesa-work
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
export OUT="$W/bms-linux-raw-rebuild" CPUS=2 JOBS=3 CNAME=bms-linux-raw
export BMS_UI_INPUTS="$W/int23/inputs" BMS_QT_SDK="$W/ui-r2/qt-5.9.9"
export BMS_QT_LIB="$R/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib"
GAME=bms "$L/gen_makefiles.sh"
FASTAS=1 TARGET=objs "$L/build_tree.sh" raw --all
"$L/build_tree.sh" raw --all
G="$OUT/raw/game"
python3 "$L/test_nonpic.py"
python3 "$L/test_raw_hashes.py"
python3 "$L/debug_links.py" --all "$G" > "$OUT/debug-links.tsv"
python3 "$L/raw_hashes.py" --all "$G" "$R" > "$OUT/raw.tsv"
```

The last command exits 1 if any file differs, is missing or points to the reference itself. Omit `--all` for the 49 current modules. Run the last two commands against the recorded build by setting `G="$W/t3-d3165987-linux/int3-i3/game"` and redirecting to fresh files.

The recorded matrix used a private copy of the integration 23 object cache. I invalidated changed dependencies and affected precompiled headers, compiled replacements and relinked the modules. I rebuilt the changed projects and ran the final 101-project plan incrementally. The cache and the two Scout compilers can give different DWARF paths. A clean build can therefore change the built digests in the TSV. Omitting the FASTAS step uses i386 GCC throughout. A separate fresh i386 build of both launchers and BlackMesaUI reproduced all three earlier native files byte for byte.

The build derives `SOURCE_DATE_EPOCH` from the last commit affecting the blit shader sources or either build-string source, unless explicitly supplied. This run used 1797029960. The previous hardcoded retail build times were removed. Qt reads the checkout's blit sources. The packaged Qt shared libraries are read-only link dependencies. No retail build ID, CRC, timestamp or extracted shader was substituted in the recorded outputs.

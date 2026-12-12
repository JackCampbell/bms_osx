# Linux raw hashes for Black Mesa 26713286

**0 of 50 installed files match retail.** Twenty files now differ only in the GNU build ID and debug-link checksum, up from thirteen. The other thirty still differ in code or data. The check includes the 49 default modules and `bin/video_services.so`. [The TSV](linux-raw.tsv) gives both SHA-256 digests for each file, the changed sections and byte counts. A matching digest of two independent files is the only passing result. The checker reads the entire file, including ELF headers, padding, the GNU build ID and debug link. It rejects missing files and comparisons of the same inode.

This run started from the merged Windows and Linux sources with fresh private object directories. The 101 Scout projects built 4,330 objects with no failed compilations or missing outputs. The 50 installed files all have valid links to their own debug companions. The default check and the check with video included agree on the 49 shared files. An independent `shasum -a 256 -c` pass verified all 100 digests.

## 20 files differ only in two fields

I compared every file offset outside the 20-byte GNU build ID descriptor and the four-byte debug-link CRC. The following files have identical lengths, headers, section contents outside those two fields, debug filenames and padding. All 13 files in the previous group remain here.

| Differing bytes | Files |
|---:|---|
| 23 | `bin/launcher.so` |
| 24 | `bin/libtier0.so`, `bin/libtier0_srv.so`, `bin/libvstdlib.so`, `bin/libvstdlib_srv.so`, `bin/shaderapiempty.so` |
| 24 | `bin/shaderapiempty_srv.so`, `bin/soundemittersystem.so`, `bin/soundemittersystem_srv.so`, `bin/scenefilecache.so`, `bin/scenefilecache_srv.so` |
| 24 | `bin/libtogl.so`, `bin/stdshader_dbg.so`, `bin/bugreporter_filequeue.so`, `bin/bugreporter_public.so`, `bin/serverplugin_empty.so` |
| 24 | `bin/sourcevr.so`, `bin/vtex_dll.so`, `srcds_linux`, `bms_linux` |

The linker computes its ID before stripping. The debug-link checksum covers the separate debug file. The depot manifests surveyed for this build contain no matching debug companions. The stripped executables lack the original DWARF line tables, compiler records and include paths. The checkout has reconstructed source, changed line numbers and replacement headers. The two hashes cannot identify which combination produced the missing records.

Two independent Scout i386 builds of `srcds_linux` gave `d6021c106de37f450993871dc15ab7498104f7d35477cd9f1a17c3212ba3f89e`. Retail is `9bf1d9ba290c2307e3febcd68270663b3e4e19e680c586e7372aead695a5d5ae`. The TSV records the current fresh build. Using the earlier `dedicated_main/main.cpp` from `2669e1044` changed the native ID and CRC again with identical code. Earlier trials covered DWARF 2, debug levels 0, 1 and 3, GNU C++98 and C++0x, strict C++11, and two changes to optimization flags. None recovered the retail digest. The native sidecar contains compilation units for both `main.cpp` and GCC's `crtfastmath.c`.

## The other 30 files

The delta is the built `.text` size minus retail, in bytes. Where both variants share the same finding, the row lists both. The table identifies a concrete difference to investigate in each file. A change in one archive can shift thousands of addresses. The TSV counts unequal bytes at equal offsets, including any trailing bytes in the longer file. It compares `.text` separately at section-relative offsets.

| File under the game root | Delta | Remaining evidence |
|---|---:|---|
| `bin/ServerBrowser.so`, `bin/vguimatsurface.so` | 0 | The two modules share a remaining comparison in `AnimationController::CancelAnimation`. The texture dictionary in vguimatsurface also emits five methods in a different order. |
| `bin/bsppack.so` | +16 | The BSP swapper and LZMA encoder differ. See the compiler trials below. |
| `bin/inputsystem.so` | 0 | Two code bytes differ in references to the shifted `.jcr` section. The exception table is 19 bytes shorter and unwind records occur in a different order. |
| `bin/datacache.so`, `bin/datacache_srv.so` | +32 | Studio byte swapping emits `ProcessMDLFields` before `ByteswapVVD`. Their lengths and the size of `ByteswapIKRules` differ. |
| `bin/materialsystem.so`, `bin/materialsystem_srv.so` | +16 | The client emits 1,706 bytes for `FindMaterialEx` against 1,705. Parallax cubemap methods and several queued render calls occupy different positions. |
| `bin/studiorender.so`, `bin/studiorender_srv.so` | +16 | `R_StudioBuildMeshGroup` is 8,475 bytes against 8,452. |
| `bin/vphysics.so`, `bin/vphysics_srv.so` | +240 | Both now have 5,206 unwind ranges against 5,201. Force and torque methods differ in order. The client emits 22,965 bytes for `qh_initflags` against 22,998. |
| `bin/shaderapidx9.so` | +432 | The shader shadow startup code and hardware configuration methods differ in order. |
| `bin/stdshader_dx9.so` | -32 | The five post-processing shaders now have the expected method order. The shadow buffer draw method measures 1,363 bytes against 1,368, and `DrawGB4Way` measures 16,360 against 16,386. |
| `bin/vgui2.so` | -400 | Two fewer unwind ranges. The scheme manager methods differ in order and `ReloadFontGlyphs` is 3,044 bytes against 3,080. |
| `bin/GameUI.so` | +843,776 | 13,804 unwind ranges against 9,142. The available GameUI source set differs from the shipped BaseModUI implementation. |
| `bin/GameUI2.so` | -272 | After restoring public object order, retail still has an extra 123-byte vector initializer and four more bytes in `.init_array`. Its source file is unknown. |
| `bin/BlackMesaUI.so` | -1,360 | Qt-generated code differs. The checkout's blit shaders and source timestamps also produce a different resource table. |
| `bin/vaudio_vorbis.so` | -208 | 632 unwind ranges against 631. The stream decoder, initialization and factory differ in size and inlining. |
| `bin/video_services.so` | +11,968 | Retail carries GCC 4.8.1 Steam Runtime tags. The available 4.8.4 build has 600 unwind ranges against 562. |
| `bin/filesystem_stdio.so` | -27,312 | The Crypto++ archive differs. There are 5,928 unwind ranges against 6,371. |
| `bin/dedicated.so`, `bin/dedicated_srv.so` | -31,744 | Both link replacement Crypto++ and libedit inputs. Each has 6,638 unwind ranges against 7,091. |
| `bin/replay.so`, `bin/replay_srv.so` | -225,328 and -216,656 | The available curl archives differ from retail's embedded 7.39.0. The dedicated image has 529 fewer unwind ranges. |
| `bin/engine.so`, `bin/engine_srv.so` | -1,620,784 and +2,144 | Replacement static libraries, different startup code and source-derived build strings. The two links have 17,450 and 7,783 unwind ranges against 22,464 and 7,684. |
| `bms/bin/client.so` | +17,504 | The build has 418 more unwind ranges. The first PLT range is 8,192 bytes against 8,288. The build string uses the source epoch. |
| `bms/bin/server.so`, `bms/bin/server_srv.so` | +4,720 and +5,552 | Both have 31 more unwind ranges. Near the start of each image the 91-byte `CRandSimTimer::Set` clone occupies a different position from retail's 209-byte range at the same index. |

## Changes in differing code bytes

These counts compare the matrix at `7a334cf65` with the fresh build at `476e010b1` at the same offset within `.text`. They include shifted instructions and addresses. A smaller count does not establish a whole-file match.

| Module | Previous | Current |
|---|---:|---:|
| `bin/ServerBrowser.so` | 1,042,924 | 1 |
| `bin/vguimatsurface.so` | 1,061,253 | 1,093 |
| `bin/inputsystem.so` | 2,341 | 2 |
| `bin/vphysics.so` | 1,352,042 | 683,196 |
| `bin/vphysics_srv.so` | 1,351,592 | 678,539 |
| `bin/materialsystem.so` | 605,201 | 601,691 |
| `bin/materialsystem_srv.so` | 602,898 | 601,201 |
| `bin/stdshader_dx9.so` | 825,064 | 822,950 |
| `bin/studiorender.so` | 271,759 | 297,733 |
| `bin/studiorender_srv.so` | 272,338 | 296,536 |
| `bin/bsppack.so` | 380,828 | 406,012 |

The total number of differing bytes fell from 90,909,335 to 84,967,325 across the installed files and from 59,329,899 to 54,413,988 within `.text`. Of the 50 files, 22 have fewer differing code bytes, 18 have the same count and 10 have more. The increases are in `bin/filesystem_stdio.so`, `bin/engine.so`, `bin/dedicated.so`, `bin/dedicated_srv.so`, `bin/studiorender.so`, `bin/studiorender_srv.so`, `bin/replay_srv.so`, `bin/vgui2.so`, `bin/bsppack.so` and `bin/GameUI2.so`. A shared function growing to its retail size can move an entire block of code in a file that still has an earlier size mismatch.

## Changes in this run

- Before changing PIC KeyValues, I compared all allocated sections and relocations in the merged KeyValues and ConVar objects against the previous Linux objects. The client, dedicated and non-PIC builds agreed in all six comparisons.
- The PIC KeyValues savers went from 3,080 and 4,804 bytes to 3,096 and 4,836. The color buffer shares the switch scope. The PIC build also uses the later `IsEmpty` definition and checks the allocation in `FromString`. This recovered both savers at the default optimization settings. Both libvstdlib and soundemittersystem variants, launcher and vtex_dll now differ only in the two metadata fields.
- ToGL needed more than the saver fix. I inferred eight static buffer slots from the 16 MiB span between symbols and the 2 MiB stride in the lock routine. Lock selects only the first two. The persistent vertex and index buffer sizes are 16 and 2 MiB. Restoring the half-float draw format, splitting shader name checks and moving the shader-cache scratch buffer into the program-pair routine brought libtogl into the same group.
- Separate focus branches recovered the 724-byte Frame method. Changing the resource cache ownership branches matched BuildGroup. The Linux RTTI marks the Panel virtual base as non-public. The build uses private inheritance for that marker. In the linked ServerBrowser file the only difference outside the two metadata fields is at file offset `0x1024d5`, in `AnimationController::CancelAnimation` at +0x95. GCC compares the same operands in reverse order for equality. The operand order is already present during RTL expansion. Loop rewrites, symbol types, branch tests, optimization passes and CPU tuning did not remove it.
- Steam Input now emits 482 and 477 bytes for the two action-origin methods. Its method and table order, controller polling and debug strings match. Both remaining instruction bytes, at file offsets `0x51a4` and `0x51b8`, refer to `.jcr`, which is 16 bytes earlier. The exception table starts diverging in the constructor and the two action-registration routines. The event-vector destructor and string comparison function also have different positions in the unwind table.
- In both vphysics projects the solver now inlines the vector cross product and simplex assignment. The client solver went from 5,124 to 4,247 bytes. A separate inlining change recovered the 896-byte pair removal method. The two modules each went from 1,280 to 240 excess code bytes.
- The material libraries now emit the lookup comparator and the translucency methods in retail order. Moving parameter accessors ahead of the fallback and draw methods recovered the first five shader method groups in `stdshader_dx9.so`.
- For studio byte swapping, limiting single-function inlining recovered the 1,336-byte VVD and 2,398-byte IK routines. It left `ProcessMDLFields` at 3,850 against 3,913 and retained the wrong method order. I left the defaults in place. Tests of the texture wrappers changed order at the cost of previously matching function bodies. I rejected those changes too.

## Earlier experiments

- The Linux i386 shader library now emits the five-byte modulation shadow function. The legacy non-PIC tier1 archive uses the older ConVar constructor order and KeyValues branch layout. These changes brought `stdshader_dbg.so`, `bugreporter_filequeue.so` and `serverplugin_empty.so` into the two-field group. Recompiling the ordinary PIC KeyValues and ConVar objects produced the same bytes as before.
- The bsppack LZMA wrapper now calls libc and omits the unused opportunistic compressor in this build. That run reduced the code size gap from 960 bytes over to 32 under. It has 1,641 unwind ranges on each side. `LzmaEnc_CodeOneBlock` still measures 10,700 bytes against 10,702.
- The call sites at `0x24780` and `0x248be` identify the edge and brush helpers for lump IDs 12 and 18. GCC's inlining dump reports the large-function growth limit for the area-portal and cubemap copies. The retained `SwapBSPFile` is 13,553 bytes against 13,537. I compared 154 object builds including the control, changes to branch prediction, template instantiation order, specializations and separate copy paths. Explicitly instantiating 14 copy helpers gave the correct helper set and no differences outside relocations in the swapper. It also shrank `LoadBSPFile` from 11,164 to 8,181 bytes, grew `PrintBSPFileSizes` from 4,182 to 7,040 and grew `RepackBSP` from 2,588 to 2,652. I rejected that change. None of the trials preserved all four functions.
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

The last command exits 1 for any mismatch, missing file or comparison with the same inode. Omit `--all` to check the 49 default modules. The recorded outputs are under `obj_bms/clean/game` in this checkout. To repeat just the checks here, set `G="$PWD/obj_bms/clean/game"` and write the results to fresh files.

The compile used the Scout amd64 front end and i386 assembler. The final link used the Scout i386 image. Independent project groups compiled concurrently in the same private variant. I rebuilt affected objects and dependencies after source changes and reran the full 101-project plan after the final VGUI edit. No object cache from an older checkout was used. Omitting the FASTAS step uses i386 GCC throughout and can change the DWARF paths and the resulting build ID and CRC. No game or macOS runtime tests ran in this pass.

The build derives `SOURCE_DATE_EPOCH` from the last commit affecting the blit shader sources or either build-string source, unless explicitly supplied. This run used 1797029960. Qt reads the checkout's blit sources. The packaged Qt shared libraries are read-only link dependencies. No retail build ID, CRC, timestamp or extracted shader was substituted in the recorded outputs.

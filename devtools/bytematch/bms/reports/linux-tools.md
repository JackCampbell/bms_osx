# Linux i386 modules previously checked only for layout

See the [raw hash comparison](linux-raw.md) for the subsequent 50-file run and the remaining differences by filename.

The nine modules gained 257 exact function matches and lost none against Black Mesa build 26713286, depot 362892. The same strict matcher and maps measured both builds. Exact functions rose from 1,676 of 1,913 (87.61%) to 1,933 of 1,934 (99.95%). Exact bytes rose from 601,577 of 682,892 (88.09%) to 645,197 of 658,750 (97.94%). The compiler emits different functions and sizes under the recovered flags. The number of translation units where every named function matched rose from 37 of 48 to 47 of 48.

The November [whole-tree report](linux.md) had function results for 40 of 49 modules. The Linux driver now has name sources for all 49. This run rebuilt the nine omitted modules and their dependencies, 295 objects across 25 projects. It leaves the historical dedicated-server and static-library total unchanged. The stale prebuilt video_services remains outside the 49.

| Module | Before, exact / named | After, exact / named | Unpaired after | Differing linked .text bytes before | After |
|---|---:|---:|---:|---:|---:|
| bms_linux | 2 / 2 | 3 / 3 | 0 | 1,436 | 0 |
| bsppack | 589 / 591 | 590 / 591 | 2 | 386,946 | 382,913 |
| bugreporter_filequeue | 22 / 105 | 114 / 114 | 0 | 231,514 | 120,827 |
| bugreporter_public | 33 / 129 | 136 / 136 | 0 | 152,359 | 0 |
| libtogl | 610 / 610 | 610 / 610 | 0 | 263,832 | 263,832 |
| serverplugin_empty | 18 / 72 | 76 / 76 | 0 | 290,832 | 161,383 |
| sourcevr | 98 / 100 | 100 / 100 | 0 | 6 | 0 |
| stdshader_dbg | 156 / 156 | 156 / 156 | 0 | 27,186 | 27,186 |
| vtex_dll | 148 / 148 | 148 / 148 | 0 | 371,963 | 371,963 |

The function columns cover each project's own objects. They count aliases by name. The report's coverage percentage now counts distinct paired addresses, so constructor aliases cannot push coverage above 100%. A stripped target's map covers only known names. The linked comparison includes archives, alignment and resolved addresses. It compares the original files directly and counts length differences. A change in code size can shift every following function.

The launcher, public bug reporter and SourceVR each differ only in the build ID and debug-link CRC. In this run 23, 24 and 24 bytes differed respectively. No file was patched. None of the nine files had an identical hash.

## Evidence

- The Linux launcher's second init-array entry at 0x8048740 prints the old control words, sets x87 to double precision and MXCSR to the default exception mask, then prints both new values. The old launcher already matched main and its debugger helper. VPC now names the i386 executable bms_linux.
- Both bug reporters and serverplugin_empty carry DT_TEXTREL. Removing PIC alone left filequeue .text 45.1% too large. VPC's original Pentium 4 and Core 2 tuning flags, including its vectorization settings, matched the project objects. The three modules link private non-PIC copies of their static dependencies. The loader resolves imported calls and absolute addresses in the code. The matcher now checks their dynamic symbols and addends, and reads absolute string and constant addresses. Targets without a retail name can still be undecidable.
- The older archive builds check for allocation failure in KeyValues::FromString and omit vec3_angularimpulse. The resulting 744-byte parser matches filequeue at 0xf180 and serverplugin_empty at 0x12350. The 144-byte mathlib initializer matches serverplugin_empty at 0x8320. These archive functions are outside the table.
- SourceVR calls IsTrackedDeviceConnected at slot 15, GetBoolTrackedDeviceProperty at 16 and GetFloatTrackedDeviceProperty at 17. The retail OpenVR export inventory places render models on a separate interface. Only the Linux i386 SourceVR client changes its header layout. The remaining two .text differences were tier2 references to the precacher array. Seven symbol-rich retail modules put it four bytes after the frame counter. The rebuilt tier2 copies retained 80 / 80 exact in engine_srv and 10 / 10 in filesystem_stdio.
- The bsppack V7 static-prop descriptor at 0xac2d8 has 16 fields. It stores 32-bit flags at offset 64 and two 16-bit lightmap dimensions at 68 and 70. The old 15-field descriptor used byte flags and diffuse modulation. The 217-byte initializer at 0x168e0 now matches.
- libtogl and stdshader_dbg use the survey's r3g maps plus three missing names. The other stripped modules use project maps. The maps pair unstripped Scout symbols with retail .text unwind entries in address order. Each recorded FDE index is zero-based. Short or non-identical bodies get lower confidence. The bsppack exceptions use the lump IDs passed by SwapBSPFile. The launcher uses its constructor table, strings and main's call site. The maps store names, addresses and evidence only.

## Remaining differences

SwapBSPFile at 0x232b0 is the only named miss, 13,553 compiled bytes against 13,537 retail. The inlining choices differ. For example, retail calls separate edge and brush helpers for lump IDs 12 and 18, and calls the brush-side helper for 19 at 0x249fe. The rebuild emits separate area-portal and cubemap sample helpers instead. Those two templates have no supported standalone retail pairing.

KeyValues::SaveKeyToFile in the non-PIC archives takes 2,106 bytes against 2,084. The empty-string branch and alignment differ. Matching FromString moved subsequent code by 16 bytes, so filequeue has more offset differences than an intermediate build with the wrong parser. ConVar constructor order and KeyValues::IsEmpty placement also differ. The regular PIC KeyValues saver and its helper account for a 48-byte .text shortfall in libtogl and vtex_dll. stdshader_dbg lacks a five-byte unwind entry at 0x3fe10. The bsppack archive code also differs. No runtime or macOS game tests were run.

## Reproduce

Run in a fresh checkout with the local Scout images, VPC binary, assembler, link inputs and survey maps. The reference files live under /Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286. The baseline was 2342bac51 with the int23 library inputs and freshly compiled project objects. The saved baseline results and new results are in /Volumes/Expansion/mac-ports/blackmesa-work/t3-32a8b09f-linux under t3before/res and t3verify/res. The baseline executable was hl2_linux.

```bash
D=devtools/bytematch/bms
W=/Volumes/Expansion/mac-ports/blackmesa-work
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
export OUT="$W/bms-linux-recheck" CPUS=2 JOBS=3 CNAME=bms-linux-recheck
targets=(bugreporter_filequeue bugreporter_public serverplugin_empty sourcevr bms_linux libtogl stdshader_dbg vtex_dll bsppack)
GAME=bms "$D/linux/gen_makefiles.sh"
python3 "$D/linux/test_nonpic.py"
FASTAS=1 TARGET=objs "$D/linux/build_tree.sh" recheck "${targets[@]}"
"$D/linux/build_tree.sh" recheck "${targets[@]}"
python3 "$D/linux/report.py" recheck "${targets[@]}" --jobs 2
python3 "$D/integration/compare_res.py" "$W/t3-32a8b09f-linux/t3before/res" "$OUT/recheck/res" "${targets[@]}"
set +e  # wholefile.py exits 1 when any bytes differ
for m in "${targets[@]}"; do
    file="bin/$m.so"
    if [ "$m" = bms_linux ]; then file=bms_linux; fi
    python3 "$D/linux/wholefile.py" --no-patch "$OUT/recheck/game/$file" "$R/$file"
done
```

The VPC warning about the Windows-only trktool.h is expected. Check the 25 build rows for zero failures and the nine match rows above. The whole-file tool exits 1 on differences, including differences confined to metadata.

# Why the Win32 function scores and raw DLL differences diverge

## Follow-up on the engine JPEG library

Compiling the 23 JPEG objects used by the Win32 engine with VC10 SP1 puts the JPEG code at its retail address. All 177 linked functions match at the corresponding offsets after excluding COFF relocation fields. Of 77,255 function bytes, 203 still differ. 109 functions match literally. The comparison uses the object's relocation records to check the rebuilt and retail bytes independently. It does not establish the identity of every address target.

| Scoped engine link | Whole-file differences | Raw code differences | Code size relative to retail |
|---|---:|---:|---:|
| VC12 JPEG | 4,057,076 | 2,996,499 | +21,632 |
| VC10 SP1 JPEG | 3,444,201 | 2,618,604 | -160 |

These links used the same integration 12 engine objects, SDK bitmap encoders combined with bitmap.lib, the CRT ftol3 object, system and DirectX libraries first, and sorted project archives. The VC12 control used the cached JPEG archive. I rebuilt its 23 linked members from source with the JPEG project's Release flags, embedded debug data and VC10 headers. The other archive members remained unchanged. Both links used the VC12 librarian and linker. The raw code hashes were `d39999f89e26cfb90c265f325434f1af215798cab577f520df4c0ac275a340fa` and `27c9956a56669fd62622023e2286687c465ffbf8e4dbebb432e5304b78750661`. With the older integration 12 library order the same compiler change put JPEG 216,816 bytes early and increased raw code differences by 2,221. Neither experiment updates the complete ledger or the historical function scores.

To enable this compiler for a fresh build, download [Microsoft's Windows SDK 7.1 compiler update](https://www.microsoft.com/en-us/download/details.aspx?id=4422). Run the setup script once with 7z and msiextract available. It checks the package digest and stages only the compiler files and headers in the local toolchain cache. An empty `BMS_JPEG_VC10` selects the VC12 control. Use separate clean output directories for each compiler because cached objects retain the old compiler's output.

```sh
B=devtools/bytematch/bms
bash "$B/win/setup_jpeg_vc10.sh" "$HOME/Downloads/VC-Compiler-KB2519277.exe"
# After building engine with build9.py, set OUT to the Release tree's parent.
python3.11 -B "$B/win9/probe_jpeg.py" "$OUT/Release/engine/engine.dll" \
    "$DEPOT/bin/engine.dll" "$OUT/Release/utils_jpeglib"
```

The [engine order follow-up](windows-engine-order.md) checks the voice and client session code on the same inputs. It reduces raw code differences by another 227,371 bytes.

## Historical comparison

On the retained integration 12 links, 11,144,229 of 13,112,217 differing code bytes (85.0%) lie inside rebuilt functions that [winmatch](../win/winmatch.py) found in retail. Almost all of those functions moved. Comparing the same bodies at their recorded retail addresses leaves 1,286,391 differing bytes. All fall in relocation fields or apparent branch displacements. Even the stricter named subset goes from 10,126,150 differences to 1,091,667.

The largest shared problem is placement and ordering of code. Server has the clearest evidence of reordering. Of its 4,669,415 strict bytes, at most 2,714,155 fit in retail order without overlapping. Changing the starting address or padding alone cannot reconcile these pairings.

The [server link trial](windows-server-order.md) compares two later link orders on the same retained objects and checks the 120 historical target conflicts separately.

## Which builds the numbers describe

I ran the [layout probe](../win9/probe_layout.py) in a worktree based on `b2f584494` against the retained integration 12 DLLs and their original measurement JSON. I checked the raw counts with [raw_pe](../win9/raw_pe.py) and the retail hashes against the [complete ledger](windows-raw.tsv) for depot 362894, build 26713286. All three retained build hashes differ from the later ledger. No new build or full matcher run took place.

| DLL | Integration 12 file differences | Integration 12 .text | Later ledger file differences at `b3f2b81a5` | Later .text |
|---|---:|---:|---:|---:|
| engine | 4,248,422 | 3,176,526 | 4,120,094 | 3,015,140 |
| client | 5,886,668 | 4,102,833 | 5,682,585 | 3,892,830 |
| server | 8,685,754 | 5,832,858 | 8,686,869 | 5,832,590 |

Each file comparison includes 10,344 retail certificate bytes absent in the rebuild. Section counts compare offsets within each section. Whole-file counts use file offsets, so shifted section boundaries prevent simple addition. All remaining tables use integration 12.

## Historical coverage

The [96.2503% score](windows.md) covered 16 modules. These three alone scored 95.36% of rebuilt procedure bytes and 88.92% of estimated retail non-CRT bytes. The first denominator uses PDB procedures selected by object ownership. The second uses surveyed starts and estimated sizes, after CRT exclusions. A hit credits the entire survey size at that start. Search can find a body inside another range or reuse a start for many functions.

| DLL | Found / rebuilt bytes | Covered / retail estimate | Strict bytes | Named target conflicts | Ambiguous search bytes |
|---|---:|---:|---:|---:|---:|
| engine | 2,665,137 / 2,789,414 | 2,681,089 / 3,026,228 | 2,603,400 | 18 | 6,120 |
| client | 3,450,649 / 3,625,279 | 3,390,849 / 3,898,089 | 3,118,548 | 88 | 98,639 |
| server | 5,341,317 / 5,600,193 | 5,122,538 / 5,665,144 | 4,669,415 | 120 | 258,400 |

Found includes named matches with target conflicts and unnamed matches. Strict requires a named masked match with no known target conflict. Unknown targets still pass. The 226 conflicting procedures remain outside strict. Only 18,182 found bodies (1,020,013 bytes) match literally in full at the chosen locations.

## New measurements on the same files

The first three columns partition fixed-offset .text differences by the procedure covering the rebuilt byte. Outside includes vendor code, CRT, padding, other unmeasured bytes and any retail-only tail. The last two columns compare just the found bodies after pairing. They use the first recorded search hit for ambiguous functions.

| DLL | Inside found | Inside misses | Outside procedures | Paired HIGHLOW | Paired branch |
|---|---:|---:|---:|---:|---:|
| engine | 2,597,479 | 121,422 | 457,625 | 105,224 | 77,438 |
| client | 3,356,820 | 170,665 | 575,348 | 253,247 | 122,014 |
| server | 5,189,930 | 252,951 | 389,977 | 482,996 | 245,472 |

HIGHLOW requires a four-byte relocation at the same relative position on both sides. Capstone checks matching instruction boundaries and direct branch encodings for the remaining changed bytes. Linear decoding can interpret inline data as instructions. Neither test establishes the identity of a target. Of 11,457,103 found bytes, only 101 belong to functions at the same section offset.

For strict pairs in rebuilt address order, the probe maximizes the sum of procedure sizes subject to each retail range ending before or at the next start. Reordering, folded functions or bad pairings can all exclude bytes. Even the most common shift accounts for only 101,944 strict bytes in server, at a retail address 2,119,744 bytes higher.

| DLL | Strict fixed | Strict paired | Strict bytes excluded by order | Distinct retail bytes spanned by all hits | Extra candidate locations | Extra distinct bytes |
|---|---:|---:|---:|---:|---:|---:|
| engine | 2,537,649 | 178,164 | 118,910 | 2,659,753 | 156 | 2,850 |
| client | 3,035,134 | 311,200 | 366,197 | 3,362,685 | 759 | 14,338 |
| server | 4,553,367 | 602,303 | 1,955,260 | 5,100,996 | 1,507 | 62,575 |

For each ambiguous search hit, the probe tries an unused location only when the nearest strict neighbors agree on the shift. It compares the whole body again with the current winmatch field masks. The first-hit rule leaves 79,763 distinct retail bytes out of the original ranges. These are alternative locations for existing functions. They earn no new strict credit. Range unions use actual rebuilt lengths and can cross survey boundaries, so they cannot be added to the old retail score.

## Where the unresolved work sits

| DLL | Missed functions | Missed bytes | No named partner | Same mnemonics | Near | Different |
|---|---:|---:|---:|---:|---:|---:|
| engine | 193 | 124,277 | 96,032 | 3,551 | 13,469 | 11,225 |
| client | 182 | 174,630 | 113,631 | 4,156 | 36,449 | 20,394 |
| server | 321 | 258,876 | 41,574 | 24,425 | 118,603 | 74,274 |

These are whole procedure sizes. A single changed constant can cost the whole function. Near means at least 90% mnemonic sequence similarity. Weak names, compiler choices and changes to function boundaries can all produce misses. No missing-source count follows from these numbers.

* **Engine and client libraries.** Both old linker maps assign S3TCencode to `nvtc_stub.obj`. In each retail image, 13 contributions from the SDK bitmap archive match after masking COFF relocations. They occupy 3,360 bytes at .text offset 0 and 15,824 bytes starting at offset 7,520. Comparing the intervening runs against the 197,632-byte rebuilt prefix reduces 192,955 differences to 3,714 in engine and 4,606 in client. This is a comparison experiment. The [current builder](../win/build.py) already selects SDK objects. The old stub explains part of the historical gap and gives no evidence that the later build still lacks this code.
* **Engine JPEG.** The 23 distinct `jpeglib:` members in engine.map own 167 misses totaling 98,941 bytes, including 50,587 in jfdctint.obj. Retail's Rich header has 23 inputs with product/build 170/40219 and seven with 224/40629. The rebuild has zero and 30 respectively. That supports a VS2010 SP1 versus VS2013 Update 5 C compiler difference. Rich counts alone cannot assign individual objects. The first retail JPEG label in the survey sits at the same offset as the first paired client initializer. Engine's first paired initializer follows 78,592 bytes later. Outside JPEG, l_studio.obj accounts for 12,479 missed bytes.
* **Client and server code.** Client's largest missed object is newrenderer.obj at 33,479 bytes. The survey pairs the 10,306-byte CCSMParallelSplit::CalculateShadowFrustaParallelSplits with a 10,145-byte retail range. Server has 217,302 missed bytes with named partners. Its largest missed objects are npc_gonarch.obj (27,716) and npc_nihilanth.obj (21,973). Start with server object order for raw identity and these named pairs for function recovery. The retained link logs use the same /OPT:REF and /OPT:NOICF switches across the three DLLs. They do not establish the retail switches.

The survey alone leaves 345,740, 507,731 and 543,002 estimated bytes unhit respectively. Of those, 287,320, 210,170 and zero start before the first paired rebuilt procedure. This includes the vendor regions above. The original matcher also excluded CRT bodies found through the PDB, reducing those gaps by another 601, 491 and 396 bytes. The saved JSON retains the totals without those individual CRT addresses.

## Reproduce

Run each command separately at the repository root with pefile, Capstone, LLVM and the retained caches. The JSON supplies the retail path. Use `--retail` to override it. Check both SHA-256 values before interpreting a run because the historical JSON carries no image digests.

```sh
P=devtools/bytematch/bms/win9/probe_layout.py
W=/Volumes/Expansion/mac-ports/blackmesa-work/windows/int12-out
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
RUN=/tmp/bms-build-slot.4TT41yoz/run
"$RUN" python3 -B "$P" "$W/FC/measure/engine.json" "$W/FC/Release/engine/engine.dll" --survey "$M" --sdk-bitmap "$W/../bitmaplib"
"$RUN" python3 -B "$P" "$W/FB/measure/client_bms.json" "$W/FB/Release/game_client/client.dll" --survey "$M" --sdk-bitmap "$W/../bitmaplib"
"$RUN" python3 -B "$P" "$W/FA/measure/server_bms.json" "$W/FA/Release/game_server/server.dll" --survey "$M"
"$RUN" python3 -B -m unittest discover -s devtools/bytematch/bms/win9
"$RUN" python3 -B -m unittest discover -s devtools/bytematch/bms/win
```

| Retained DLL | Build SHA-256 |
|---|---|
| engine | `0efb30df14a44d51e546344868c10755f244a0736825df5093d2af7a6ad8de08` |
| client | `98ad34da6e3436b6017dee3b535aafb92043ea993812930a5e5abb9a3d519f47` |
| server | `12c54f086ca3ba5d6241804addc1e71aa34a7a87e79ea05c8acf10cba1870af1` |

For the JPEG check, use the same paths and join the archive members in the retained linker map to the missed procedure records. The two Rich rows print in retail and rebuilt order.

```sh
export W
"$RUN" python3 -B - <<'PY'
import json, os
from pathlib import Path
import pefile
fc = Path(os.environ["W"]) / "FC"
record = json.loads((fc / "measure/engine.json").read_bytes())
dll = fc / "Release/engine/engine.dll"
with dll.with_suffix(".map").open(errors="replace") as f:
    members = {line.split()[-1].split(":")[-1] for line in f if "jpeglib:" in line}
miss = [r for r in record["functions"] if not r["found"] and r["tu"] in members]
print(len(members), len(miss), sum(r["size"] for r in miss))
for path in (record["retail"], dll):
    with pefile.PE(str(path), fast_load=True) as pe:
        values = pe.parse_rich_header()["values"]
        print([(k >> 16, k & 65535, n) for k, n in zip(values[::2], values[1::2])
               if (k >> 16, k & 65535) in ((170, 40219), (224, 40629))])
PY
```

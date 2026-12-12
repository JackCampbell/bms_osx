# BlackMesaUI on Win32, build 26713286

## Renderer and QML setup after `3cc875720`

Both scoped links have 46,305 differing bytes against retail, down by 478. The original survey and [winmatch](../win/winmatch.py) report 70 strict matches and 439 of 445 functions found, up from 67 and 432. They account for 89,462 of 95,313 rebuilt function bytes. The full ledgers are unchanged.

| Trial | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Prior link | 46,783 | 18,869 | 12,040 | 678 | 4,561 |
| Pass both EGL strings as QString references | 174,697 | 103,366 | 34,986 | 681 | 9,651 |
| Internal framebuffer and key handlers | 46,780 | 18,865 | 12,041 | 678 | 4,561 |
| Separate EGL warning helpers and shared debug output | 167,864 | 100,998 | 45,381 | 711 | 10,139 |
| Internal framebuffer, key handlers and direct renderer field access | 46,568 | 18,700 | 11,996 | 678 | 4,559 |
| Add explicit empty image provider flags, both final links | 46,305 | 18,437 | 11,996 | 678 | 4,559 |

All counts above compare raw bytes at the original offsets. The EGL trials were independent experiments. Passing both strings as QString references put the internal framebuffer function at retail RVA `0x2740` but pushed render to `0x2bd0`. The separate warnings gave .text$x the retail length of `0x2b7c`, but .text$x started 16 bytes late and .rdata grew by 80 bytes. Neither change is in the final links.

### New matches

* On Win32 x86 the instance writes the renderer fields directly during setup and updates the texture handle and dimensions under the same mutex. It reads both dimensions directly for window geometry. This reproduces MSVC's register choices and reloads. The 1,392-byte constructInstance at `0x4100` and the 101-byte updateWindowGeometry at `0x6fb0` are strict matches with 21 and zero raw differences respectively. The 140-byte setShareableTextureHandle matches by masked search at `0x6970`.
* Passing an empty QQmlImageProviderBase::Flags instead of relying on the default zero argument lets MSVC push zero directly. The 279-byte createQmlEngine at `0x47b0` is the third new strict match. Four bytes still differ.
* Testing keyboard codes below JOYSTICK_FIRST first and comparing the saved repeat key to the released key yields unique masked matches at `0x5050` and `0x5170`. The signal values and repeat behavior are unchanged.
* A single return for the unchanged-size and resize paths gives ensureInternalFramebufferObject a unique 637-byte masked match at retail `0x2740`. The rebuild still places it at `0x25d0`. The renderer range `[0x1aa0, 0x3140)` still has 4,264 raw differences. The external framebuffer checks, failure cleanup, context retry and texture lock release are unchanged.

### Exception handlers

I followed each function's pushed handler address to the MSVC function information and unwind map, then checked the cleanup instructions against the rebuilt link map. In createQmlEngine the two allocation cleanups and the QString destructor now all use `[ebp - 0x10]`, as in retail. The handler's frame offsets changed from `-0x10, -0x14` to retail's `-0xc, -0x10`. Both handlers load the function information at `0x250f4`.

| Owner | Retail handler RVA | Rebuilt handler RVA | Retail states | Rebuilt states |
|---|---:|---:|---:|---:|
| ensureExternalFramebufferObject | 0x19e48 | 0x19dd9 | 26 | 16 |
| render | 0x19ee8 | 0x19ec8 | 6 | 6 |
| requestCleanup and requestRender | 0x19f1b | 0x1a6ab | 1 | 1 |
| requestInitialization | 0x19f4b | 0x19efb | 1 | 1 |
| Renderer constructor | 0x1a01c | 0x19fbc | 4 | 4 |
| constructInstance | 0x1a16e | 0x1a0de | 12 | 12 |
| createQmlEngine | 0x1a1ef | 0x1a15f | 3 | 3 |

Retail emits three groups of five cleanups for the EGL vendor, version and extension messages. Each group has three QStrings, a QByteArray and a QDebug. The rebuild shares a five-state logEglString helper and has extra error paths. The event allocation cleanups also fold differently. The rebuild places the handler shared by requestCleanup and requestRender with requestUpdate. Retail places it before the requestInitialization handler.

In `[0x19cf0, 0x1c83c)`, .text$x has 9,958 differing bytes, up five. The five additional differences occur after RVA `0x1b000`. Another 210 bytes differ through the end of raw code. For diagnosis only, comparing the 170 bytes of .text$yd at `0x1c840` with retail at `0x1c870` leaves five differences. The code virtual size is still `0x1b8ea`, 48 bytes short of retail.

### Verification

Follow [Reproduction](#reproduction) with a fresh private null-graphics prefix. After prepare, reuse the twelve project objects and seven import libraries from the prior Release directory. Recompile steps `1`, `2` and `8` separately for the renderer, instance and renderer moc. Run relink and the original survey twice. Both links agree byte for byte in .text, .data and .reloc. Seven .rdata bytes differ between the two.

Both links preserve all 432 previous hits by name, size and masked search address where reported, and all 67 prior strict matches. I also checked the 405, 403, 411 and 419 earlier hits using the lambda and folded alias checks below, including all 17 original folded aliases. The instance and renderer constructors still match at `0x37d0` and `0x38a0`. All 2,124 IAT bytes, 521 import slots and 470 Qt hints agree with retail. Both links export CreateInterface at `0x1710` and resolve all 511 depot imports.

All 50 Python tests passed. For the three changed C++ files, preprocessed tokens and ordered include names agree with `3cc875720` under Win64, Darwin, 32-bit Scout and Win32 ARM defines. I did not build those platforms or run the game or GUI.

| Image | SHA-256 |
|---|---|
| First DLL | `68df98cdf7e2936abd6f78b9cb0f4c34a6a0ae3dcb10dc00e51c1050bbe85d95` |
| Repeat DLL | `24f2bfdcff6dae826b48ecbd90216046fe148c910b7d0592a41ab5bc736a6539` |
| Both raw .text sections | `84412a9292956d4f35c575479187a5360a4a786ae25a4460c756cac7241f9c0b` |

## Engine client and Qt resources after `4598c4c87`

Both focused links have 46,783 differing bytes against retail, down from 141,262. The unchanged [matcher](../win/winmatch.py) found 432 of 445 functions and 86,388 of 95,320 bytes. Strict matches rose from 65 to 67. The DLL still differs from retail. The complete ledgers are unchanged.

| Trial | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Prior link | 141,262 | 71,975 | 46,518 | 716 | 6,945 |
| Zero defaults for video modes alone | 157,481 | 87,727 | 46,989 | 719 | 6,555 |
| Engine client and shader, before changing moc flags | 107,710 | 77,514 | 11,991 | 681 | 6,889 |
| Omit /Zc:inline for all four moc objects | 117,736 | 87,983 | 12,091 | 681 | 6,346 |
| Omit it for the engine client moc object alone | 54,300 | 26,307 | 11,982 | 678 | 4,698 |
| Omit it for the network moc object alone | 46,974 | 19,060 | 12,040 | 678 | 4,561 |
| Network setting and inline JSON swap, both links | 46,783 | 18,869 | 12,040 | 678 | 4,561 |

The table counts raw differing bytes. In the last row, the Win32 vector setter also uses the existing brace syntax with the new three-float constructor. The rebuilt .text virtual size is `0x1b8ea`, 48 bytes short of retail. Of the remaining code differences, 10,163 fall between the new start of .text$x at RVA `0x19cf0` and the end of raw code. The renderer region from `0x1aa0` up to `0x3140` accounts for another 4,264. The framebuffer checks and cleanup code are unchanged.

### What matched

* The four integer defaults let MSVC inline the QVector constructor into listVideoModes and emit four zero stores in defaultConstruct. The engine client constructor now begins at `0xb7b0`. The 1,124-byte listVideoModes at `0x11750` is a strict match, with 10 raw byte differences.
* Explicit QJsonValue arguments put the campaign keys and values in retail's construction and destruction order. Declaring the image check before reading the chapters restored the register use. The 2,423-byte listCampaignEntries at `0xf330` is a strict match, with 30 raw byte differences. Passing both JSON proxies by value to an inline swap helper also matched the 245-byte function at `0xb600` by masked search.
* The three-float constructor for the console variable getter and setter, the early return on a missing theme and the six local server handles all produced masked matches. Retail calls the favorites slot at `0x141e0`, one method before the survey label at `0x14210`. The survey still supplies the strict totals.
* Keeping inline definitions in the network moc object moved the folded single return instruction from `0x7160` to `0x16310`. Ten symbols share it. This leaves the key-code functions and the engine client in place. Both the [builder](../win9/blackmesaui.py) and [probe](../win9/probe_blackmesaui.py) use the same source-specific flags. The instance and renderer constructors still match by masked search at `0x37d0` and `0x38a0`.

### Read-only data

The Win32 fragment shader guards the precision declaration with GL_ES and names the flipped coordinate, minimum divisor and scale. It keeps the original sampling and color arithmetic. Qt rcc generated the resource from the project shaders. The shader text and resource timestamps still differ from retail.

The 160 bytes of resource names at `0x1ebf0` now match retail. The .rdata virtual size is `0x1020e` in both files. The 2,124-byte import address table at `0x1d000` now matches byte for byte. So do the ranges `[0x1f000, 0x23000)` in the Qt data and `[0x28000, 0x2d000)` in the import names. Against the prior link, differences at the four bytes of each retail HIGHLOW relocation fell from 4,371 to 4,095. Differences elsewhere in .rdata fell from 42,147 to 7,945, counting the prior link's missing 512 raw bytes.

### Verification and scoped reproduction

Use the [reproduction commands](#reproduction) below with a new private null-graphics prefix. After prepare, copy the twelve objects and seven import libraries from the prior Release directory. Compile steps `1 2 4 5 6 7 10` individually in the shared slot, then relink and run winmatch twice. These steps cover all five UI sources that include IProxyUIEngineClient.h, the Qt resource and the network moc source. The other five objects and all seven libraries were reused.

Both links kept all 521 slots and 470 Qt hints, resolved 511 depot imports and exported CreateInterface at `0x1710`. Their raw .text, .data and .reloc bytes agree. Four .rdata bytes differ between links. All 419 previous matches survive, including all 65 strict ones. MSVC renamed the theme lambda, which previously lacked a matched operator. To pair the three affected names, compare the decorated signatures with only the lambda token removed and require the same matched retail address and size. The 48-byte slot implementation and the 146-byte connect overload uniquely identify the new type. Applying that substitution also preserves the 42-byte overload. Both links also retain the 411 matches at `4b5c803e9`, the 403 at `e8302789f` and the 405 in the original control. I checked the 17 folded aliases by map address and original size.

All 50 Python tests passed. Both GLSL stages passed glslangValidator individually. MSVC compiled a separate check of the two structs' sizes and field offsets and the client-side vector initialization. Preprocessed tokens and ordered include names matched `4598c4c87` for both C++ files under Win64, Darwin, 32-bit Scout and Win32 ARM defines. I did not build those targets or run the GUI or game.

| Image | SHA-256 |
|---|---|
| First DLL | `54d1b61e9ea83391ac68f8af45cb00ce2c6fa39e3448c4a3b4828f78d0ee608b` |
| Repeat DLL | `215aad97e33db12eab0f0a781483679886a055e7749fd2ed36ad24c1079cd323` |
| Both raw .text sections | `aa4938677ce0e2aff256b38af981245157e9681a9b5001de34940791d6938975` |

## Renderer and instance setup after `4b5c803e9`

The two scoped Win32 links each have 65 strict matches. The four new ones are the BlackMesaUIInstance destructor, listWorkshopItems, listWorkshopMaps and ScaleToRequestedSize. With the original survey, winmatch finds 419 of 446 functions and 81,493 of 95,416 bytes. The DLL still differs from retail. This comparison leaves the full ledgers unchanged.

| Link | Whole file | .text | .rdata | .data | .reloc | Code virtual size |
|---|---:|---:|---:|---:|---:|---:|
| Prior clean link | 148,673 | 79,551 | 46,420 | 722 | 8,636 | 0x1b86a |
| SVG helper and image returns alone | 172,741 | 103,049 | 46,965 | 721 | 7,718 | 0x1b8da |
| Renderer, instance, images and lists before the modifier switch | 151,682 | 82,360 | 46,543 | 714 | 6,874 | 0x1b98a |
| Modifier switch | 141,462 | 72,145 | 46,550 | 717 | 6,940 | 0x1b9aa |
| First and repeat links | 141,262 | 71,975 | 46,518 | 716 | 6,945 | 0x1b96a |

The table counts differing bytes against retail. The last column gives the virtual size of .text. Retail code occupies `0x1b91a` bytes. The prior rebuild fell short by 176 bytes. The new one runs 80 bytes long. Read-only data still has more differences than the prior link.

### What moved

The old link placed render at RVA `0x2aa0`, 80 bytes early. It occupied 1,566 bytes against retail's 1,610. The next 16-byte boundary put requestCleanup and both constructors 128 bytes early. The new link places render at `0x2af0`. Its 1,616 bytes end at `0x3140`, where both DLLs start requestCleanup. The Win32 renderer now allocates the texture, renderbuffer and framebuffer in that order. It checks all three names, logs a failed bind and deletes all three on failure. It retains the import checks, context lookup retry and texture lock release. The event handler now matches retail at `0x29c0` by masked search. The renderer still shares the EGL string formatter where retail emits it three times.

The instance constructor now starts at `0x37d0` and the renderer constructor at `0x38a0` in both files. The first calls QObject and QString and sets the secondary vtable. The second calls QObject, QWaitCondition and QMutex twice. The survey's 0.549 label at `0x38a0` still counts against the instance constructor. I kept the survey unchanged. Defaulting the interface destructor removed a redundant vtable store. Using the renderer member for each setter brought constructInstance to 1,392 bytes with the same operations as retail. Some registers differ.

A second displacement started at `0x80b0`. Accumulating the Qt keyboard modifier before returning it matches the retail switch and places translateSourceEngineKeyCode at `0x8100`. The engine client still emits an out-of-line video mode vector constructor near `0xb7b0` where retail initializes the vector inside listVideoModes. The campaign image check now has a shared helper. The campaign list still differs. Both workshop loops iterate the directory result directly. The map filter now accepts mixed-case DM and TDM prefixes on Win32 x86, as indicated by the zero case-sensitivity arguments at retail RVAs `0x12728` and `0x1275c`.

The SVG helper matches by masked search at retail RVA `0x153f0`. The new requestImage has the same operations as retail, with different stack offsets for a temporary QString in the VTF check. The unnamed helpers and the constructor diagnostics do not add to the strict count.

### Scoped verification

Both links retain all 521 slots and 470 Qt hints, export CreateInterface at `0x1710` and resolve all 511 depot imports. The two links agree byte for byte in .text, .data and .reloc. Four .rdata bytes differ between them. All 50 tests passed. I compared preprocessed tokens and ordered include names for the six edited source and header files against `4b5c803e9` under Win64, Darwin, 32-bit Scout and Win32 ARM defines. All 24 checks agreed. I did not build those targets or run the game or GUI.

| Image | SHA-256 |
|---|---|
| first.dll | `b9374b6da07ab3e025ced16498b4697d33f332626025ea8a9d9b5ef40eb3c43d` |
| repeat.dll | `c5d6e2b81bdaa1d8e211cb1ce062e828bc28227f79780d2148458421d587a049` |
| Both raw .text sections | `972e6943affa794c195111b4d7bae212cf2af1ad37f259b5523078af48943961` |

For a scoped repeat, use the preparation and relink commands in [Reproduction](#reproduction). After prepare, copy the twelve objects and the seven Qt and EGL import libraries from the prior clean Release directory into the new private Release directory. Recompile steps `0 1 2 3 4 5 6 9` individually in the shared slot. These steps include every consumer of IProxyExternalUI.h. Reuse the four unaffected generated objects and seven libraries. Run relink and winmatch twice as below.

The original 17 folded aliases still resolve to matched functions of their original sizes. All 411 prior hits survive. MSVC renamed three lambda types and 31 functions that use them. The historical verification snippet below assumes identical names. For this revision, use the following check with the prior clean JSON as `PRIOR`, the older control JSON as `C` and the new output directory as `D`. It pairs renamed operators by their unique combination of matched retail address and size, then checks both fields on every renamed function.

```bash
"$slot" python3 -B - "$D" "$PRIOR" "$C" <<'PY'
import json, re, sys
from pathlib import Path

d, prior, control = map(Path, sys.argv[1:])

def hits(path):
    return {f["name"]: f for f in json.loads(path.read_text())["functions"] if f["found"]}

old, base = hits(prior), hits(control)
folded = base.keys() - old.keys()
assert (len(old), len(base), len(folded)) == (411, 405, 17)
for link in ("first", "repeat"):
    new = hits(d / (link + ".json"))
    by_va = {f["va"]: f for f in new.values()}
    symbols = {m[1]: int(m[2], 16) for m in re.finditer(
        r" 0001:\w+ +([^ ]+) +(\w+) f ", (d / (link + ".map")).read_text())}
    for k in folded:
        f = by_va[symbols[k]]
        assert f["size"] == base[k]["size"]
        if base[k]["status"] == "exact":
            assert f["status"] == "exact"

    types = {}
    for k in old.keys() - new.keys():
        if k.startswith("<lambda_") and k.endswith("::operator()"):
            same = [name for name, f in new.items() if name.startswith("<lambda_")
                    and name.endswith("::operator()") and f["size"] == old[k]["size"]
                    and f["found_at"] == old[k]["found_at"]]
            assert len(same) == 1
            types[k.split(">")[0]] = same[0].split(">")[0]
    assert len(types) == len(set(types.values())) == 3
    renamed = strict = 0
    for k, f in old.items():
        name = k
        for before, after in types.items():
            name = name.replace(before, after)
        g = new[name]
        if name != k:
            assert (g["found_at"], g["size"]) == (f["found_at"], f["size"])
            renamed += 1
        if f["status"] == "exact":
            assert g["status"] == "exact"
            strict += 1
    assert (renamed, strict) == (31, 61)
    print(link, len(new), len(folded), renamed, strict)
PY
```

## Previous results at `4b5c803e9`

The rebuilt DLL matches all 521 import slots and all 470 Qt lookup hints in depot 362894. It has 61 strict function matches, up from 56 at `e8302789f`. The files still differ. These results cover BlackMesaUI alone and leave the full ledgers unchanged.

## Qt imports and code generation

| Link | Whole file | .text | .rdata | .data | .reloc | Moved imports |
|---|---:|---:|---:|---:|---:|---:|
| Prior clean link at `e8302789f` | 162,285 | 92,605 | 46,919 | 774 | 9,647 | 225 |
| Full Qt import libraries | 162,552 | 92,869 | 46,904 | 774 | 9,644 | 225 |
| Header order and inline EGL logging | 173,475 | 104,949 | 47,103 | 723 | 9,404 | 0 |
| Shared EGL logging helper | 149,633 | 80,529 | 46,408 | 722 | 8,726 | 0 |
| Original renderer setup in constructInstance | 149,639 | 80,525 | 46,423 | 722 | 8,704 | 0 |
| Clean build with file and preview changes | 148,673 | 79,551 | 46,420 | 722 | 8,636 | 0 |
| Repeat link | 148,671 | 79,551 | 46,418 | 722 | 8,636 | 0 |

Counts are differing bytes, except the final column. The [builder](../win9/blackmesaui.py) gives LIB the complete named exports of the six depot Qt DLLs. It marks data exports by section and keeps the six x86 ANGLE stdcall imports by ordinal. LIB assigns each hint from the sorted export names. The old lists omitted unused names and changed every Qt hint. Qt5Gui alone has 8,777 named exports. The ten kernel32 hints still differ.

The import address table starts at RVA `0x1d000` and spans 2,124 bytes in both files. All slots identify the same DLL and symbol or ordinal. The table still differs in 960 bytes because the RVAs of the hint/name records changed. The [probe](../win9/probe_blackmesaui.py) checks slots, Qt hints, CreateInterface at RVA `0x1710` and all 511 non-kernel32 imports against the depot. The raw comparison still counts every byte.

The object order stayed the same. Comparing `llvm-nm -p -u` output with the imports showed runs of symbols from the same Qt headers. For example, the renderer declared QQuickWindow before QQuickRenderControl. Reversing those declarations puts initialize, invalidate, render and sync before setRenderTarget. The Win32 x86 include blocks now establish the Qt declarations before project headers pull them in indirectly. The renderer formats the EGL error number with QString, which leaves the first use of the QDebug integer overload in the instance object. Sharing the vendor, version and extension logging code keeps the three messages and avoids three copies of the formatter. The handle checks, allocation checks for both GL names, EGL import and bind checks, and cleanup paths are unchanged.

The [matcher](../win/winmatch.py) found 411 of 445 functions and 74,946 of 95,178 bytes. The five new strict matches are onKeyTyped, BlackMesaEngineSingletonTypeProvider, the engine client constructor, readAllText and workshopPreviewSource. The constructor uses Qt 5.9's three-argument functor overload, which passes the sender as context and selects DirectConnection. File loading still reads the same number of bytes and detects the encoding with UTF-8 as fallback. Workshop previews still use the first matching file and return an empty string when there are no matches.

All 403 previous matches remain by name, including the 56 strict matches. The older control retains 388 names and all 17 folded aliases by address and size. The clean and repeat links agree byte for byte in .text, .data and .reloc. Code virtual size is `0x1b86a` against retail's `0x1b91a`. The retail certificate table accounts for 10,344 bytes.

The renderer and instance setup, campaign and workshop lists, and image loading still differ. One survey name appears misplaced. Retail RVA `0x38a0`, labeled as the instance constructor, calls the QWaitCondition and QMutex constructors like the renderer constructor. The instance constructor at `0x37d0` initializes the secondary vtable and QString. I left the survey and matcher unchanged.

## Verification

All 50 tests passed. The clean build log contains 12 single-source compilations, seven librarian invocations and two links. The only warnings were the SDK's C4005 redefinitions of `__useHeader` and `__on_failure`. For each of the four edited C++ files, I compared preprocessed tokens against `e8302789f` under Win64, Darwin, 32-bit Scout and Win32 ARM defines. I kept include names in order as markers and omitted the system header contents. All 16 comparisons agreed. I did not build those platforms or run the game or GUI. Runtime behavior still needs verification.

| Link | SHA-256 |
|---|---|
| Clean DLL | `e5bcc15e2d2b1b0a289880e0f857e28d54b6c850355c83a29d49d72aebed4054` |
| Repeat DLL | `59a97b7584e4f4bd9a865a34e8cdd149d6af607032ee85ea3dde853d9503e96f` |
| Both raw .text sections | `78fd557eaebf3d9d0f1d4e3896c1579d7c79eaa64b4a1fb4686d185fcf957c68` |

## Reproduction

Use VS2013 Update 5, SDK 7.1A, the null-graphics Wine template, Qt 5.9.9 headers and moc sources, Qt 5 rcc, LLVM and the local survey map. Run in Bash from the repository root. The [probe](../win9/probe_blackmesaui.py) snapshots sources during prepare. Run each compiler, librarian and linker invocation in its own slot. The relink step reuses the seven libraries. It exits 1 while the raw DLL differs, so check the diagnostics and depot resolution before accepting either result.

```bash
slot=/tmp/bms-build-slot.4TT41yoz/run-win
B=devtools/bytematch/bms
D=$(mktemp -d /tmp/bms-qt.XXXXXXXX)
P="$B/win9/probe_blackmesaui.py"
for step in prepare {0..11} libEGL Qt5Quick Qt5Svg Qt5Gui Qt5Qml Qt5Network Qt5Core; do
  "$slot" env TMPDIR="$D" python3 -B -u "$P" "$D" "$step" || exit 1
done
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286/bin/BlackMesaUI.dll
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/BlackMesaUI.win.map.w2e
O="$D/src/blackmesaui/Release/BlackMesaUI"
for name in first repeat; do
  "$slot" env TMPDIR="$D" python3 -B -u "$P" "$D" relink >"$D/$name.log" 2>&1
  status=$?
  "$slot" cat "$D/$name.log"
  test "$status" = 1 && "$slot" grep -q 'resolves 511 depot imports' "$D/$name.log" || exit 1
  for ext in dll map pdb; do
    "$slot" cp "$O.$ext" "$D/$name.$ext" || exit 1
  done
  "$slot" python3 -B "$B/win/winmatch.py" "$R" "$D/$name.dll" --map "$M" --json "$D/$name.json" || exit 1
done
for suite in win win9; do
  "$slot" python3 -B -m unittest discover -s "$B/$suite" -p 'test_*.py' || exit 1
done
```

To check prior matches and folded aliases, set `A` to the saved results with `base.json` for the control and `final.json` for the link at `e8302789f`. This check uses the new map and PDB function sizes for aliases. It does not change the matcher's totals.

```bash
"$slot" env PYTHONPATH="$B/win9:$B/win" python3 -B - "$D" "$A" <<'PY'
import json, re, sys
from pathlib import Path
import raw_pe

d, a = map(Path, sys.argv[1:])
def functions(path):
    return [f for f in json.loads(path.read_text())["functions"] if f["found"]]

for name in ("first", "repeat"):
    sections = raw_pe.describe((d / (name + ".dll")).read_bytes())[1]
    if name == "first":
        first = sections
    assert all(first[k] == sections[k] for k in (".text", ".data", ".reloc"))
    matches = functions(d / (name + ".json"))
    by_name = {f["name"]: f for f in matches}
    by_va = {f["va"]: f for f in matches}
    symbols = {m[1]: int(m[2], 16) for m in re.finditer(
        r" 0001:\w+ +([^ ]+) +(\w+) f ", (d / (name + ".map")).read_text())}
    for source, count, folded, strict in (("base", 405, 17, 50), ("final", 403, 0, 56)):
        prior = functions(a / (source + ".json"))
        aliases = exact = 0
        for f in prior:
            matched = by_name.get(f["name"])
            if matched is None:
                matched = by_va[symbols[f["name"]]]
                assert f["size"] == matched["size"]
                aliases += 1
            if f["status"] == "exact":
                assert matched["status"] == "exact"
                exact += 1
        assert (len(prior), aliases, exact) == (count, folded, strict)
        print(name, source, len(prior), aliases, exact)
PY
```

## Earlier measurements at `e8302789f`

A clean build reduced raw code differences by 16,245 bytes against the control at `4649fa491`. The DLL still differs from depot 362894. This comparison covers one DLL and leaves the complete ledgers unchanged.

| Link | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Serial control | 182,916 | 108,850 | 51,585 | 1,076 | 10,488 |
| Object order only | 182,889 | 108,293 | 52,272 | 797 | 10,520 |
| Object and Qt library order | 182,855 | 108,258 | 52,273 | 797 | 10,520 |
| Both orders and identical COMDAT folding | 185,612 | 105,922 | 51,936 | unrecorded | unrecorded |
| Final incremental and clean links | 162,285 | 92,605 | 46,919 | 774 | 9,647 |

The first four rows use the same 12 objects. The control reproduced the ledger's code and read-only differences. Its PDB ID and build time differ from the earlier run. The two final links agree byte for byte with each other in code, writable data and relocations.

### What changed

The [builder](../win9/blackmesaui.py) follows the order of the project functions in the survey map, then links the resource object and four moc objects. Qt resource registration and cleanup both use format 2. Folding the duplicate standard library destructors placed CreateInterface at RVA `0x1710`. The Qt and ANGLE import libraries precede the CRT, which brings in kernel32. The DLL order matches retail. Retail and the rebuild import the same 521 DLL and symbol pairs, including six EGL ordinals. Of those, 225 occupy different slots, split between Qt5Core (134), Qt5Gui (69) and Qt5Quick (22). All 511 non-kernel32 imports resolved against the depot.

The Win32 source sends Qt diagnostics to the debugger and uses Latin-1 for the debug and stdout copies. It selects Qt's AlwaysActivateWindow policy when creating the application. The renderer keeps the D3D handle separate from the GL texture name, caches the context's EGL display and configuration, sets the texture filters and releases the bound image before destroying the surface. It retains the failed-import and bind checks. An earlier 86,700-byte trial assumed the framebuffer name was valid after allocation. I kept checks for both GL names and cleanup on failure. Disabling /Gw and /Zc:inline on the renderer in another trial increased the code differences from 92,731 to 93,266.

The [matcher](../win/winmatch.py) found 72,802 of 95,380 rebuilt function bytes, up from 69,433 of 93,623. Strict matches increased from 50 to 56. The count of separately reported functions fell from 405/457 to 403/441. Of the original 405 matches, 388 still match by name. For the other 17 I looked up each decorated symbol in the new link map and verified that the PDB reports a matching function of the original size at the same address. The previous one-byte strict QHash deleteNode2 match shares RVA `0x3e50` with updateSimpleProperties. The other 49 strict names remain. The new strict matches include the message handler, renderer cleanup, network reply constructor, bytesAvailable, createRequest and requestPixmap.

The external framebuffer setup, rendering, instance construction, image loading and several engine client methods still differ. Retail's code virtual size is `0x1b91a`. The rebuild's is `0x1b90a`. The generated resource data, import locations, build metadata and retail's 10,344-byte certificate table also affect the raw comparison.

### SHA-256

| Image | Whole file | Raw .text |
|---|---|---|
| Retail | `7e93bbb91ca63c10963e441fe41d2b8ec9afbbd9ff9b6d37c6b318867c839317` | `fda9f0dbf8b493addf3f4fd1a56ec695d9d38f9b3dae88317ba3ede58df036c8` |
| Control | `4bb6f6e0736d8f6ffef8526cd752f6876eec89d91c79a80fc48f3c2d7854fb2d` | `c32535b9f85653108d2ca920dbc4f3d11e640112f6bb3a0ac2a095a174c90f45` |
| Incremental | `27908a73622f9300b9de0368b3cf161bc4f4fbbf7828d36ecdd80dd68a9e469b` | `170df995d8785a419a89b146a98088ee2325fef856887c2c6edd6c3f5b949750` |
| Clean | `51002b3fe8638eaa4af688931f26f2277d7989b4abd1cf1e985b1248eec5401e` | `170df995d8785a419a89b146a98088ee2325fef856887c2c6edd6c3f5b949750` |

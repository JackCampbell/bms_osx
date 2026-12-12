# Linux raw hashes for Black Mesa 26713286

## Scout server libraries at `d5be50514`

The [three incremental links](linux-scout-server.tsv) match retail at every offset outside the GNU build ID and the debug-link CRC. None matches the whole-file SHA-256. The [ordering run](linux-scout-ordering.tsv) and the [partial run](linux-scout-partial.tsv) supply the previous counts. The full ledgers remain unchanged.

| File in bin | Previous differing bytes | Current differing bytes | Build ID | Debug CRC | Named functions matched | Local virtual slots matched |
|---|---:|---:|---:|---:|---:|---:|
| datacache_srv.so | 25 | 24 | 20 | 4 | 725/725 | 450/450 |
| materialsystem_srv.so | 32 | 24 | 20 | 4 | 4,404/4,404 | 4,058/4,058 |
| replay_srv.so | 30 | 23 | 19 | 4 | 1,282/1,282 | 1,538/1,538 |

One replay build ID byte happens to match. The three files have zero differing code bytes, and their code hashes agree with the earlier retail measurements.

### Datacache

GCC 4.8.4 shares a counter between scalar replacements and split functions. Moving `NotifyFileUnloaded` after `IsDataLoaded` produced `.part.113` and displaced both the original function and the split body. Instead, `IsDataLoaded` now calls two inline queries on `studiodata_t` for the mesh and collision flags. The function splitting dump shows `IsStudioMeshLoaded.isra.19` and `IsVCollideLoaded.isra.20` before GCC splits `NotifyFileUnloaded`. Its 173-byte body at `0x2bc00` now has the retail suffix `.part.114`. The extra named match accounts for the increase from 724 to 725.

### Material system

GCC gave each pair of calls to the base job destructor the same inlining cost. Inlining the command-line option check early put the deleting destructors in retail order but changed which of two loops in `ReloadFilesInList` inlined `NextInorder`. The call left out of line moved from offset `0x82` to `0x17f`. The function grew from 547 to 615 bytes.

Inlining the cubemap key calculation early preserved the loops. Using `clamp` directly left two different code bytes in `LookupParallaxCubemapVolume`. GCC exchanged the operands of the index bounds comparison and emitted `jge` instead of `jle`. The signed integer coordinate helper keeps the original comparison. GCC considers six calls to it across lookup and update. The inlining dump now shows release before acquire for both destructor pairs. The deleting destructors start at `0x39b20` and `0x39b90`, with thunks at `0x39b80` and `0x39bf0`. Instantiating `Release` for IRefCounted, CFunctor and IMatRenderContextInternal in that order preserves all three previous addresses. Naming the index validity result keeps `CSWTCH.2034`.

### Replay

The local publisher now declares its destructor in the class. GCC inlines the local `SimulateDelay` call before ranking the queue cleanup calls. The FTP and local non-deleting destructors now start at `0x30e10` and `0x30e80`. The deleting pair, the selection branch in `SV_PublishFile` and the two ten-byte job thunks still match. GCC warns that `SimulateDelay` might not be inlinable because the definition has `always_inline` without the C++ `inline` specifier. The separate FTP translation unit still needs its external definition. Forcing early inlining of `GetJobForPhase` or `PrintErrors` instead changed code in `Think`.

### Verification

I started at `9f1f093b2` and used private copies of the ordering run's datacache and material server objects and material precompiled header, plus the replay server objects from the focused run. I used the existing focus archives read-only, including static curl 7.39.0. I rebuilt only `mdlcache.cpp`, `cmaterialsystem.cpp` and `sv_filepublish.cpp` with the Scout 0.20221019.0 amd64 SDK and i386 assembler. I kept the Linux32 server makefile flags, including `-DBMS_SCOUT_MDL_TIERS` for the model cache. For compiler evidence I added `-fdump-tree-fnsplit` to the model cache compile and `-fdump-ipa-inline` to the material and replay compiles, with details enabled for replay. I linked, generated debug companions and stripped with `strip -S` in Scout i386. The installed files are in `obj_bms/server/game/bin` in the measurement checkout.

For each pair I ran `raw_hashes.compare`, `verify_ledger.check_pair` and `shasum -a 256`. All three companions passed `debug_links.check`. The named checks reported no wrong targets, undecided target fields or wrong literals. All local virtual slot addresses and unwind sizes agreed. All 16 Linux unit tests passed. A Clang preprocessing check against the starting commit expanded local inline files and retained other include names. Tokens matched on Win32, macOS, Linux x86-64, the Scout client and Linux i386 with GCC 13 macros. I did not build other platforms or run the game.

To recheck one installed pair, set `G` and `R` to the built and retail game roots. Set `P` to `datacache`, `materialsystem` or `replay`. Use the corresponding server objects and leave the debug companion beside the installed library. Set `slot` to the shared build slot launcher and run each check separately.

```bash
L=devtools/bytematch/bms/linux
"$slot" python3 "$L/fnmatch_named.py" "$R/bin/${P}_srv.so" "$P/obj_focus_srv"
"$slot" python3 "$L/vtable_order.py" "$G/bin/${P}_srv.so" "$R/bin/${P}_srv.so"
"$slot" env PYTHONPATH="$L" python3 - "$G" "$R" "$P" "$L/../reports/linux-scout-server.tsv" <<'PY'
import csv, sys
from pathlib import Path
import debug_links, raw_hashes, verify_ledger

game, retail, project, ledger = sys.argv[1:]
name = f"bin/{project}_srv.so"
with open(ledger) as stream:
    row = next(r for r in csv.DictReader(stream, delimiter="\t") if r["file"] == name)
built, reference = Path(game, name), Path(retail, name)
assert list(map(str, raw_hashes.compare(built, reference))) == list(row.values())[1:8]
assert verify_ledger.check_pair(row, built, reference) == list(row.values())[8:10]
assert debug_links.check(built)[0] == "verified"
PY
```

## Scout datacache and material order at `aa3a9158c`

All four [incremental links](linux-scout-ordering.tsv) match their retail `.text` sections. Each build differs in all 20 bytes of the GNU build ID and all four bytes of the debug-link checksum. Neither client has any other difference. No whole-file SHA-256 matches. The full ledgers are unchanged.

| File in bin | Previous code differences | Current code differences | Previous whole-file differences | Current whole-file differences |
|---|---:|---:|---:|---:|
| datacache.so | 7,796 | 0 | 7,969 | 24 |
| datacache_srv.so | 7,796 | 0 | 7,996 | 25 |
| materialsystem.so | 0 | 0 | 24 | 24 |
| materialsystem_srv.so | 0 | 0 | 57 | 32 |

The previous measurements come from the [datacache](linux-scout-datacache.tsv) and [material](linux-scout-focus.tsv) links.

### Datacache

GCC 4.8.4's early inlining dump showed that GCC processed the short swap before the float swap. The call graph traced the VVD tangent writes to `LowLevelByteSwap<float>` and the MDL visitor and VTX reads to `LowLevelByteSwap<short>`. Moving `GetIntegerFromField` below VVD reversed that template order but moved the field reader from `0x75e0` to `0x8a30`. Explicitly instantiating the low-level float swap emitted an extra 46-byte function and shortened `ByteswapMDLFile` by 16 bytes.

The Scout build now defines `ByteswapVVD` before `GetIntegerFromField`. The early inlining dump lists the int, float and short swaps in that order. Both links put VVD at `0xcf50`, `ProcessMDLFields` at `0xd490` and VTX at `0xe3e0`. The jump table, unwind sections and five local jump labels match retail. The three calls outside that range now have the retail displacements.

The one remaining server string byte at `.strtab+0x3ed1` belongs to `CMDLCache::NotifyFileUnloaded` in `mdlcache.cpp`. GCC's function splitting dump names it `.part.112` and retail names it `.part.114`. Moving `FreeVirtualModel` before the notification, moving the notification past `FindMDL` and sharing the handle validation with `IsDataLoaded` each kept `.part.112`.

### Material server

The IPA dump gave the render context, functor and IRefCounted calls to `DoRelease` the same inlining score of `-1070160`. Explicitly instantiating the render context and functor methods before including the job header changed the order in which GCC inlined the calls. The link map still selects both affected COMDAT sections from `cmaterialsystem.o`. It now places the render context's 104-byte `Release` at `0x398e0` and the IRefCounted version at `0x39d70`. This fixed 20 virtual table bytes and four symbol bytes. Naming the shader API pointer before the depth switch let GCC generate `CSWTCH.2034` and recovered the last string byte.

Four of 4,058 local virtual method slots still differ, each by one byte. Four symbol values differ by one byte each. The deleting destructors of `CThreadAcquire` and `CThreadRelease` start at `0x39b20` and `0x39b90`, respectively. Retail reverses them and their seven-byte thunks at `0x39b80` and `0x39bf0`. The 24 object files contain only one definition of each deleting destructor. The two sections already have this order in `cmaterialsystem.o` before linking. Giving the release class default ELF visibility kept that order. An explicit acquire destructor reversed the deleting pair but also reversed the previously correct non-deleting pair. Neither trial is in the build.

The two 90-byte deleting destructors call the same four addresses in order, `0x1a86b`, `0x13930`, `0x13770` and `0x1ab30`. They compute the same GOT base, since `0x39b2a + 0x1444ca` and `0x39b9a + 0x14445a` both equal `0x17dff4`. The other instructions agree after resolving relative calls. The seven-byte thunks match by name. The raw comparison still counts all eight pointer and symbol differences.

### Verification

I rebuilt `cmaterialsystem.cpp` and `studiobyteswap.cpp` for both variants and `mdlcache.cpp` for the client. I used Scout 0.20221019.0 amd64 with the i386 assembler, private copies of the remaining objects and precompiled headers, and read-only focus archives. I linked, generated companions and stripped in Scout i386. The outputs are under `obj_bms/orders/game/bin` in the measurement checkout.

All 724 datacache and 4,404 material server named functions passed `fnmatch_named.py` with no target or literal failures. I checked the installed files with `raw_hashes.compare`, `verify_ledger.check_pair` and `shasum -a 256`. All four companions passed the build ID and CRC checks in `debug_links.check`. All 16 Linux tests passed. Clang preprocessing against `d73e9eba3` expanded local inline files and kept other includes as names. The Win32, macOS and Linux x86-64 tokens matched for both sources, as did the Scout client tokens for the material system. I did not build other platforms or run the game.

## Scout code generation at `06d1284e8`

None of the source trials improved the match. A fresh Scout GCC 4.8.4 compile of `shaderapidx8.cpp` with tree and register allocation dumps reproduced the previous object byte for byte. I relinked the unchanged objects in private directories. The [shader](linux-scout-pixels.tsv), both [StudioRender libraries](linux-scout-validation.tsv) and all three debug companions match the previous files byte for byte. The full ledgers are unchanged.

### Sampler loop in DeleteTexture

In the optimized tree, GCC uses SSA name 1 for the address increment and 73 for the unit index. The register allocation dump assigns pseudo-register 59 to the address and 93 to the index. With both loops in the caller, the index gets SSA name 1 and pseudo-register 59. The address gets pseudo-register 60. This reverses the swap, but the method moves.

Splitting the pixel and vertex loops into separate helpers kept the three wrong operands. Even with the pixel helper marked `always_inline`, GCC processed the vertex helper after `Release`, emitted an extra vertex helper and placed `DeleteTexture` at the projected address `0x45f60`. Moving the timer read into the outer loop's initializer and update gave SSA name 1 to the start time. GCC removed the swap entirely and shortened the method to 834 bytes. Passing a local copy of the spin count to the backoff helper left the wrong swap and grew the method to 846 bytes.

### StudioRender warning order

In the server block ordering dump the normal warning has an estimated frequency of 1,775 out of 2,500. Expanding the invalid-vector predicate exposed GCC's 71% call heuristic in the profile dump. At that stage GCC sees a call to `_SSE_RSqrtInline` on the path that normalizes the vector. Moving the lock and warning into a file-local inline function left calls on both paths and split the estimate evenly. GCC moved the wide vertex index loop and lock reentry past the tangent math. It emitted the second lock and tangent warning before the normal warning in both objects.

The following call offsets are relative to `R_StudioBuildMeshGroup`. The client and server agreed on each offset.

| Call | Retail | Warning helper trial |
|---|---:|---:|
| First model-name comparison | `0x12fe` | `0x12fe` |
| Tangent calculation | `0x155f` | `0x156f` |
| Second model-name comparison | `0x1b98` | `0x1ba8` |
| Normal warning | `0x1d7c` | `0x1d8c` |

The mesh builder grew from 8,452 to 8,468 bytes in both objects. At server address `0x889ac`, retail reloads one component and copies two registers before accumulating vertex normals. The trial reloads all three components. Inlining the reciprocal square root only at the face normal calculation gave the same size and call offsets in the server object.

### Verification

The shader kept 2,974 exact ranges, 1,613 virtual addresses, 1,612 exact virtual bodies and all 243 exception spans. The only differing code bytes remain at `0x46daa`, `0x46dac` and `0x46dae`. Both StudioRender libraries kept 1,838 exact ranges, 264 virtual addresses and bodies, and 132 of 133 exception spans. The two differing code bytes outside the mesh builder are at `0x5154` and `0x5168` in the client and `0x5164` and `0x5178` in the server. The GOT sections match in all three libraries.

The measurement checkout is `/Users/yashsingh/.t3/worktrees/source-engine/t3-8abd89ec-9180d58d86e009c1`. Its `obj_bms/probe` directory retains the Scout commands, trial sources, objects and dumps. The shader trials are `control`, `split`, `start` and `reset`. The StudioRender dumps use `expand`, `warn`, `warnclient` and `normalonly`. The following check compares the current sets with the retained measurements and checks the hashes, metadata, debug companions and all code bytes. Run it from that checkout with Python 3.11 and pyelftools.

```bash
source obj_bms/probe/env
pixels=/Users/yashsingh/.t3/worktrees/source-engine/t3-5bd43b2f-8ac51d1758d0993e/obj_bms/probe
/tmp/bms-build-slot.4TT41yoz/run env PYTHONPATH="$L" python3 "$D/verify.py" \
    "$G" "$pixels/game/bin" "$P/game/bin" "$R"
```

The Linux, win, win9 and macOS installer suites passed 16, 3, 38 and 10 tests. A Git comparison against `06d1284e8` found no changes in the shader or StudioRender source trees. I did not build other platforms or run the game.

## Scout shader API after `28553fd16`

The [focused shader link](linux-scout-pixels.tsv) matches all 1,207 bytes of the integer `ReadPixels` at `0x43af0`. The 1,471-byte rectangle overload at `0x43fc0` still matches. Only three code bytes differ from retail. The build ID differs in 20 bytes and the debug link CRC in four, for 27 file differences. The complete ledgers remain unchanged at 0 of 50 whole files.

| Scout link | Exact ranges of 2,975 | Bytes in exact ranges | Correct addresses of 1,613 | Exact bodies at those addresses |
|---|---:|---:|---:|---:|
| [Readback](linux-scout-readback.tsv) | 2,969 | 737,513 | 1,609 | 1,607 |
| [Locks](linux-scout-locks.tsv) | 2,973 | 737,988 | 1,613 | 1,611 |
| [Pixels](linux-scout-pixels.tsv) | 2,974 | 739,195 | 1,613 | 1,612 |

### How GCC ordered the overloads

Removing the integer success hint restored its instructions. Returning early when the rectangle lookup failed changed GCC 4.8.4's estimated call frequency for `Release` from 0.783 to 0.596 in that overload. In the IPA dump GCC then inlined `GetBackBufferImageInline` into the rectangle overload first, with scores of -2,192 for the rectangle and -2,080 for the integer. GCC emitted the integer method first. Changing only the order of the `Release` inlines had left the methods reversed.

The early return changed 13 bytes at the rectangle filter's height comparison. Checking the width first and reading the source height into a local on equal widths restored those bytes. The first link still differed in 3,058 code bytes because eight matrix methods and their thunks moved. Placing `ScaleXY` before `Translate` and `LoadIdentity` between `Scale` and `Rotate` restored the order of tied `UpdateMatrixTransform` calls. All changes apply only to Scout.

### Remaining differences and rejected trials

In `DeleteTexture` at `0x46d70`, the swap at entry to the sampler loop differs at `0x46daa`, `0x46dac` and `0x46dae`. GCC's register allocator saves the unit index first. Retail saves the address first. Writing both unbind loops directly in the method made all 838 bytes match outside relocations. The unit index then preceded the address in GCC's register allocation dump, but the method moved to `0x45ee0` and displaced earlier matches. Splitting `FindAndRemove` into `Find` and `Remove` reversed the swap but changed 77 bytes outside relocations. Initializing the spin counter after the first lock attempt kept the original three differences.

In the StudioRender server object, skipping the first warning on a repeated model name with an early `continue` kept the same call order and 2,632 differing bytes outside relocations. Marking a new name unlikely shortened `R_StudioBuildMeshGroup` from 8,452 to 8,450 bytes. I discarded both trials.

### Verification

I compiled only `shaderapidx8.cpp` for the retained link. I used Scout 0.20221019.0 amd64 with GCC 4.8.4 and the i386 assembler, private copies of the other 17 objects and the read-only Linux 28 focus archives. Scout i386 linked the library, generated the companion and stripped the library. The measurement directory is `/Users/yashsingh/.t3/worktrees/source-engine/t3-5bd43b2f-8ac51d1758d0993e/obj_bms/probe`. It contains the original commands in `normal` and `shaderapidx9.link` and the outputs in `game/bin`.

The Linux, win, win9 and macOS installer suites passed 16, 3, 36 and 10 tests. Clang preprocessing against `28553fd16` preserved the Win32, macOS and Linux x86-64 tokens after expanding the local shader inline files and retaining the other includes by name. I did not build those platforms or run the game.

Run the following from the measurement checkout with Python 3.11 and pyelftools. It checks both previous sets against the current one, verifies all three debug companions and compares both GOT sections and all 243 exception spans with retail.

```bash
L=devtools/bytematch/bms/linux
A=/Users/yashsingh/.t3/worktrees/source-engine/t3-f7acd91d-271ec18ff7a38128/obj_bms/probe
P=/Users/yashsingh/.t3/worktrees/source-engine/t3-f76a1a88-6aa977f55aecba21/obj_bms/probe
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
PYTHONPATH="$L" python3 - "$L/../reports" "$R" "$A/game" "$P/game" obj_bms/probe/game <<'PY'
import csv
from io import BytesIO
from pathlib import Path
import sys
from elftools.elf.elffile import ELFFile
from elftools.dwarf.callframe import FDE
import debug_links, raw_hashes, verify_ledger, vtable_order

reports, retail, first, previous, current = map(Path, sys.argv[1:])

def image(path):
    with path.open('rb') as f:
        elf = ELFFile(f)
        text = elf.get_section_by_name('.text')
        start, data = text['sh_addr'], text.data()
        frames = vtable_order.Image(elf).frames
        code = {(a, n): data[a-start:a-start+n] for a, n in frames.items()
                if start <= a and a+n <= start+len(data)}
        got = [(s['sh_addr'], s.data()) for s in
               (elf.get_section_by_name('.got'), elf.get_section_by_name('.got.plt'))]
        table = elf.get_section_by_name('.gcc_except_table')
        starts = sorted((f.lsda_pointer-table['sh_addr'], f['initial_location'])
                        for f in elf.get_dwarf_info().EH_CFI_entries()
                        if isinstance(f, FDE) and f.lsda_pointer)
        spans = {addr: table.data()[i:j] for (i, addr), (j, _) in
                 zip(starts, starts[1:]+[(table['sh_size'], 0)])}
        return code, got, spans

def ledger(label):
    with (reports / f'linux-scout-{label}.tsv').open() as f:
        return {r['file']: r for r in csv.DictReader(f, delimiter='\t')}

name = 'bin/shaderapidx9.so'
ref = retail / name
target, got, spans = image(ref)
assert len(target) == 2975 and len(spans) == 243
results = []
for root, label in [(first, 'readback'), (previous, 'locks'), (current, 'pixels')]:
    row = ledger(label)[name]
    path = root / name
    fields = list(row.values())
    assert list(map(str, raw_hashes.compare(path, ref))) == fields[1:8]
    assert verify_ledger.check_pair(row, path, ref) == fields[8:10]
    assert debug_links.check(path)[0] == 'verified'
    a, b = path.read_bytes(), ref.read_bytes()
    offsets = [verify_ledger.metadata_ranges(ELFFile(BytesIO(f))) for f in (a, b)]
    counts = [sum(x != y for x, y in zip(a[i:i+n], b[j:j+n]))
              for (i, j), n in zip(zip(*offsets), (20, 4))]
    assert counts == list(map(int, fields[10:12]))
    code, tables, lsda = image(path)
    assert lsda == spans
    assert tables == got and len(code) == len(target)
    exact = {k for k, v in code.items() if target.get(k) == v}
    rows, _ = vtable_order.compare(path, ref)
    assert len(rows) == 1613 and all(n == m for *_, n, m in rows)
    addresses = {(t, o) for t, o, i, j, n, m in rows if i == j}
    bodies = {(t, o) for t, o, i, j, n, m in rows if code[i, n] == target[j, m]}
    print(label, len(exact), sum(n for i, n in exact), len(rows), len(addresses),
          len(bodies), len(addresses & bodies))
    if label == 'pixels':
        assert len(exact) == 2974 and len(addresses) == 1613 and len(bodies) == 1612
        assert target.keys() - exact == {(0x46d70, 838)}
        diff = [i+j for (i, n), data in code.items()
                for j, (x, y) in enumerate(zip(data, target[i, n])) if x != y]
        assert sorted(diff) == [0x46daa, 0x46dac, 0x46dae]
    results.append((exact, addresses, bodies))
for old in results[:2]:
    assert all(x <= y for x, y in zip(old, results[2]))
PY
```

## Scout shader API at `b1fd838c2`

The [shader link](linux-scout-locks.tsv) now matches 2,973 of 2,975 linked code ranges, covering 737,988 bytes. All 1,613 virtual slots have the retail address and length. Of these, 1,611 also have the retail body. The [previous link](linux-scout-readback.tsv) had 2,969 exact ranges, 1,609 correct addresses and 1,607 bodies at the correct address. Every previous match survived.

| Newly exact range | Address | Bytes |
|---|---:|---:|
| `FlushHardware` | `0x31430` | 92 |
| Its thunk | `0x31490` | 10 |
| `ReleaseInternalShareableTextureLocks` | `0x314a0` | 360 |
| Its thunk | `0x31610` | 13 |

The file differs in 874 bytes, down from 1,411. Of these, 851 are in `.text`, 20 in the build ID and three in the debug link CRC. Both GOT sections, the vtable data, unwind tables and all 243 exception spans match. The full ledgers remain unchanged at 0 of 50 whole files.

### Shader experiments

Moving the release definition ahead of `FlushHardware` left their emitted order unchanged. The first spin always calls `ThreadSleep(0)`. Favoring that branch changed GCC 4.8's estimated inlining cost for the backoff call in the release method. The IPA inline dump now shows `DiscardVertexBuffers` going into `FlushHardware` first. That trial moved eight other symbols. Putting `ClearSelectionNames` after `PopSelectionName` and `MultMatrixLocal` in the earlier multiply position restored all eight. The source changes apply only to Scout.

The integer `ReadPixels` at `0x43af0` differs in 848 of 1,207 bytes. Without the success hint, the instructions matched outside object relocations but the overload moved after the rectangle overload. Returning early on a missing surface in the rectangle overload put the integer version first but changed 13 bytes outside relocations in the rectangle version. The remaining three code differences are the register operands of the swap starting at `0x46da9` in `DeleteTexture`. Referring to the sampler state by reference kept that swap. Advancing a sampler pointer instead shortened the method from 838 to 830 bytes and changed other callers.

### StudioRender experiments

Both [StudioRender links](linux-scout-validation.tsv) reproduced the previous file hashes. Each keeps all 1,838 exact ranges, 264 virtual addresses and bodies, and both GOTs. The server object check still matches 934 of 935 named functions. Only `R_StudioBuildMeshGroup` differs among the ranges.

GCC's block reordering dump puts the first lock's reentry path and the wide vertex index loop between normal accumulation and the tangent data check. Retail emits those blocks after the tangent math. Favoring the tangent data check grouped the tangent calculation with the second lock and produced the 70-byte exception span, but grew the function from 8,452 to 8,476 bytes. The server placed the next function 16 bytes late and differed in 289,377 code bytes. Replacing the tangent skip with a positive conditional kept the original call order.

In another trial I expanded the invalid normal test and marked only the short length comparison unlikely. Both links moved `.jcr` to the retail address `0xf1854` and kept the 8,452-byte function. The first server model-name comparison moved from `0x888ce` to `0x89090`. The exception span shrank from 75 to 69 bytes, one short of retail. Both trials had 3,173 differing code bytes, up from 2,833 client and 2,834 server. I discarded them.

### Verification

I compiled only `shaderapidx8.cpp` and StudioRender context trials with Scout 0.20221019.0 amd64, GCC 4.8.4 and the i386 assembler. I copied the prior focused objects into the measurement checkout, mounted the Linux 28 focus archives read-only and used the Scout i386 link, debug and strip commands. The retained StudioRender links use the original objects. The measurement directory at `/Users/yashsingh/.t3/worktrees/source-engine/t3-f76a1a88-6aa977f55aecba21/obj_bms/probe` contains the shader compile command in `normal`, the three link commands in `*.link`, and the binaries with their debug companions in `game/bin`.

The Linux, win, win9 and macOS installer suites passed 16, 3, 36 and 10 tests. Clang preprocessing preserved the Win32, macOS and Linux x86-64 shader tokens against `fa4497bb3` after expanding the local shader inline files and retaining the other includes by name. I did not build those platforms or run the game.

Run the following from the measurement checkout with Python 3.11 and pyelftools. It checks the focused ledgers against the linked files, compares GOT addresses and contents, and tests set inclusion separately for exact ranges, virtual addresses and virtual bodies.

```bash
L=devtools/bytematch/bms/linux
P=/Users/yashsingh/.t3/worktrees/source-engine/t3-f7acd91d-271ec18ff7a38128/obj_bms/probe
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
PYTHONPATH="$L" python3 - "$L/../reports" "$R" "$P/game" obj_bms/probe/game <<'PY'
import csv
from io import BytesIO
from pathlib import Path
import sys
from elftools.elf.elffile import ELFFile
import debug_links, raw_hashes, verify_ledger, vtable_order

reports, retail, previous, current = map(Path, sys.argv[1:])

def image(path):
    with path.open('rb') as f:
        elf = ELFFile(f)
        text = elf.get_section_by_name('.text')
        start, data = text['sh_addr'], text.data()
        frames = vtable_order.Image(elf).frames
        code = {(a, n): data[a-start:a-start+n] for a, n in frames.items()
                if start <= a and a+n <= start+len(data)}
        got = [(s['sh_addr'], s.data()) for s in
               (elf.get_section_by_name('.got'), elf.get_section_by_name('.got.plt'))]
        return code, got

def ledger(label):
    with (reports / f'linux-scout-{label}.tsv').open() as f:
        return {r['file']: r for r in csv.DictReader(f, delimiter='\t')}

studio = ledger('validation')
old, new = ledger('readback') | studio, ledger('locks') | studio
assert old.keys() == new.keys() and len(new) == 3
for name in new:
    ref = retail / name
    target, got = image(ref)
    results = []
    for root, row in [(previous, old[name]), (current, new[name])]:
        path = root / name
        fields = list(row.values())
        assert list(map(str, raw_hashes.compare(path, ref))) == fields[1:8]
        assert verify_ledger.check_pair(row, path, ref) == fields[8:10]
        assert debug_links.check(path)[0] == 'verified'
        a, b = path.read_bytes(), ref.read_bytes()
        offsets = [verify_ledger.metadata_ranges(ELFFile(BytesIO(f))) for f in (a, b)]
        counts = [sum(x != y for x, y in zip(a[i:i+n], b[j:j+n]))
                  for (i, j), n in zip(zip(*offsets), (20, 4))]
        assert counts == list(map(int, fields[10:12]))
        code, tables = image(path)
        assert tables == got and len(code) == len(target)
        exact = {k for k, v in code.items() if target.get(k) == v}
        rows, _ = vtable_order.compare(path, ref)
        assert all(n == m for *_, n, m in rows)
        addresses = {(t, o) for t, o, i, j, n, m in rows if i == j}
        bodies = {(t, o) for t, o, i, j, n, m in rows if code[i, n] == target[j, m]}
        print(name, len(exact), sum(n for i, n in exact), len(rows), len(addresses),
              len(bodies), len(addresses & bodies))
        results.append((exact, addresses, bodies))
    assert all(x <= y for x, y in zip(*results))
PY
```

## Scout shader API and StudioRender at `7eba27ac6`

The [shader API](linux-scout-readback.tsv) gained 66 exact linked ranges. Both [StudioRender builds](linux-scout-validation.tsv) gained 1,328 each. Each link kept every previously exact range, correct virtual address and exact virtual body. All three files still differ from build 26713286. The full ledgers remain unchanged at 0 of 50 whole-file matches.

| Library | Exact linked ranges | Bytes in exact ranges | Differing `.text` bytes | Differing file bytes |
|---|---:|---:|---:|---:|
| [Shader API baseline](linux-scout-matrix.tsv) | 2,903 / 2,975 | 724,030 | 10,695 | 12,961 |
| Shader API | 2,969 / 2,975 | 737,513 | 1,304 | 1,411 |
| [StudioRender baseline](linux-scout-studio.tsv) | 510 / 1,839 | 98,521 | 12,374 | 16,038 |
| StudioRender | 1,838 / 1,839 | 825,234 | 2,833 | 4,272 |
| [StudioRender server baseline](linux-scout-studio.tsv) | 510 / 1,839 | 98,521 | 13,066 | 172,833 |
| StudioRender server | 1,838 / 1,839 | 825,234 | 2,834 | 4,289 |

### Shader API

The number of displaced virtual slots fell from 59 to 4. Of 1,613 slots, 1,609 now have exact bodies at their respective addresses, up from 1,587. The number with both the right address and the right body rose from 1,550 to 1,607. All lengths agree. Both GOT sections, the 3,452-byte constructor at `0x47260` and the entire 4,558-byte exception table match, including all 243 spans.

- In `2a383826d`, taking a reference from `Caps()` for the vendor checks put `HasFastVertexTextures` at `0x186b0` and `SupportsBilinearPCFSampling` at `0x18740`. The six convar specializations and their caller also match. Calling `Caps()` separately for each vendor yielded only 215 of the required 224 bytes for the PCF query.
- In `7ac142042`, the getter passes the invalid zero handle through as a null pointer. GCC 4.8's function splitting dump showed that returning a literal null made the nonzero branch too frequent to split. The new version keeps the relaxed atomic load and puts the 23-byte getter at `0x30320` and its 10-byte thunk at `0x30340`. Together they restore 45 slot addresses, including the methods previously displaced by 48 bytes.
- Swapping the two `ReadPixels` definitions left the emitted order unchanged. Favoring a successful surface lookup in the integer overload put it at `0x43af0`, before the rectangle overload at `0x43fc0`. I used GCC's IPA inline dump to check the matrix order, then verified the links. `Ortho` at `0x3f7b0`, `Rotate` at `0x3fa40`, both readback thunks and the rectangle overload now match.

The 1,304 remaining code differences fall into six ranges. `ReleaseInternalShareableTextureLocks` and its thunk still precede `FlushHardware` and its thunk. These four ranges account for 453 bytes at `0x31430` through `0x31619`. Removing the inline specifier from the backoff helper moved the release method too far, to `0x32560` instead of `0x314a0`. The 1,207-byte integer readback differs in 848 bytes. The last three differences are register operands in the swap at `0x46da9` in `DeleteTexture`.

### StudioRender

Both libraries now match all 264 virtual addresses and bodies. Previously all addresses and 129 bodies matched. Favoring the tangent clear path and grouping the second model-name comparison with the tangent warning brought `R_StudioBuildMeshGroup` to 8,452 bytes. The server's first comparison moved from `0x885ce` to the retail address `0x888ce`. Its exception table span shrank from 81 to 75 bytes, enough to move `.got.plt` from `0xf3ff4` to `0xf2ff4`. Both GOT sections now match.

The retail server uses the unmangled names of the five validation convars. The previous build used file-local names with the `_ZL` prefix. Restoring that linkage within the library removed the 64-byte excess in `.bss` and raised the server result from 1,718 to 1,838 exact ranges. The named object check still matches 934 of 935 functions with no wrong targets or literals.

Only the mesh builder differs among the linked ranges, at `0x875c0` in the client and `0x875d0` in the server. It accounts for 2,831 and 2,832 differing code bytes respectively. The other two bytes in each library lie outside the unwind ranges. They reference `.jcr` at `0xf1858` instead of `0xf1854`. Of 133 exception spans only the mesh builder differs. The server still puts the normal warning between the tangent calculation and the second lock. Retail groups the calculation and lock in one range and emits the normal warning later. Marking the first warning unlikely produced the retail 70-byte span but shortened the function to 8,450 bytes and raised the server code differences to 3,409. I discarded that trial.

### Verification

I rebuilt only `hardwareconfig.cpp`, `shaderapidx8.cpp` and the two variants of `studiorendercontext.cpp` with Scout 0.20221019.0 amd64, GCC 4.8.4 and the i386 assembler. I reused private copies of the other objects, mounted the Linux 28 focus archives read-only and ran the original Scout i386 link, debug and strip commands. The measurement checkout retains the commands under `obj_bms/probe` and the libraries and companions in `obj_bms/probe/game/bin`.

I checked the new and previous rows with `raw_hashes.compare` and `verify_ledger.check_pair`, verified the debug links and independently checked the new file digests with `shasum -a 256`. For each library I checked that the three sets of matches from the previous link were subsets of the new sets, as in the matrix check below. The range keys are the address and length of each unwind range wholly inside `.text`. The slot keys are the table name and byte offset. I compared bodies at the two addresses recorded in each slot.

The Linux, win, win9 and macOS installer suites passed 16, 3, 33 and 10 tests. Clang preprocessing against `9a5fbe45f` preserved the Win32, macOS and Linux x86-64 tokens after expanding the local shader and validation inline files and retaining other includes by name. I did not build those platforms or run the game.

## Scout shader API at `397ee2960`

The [new default](linux-scout-matrix.tsv) uses the empty selection stack on Linux i386 with GCC 4.8. It restores all ten virtual addresses that blocked the earlier trial. It keeps every exact linked range, correct virtual address and matching virtual body from **both** earlier links. The library still differs from build 26713286. The full ledgers remain unchanged at **0 of 50** whole-file matches.

| Shader API check | [Previous default](linux-scout-fog.tsv) | [Selection stack trial](linux-scout-selection.tsv) | New default |
|---|---:|---:|---:|
| Differing file bytes | 30,034 | 14,280 | 12,961 |
| Differing `.text` bytes | 18,276 | 11,837 | 10,695 |
| Exact linked ranges out of 2,975 | 1,281 | 2,898 | 2,903 |
| Bytes in exact ranges | 106,451 | 721,605 | 724,030 |
| Changed addresses out of 1,613 virtual slots | 59 | 69 | 59 |
| Exact virtual bodies at their respective addresses | 1,056 | 1,582 | 1,587 |
| Exact virtual bodies at the retail address | 1,019 | 1,540 | 1,550 |

| Method | Address | Bytes | Thunk address |
|---|---:|---:|---:|
| `MultMatrixLocal` | `0x3e9c0` | 477 | `0x3eba0` |
| `MultMatrix` | `0x3ebb0` | 477 | `0x3ed90` |
| `PopMatrix` | `0x3eda0` | 469 | `0x3ef80` |
| `ScaleXY` | `0x3ef90` | 501 | `0x3f190` |
| `Translate` | `0x3f1a0` | 501 | `0x3f3a0` |

All ten bodies match. The trial already had identical 13-byte thunks at these five addresses, but the slots pointed at the wrong ones. The five method bodies add 2,425 exact bytes. The new `vtable_order.py` output matches the previous default byte for byte. All 1,613 lengths agree with retail.

### Finding the order

I checked the saved object permutations against the slot names from `vtable_order.py`. Length alone cannot distinguish the two multiply methods or the two 501-byte methods. GCC's `-fdump-ipa-inline-details` showed that it split the methods and inlined `UpdateMatrixTransform` into the split bodies in their eventual emission order. I used those decisions to screen permutations, then compiled and linked candidates. One link reached 2,905 exact ranges but lost four correct addresses by reversing `PopMatrix` and `MultMatrix`. I discarded it.

The Scout source now puts `MultMatrixLocal` after `PopMatrix`, keeps `LoadCameraToWorld` before `LoadMatrix` and puts `Ortho` and `Scale` before `Translate`. Restoring the shared color and fog order and changing the Scout stencil setter order recovered the other displaced slots. The 3,452-byte constructor at `0x47260`, its 45-byte exception table at `0xf3880`, all three 108-byte destructors and both GOT sections still match retail.

### Rechecking the links

I rebuilt only `materialsystem/shaderapidx9/shaderapidx8.cpp` with the previous default command, Scout 0.20221019.0 amd64, GCC 4.8.4 and the i386 assembler. I used private copies of the other 17 objects, the read-only Linux 28 focus archives and the same Scout i386 link, debug and strip commands. No selection stack define is needed. The measurement checkout retains the compile and link commands in `obj_bms/probe/normal` and `obj_bms/probe/shaderapidx9.link`.

Run this from the measurement checkout with pyelftools. Each locally built library needs its own debug companion beside it. The check compares sets of matching ranges and slots, so an unrelated gain cannot hide a lost match.

```bash
L=devtools/bytematch/bms/linux
P=/Users/yashsingh/.t3/worktrees/source-engine/t3-502c9f33-d8f162ff05920edd/obj_bms/probe
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
PYTHONPATH="$L" python3 - "$L/../reports" "$R" "$P" "$P/selection" obj_bms/probe <<'PY'
import csv
from pathlib import Path
import sys
from elftools.elf.elffile import ELFFile
import raw_hashes, verify_ledger, vtable_order

reports, retail, *roots = map(Path, sys.argv[1:])
name = 'bin/shaderapidx9.so'
ref = retail / name

def ranges(path):
    with path.open('rb') as f:
        elf = ELFFile(f)
        text = elf.get_section_by_name('.text')
        start, data = text['sh_addr'], text.data()
        frames = vtable_order.Image(elf).frames
        return {(a, n): data[a-start:a-start+n] for a, n in frames.items()
                if start <= a and a+n <= start+len(data)}

target = ranges(ref)
results = []
for label, root in zip(('fog', 'selection', 'matrix'), roots):
    path = root / 'game' / name
    with (reports / f'linux-scout-{label}.tsv').open() as f:
        row, = csv.DictReader(f, delimiter='\t')
    assert row['file'] == name
    assert list(map(str, raw_hashes.compare(path, ref))) == list(row.values())[1:8]
    assert verify_ledger.check_pair(row, path, ref) == list(row.values())[8:10]
    code = ranges(path)
    assert len(code) == len(target) == 2975
    exact = {k for k, data in code.items() if target.get(k) == data}
    rows, names = vtable_order.compare(path, ref)
    assert len(rows) == 1613 and all(n == m for *_, n, m in rows)
    addresses = {(t, o) for t, o, a, b, n, m in rows if a == b}
    bodies = {(t, o) for t, o, a, b, n, m in rows if code[a, n] == target[b, m]}
    print(label, len(exact), sum(n for a, n in exact), len(rows)-len(addresses),
          len(bodies), len(addresses & bodies))
    results.append((exact, addresses, bodies))
for previous in results[:2]:
    for old, new in zip(previous, results[2]):
        assert old <= new
PY
```

I also verified both file digests with `shasum -a 256`. The Linux, win, win9 and macOS installer suites passed 16, 3, 25 and 10 tests. Clang preprocessing against `e41822dbf` preserved the Win32, macOS and Linux x86-64 tokens after expanding each revision's local shader inline files and retaining other include names. I did not build those platforms or run the game.

## Scout StudioRender at `da0db7c5b`

The [two focused StudioRender links](linux-scout-studio.tsv) now have the retail `.text` size of 847,624 bytes. Both keep all 174 previously exact linked ranges and gain 336. Of the 1,839 ranges wholly inside `.text`, the 510 matches cover 98,521 bytes. The server still matches 934 of 935 named object functions, with no wrong targets or literals.

| Library | Previous differing code bytes | New differing code bytes | Previous differing file bytes | New differing file bytes |
|---|---:|---:|---:|---:|
| `studiorender.so` | 297,733 | 12,374 | 401,556 | 16,038 |
| `studiorender_srv.so` | 296,536 | 13,066 | 459,451 | 172,833 |

The retail server combines the normal and tangent rebuild flags at `0x87f16`, tests the normal flag, then checks the combined flag at `0x88266`. Doing this in the Scout branch shrank `R_StudioBuildMeshGroup` from 8,475 to 8,463 bytes. The next function now starts at its retail address. Separating the tangent clear loop as well gave 8,468 bytes. Rechecking both flags before rebuilding gave 8,495. I discarded those two variants.

The mesh builder still exceeds the retail size by 11 bytes. Its exception table accounts for the entire 11-byte excess in `.gcc_except_table`. The server has 133 exception table pointers in both links. Only the span for `0x875d0` differs in length. Its 81 bytes start with `ff ff 01 4d` and describe 13 call-site ranges. Retail uses 70 bytes starting with `ff ff 01 42` for 11 ranges. Retail groups the second `V_strnicmp` with the warning calls and emits the first warning block later. The build splits both comparisons from their warning calls. In both libraries `.got.plt` remains at `0xf3ff4` against `0xf2ff4` in retail.

I rebuilt `studiorendercontext.cpp` once per variant with Scout 0.20221019.0 and reused private copies of the other 11 objects for each. I linked against the retained read-only archives. The previous binaries have the SHA-256 digests in `linux-raw.tsv`. I checked the new rows with `raw_hashes.compare`, `verify_ledger.check_pair` and `shasum -a 256`. Both debug companions passed their ID and CRC checks. The Win32, macOS and Linux x86-64 preprocessing checks preserved the previous tokens.

## Scout shader API at `937c72008`

The default build puts `Color3ubv` and `FogMode` in the order that restores four virtual addresses. The second build adds `-DBMS_SCOUT_EMPTY_SELECTION_STACK` to `shaderapidx8.cpp` only. Both preserve every previously exact linked code range and virtual method body. Neither matches the whole retail library. The full ledgers still record **0 of 50** whole-file matches.

| Shader API check | [Previous](linux-scout-shader.tsv) | [Default](linux-scout-fog.tsv) | [Selection stack](linux-scout-selection.tsv) |
|---|---:|---:|---:|
| Differing file bytes | 30,351 | 30,034 | 14,280 |
| Differing `.text` bytes | 18,520 | 18,276 | 11,837 |
| Exact linked ranges out of 2,975 | 1,279 | 1,281 | 2,898 |
| Bytes in exact ranges | 106,428 | 106,451 | 721,605 |
| Changed virtual addresses out of 1,613 | 63 | 59 | 69 |
| Exact virtual bodies at their respective addresses | 1,056 | 1,056 | 1,582 |
| Exact virtual bodies at the retail address | 1,017 | 1,019 | 1,540 |

Every virtual slot has the retail length. The default keeps every previously correct address. The selection stack build moves `PopMatrix`, `MultMatrix`, `MultMatrixLocal`, `Translate`, `ScaleXY` and their five thunks away from the retail addresses. This is why the change remains opt-in. The selection stack build retains all 1,281 default matches in `.text`, including the two new ones.

### Constructor cleanup and the GOT

The empty selection stack allocates on its first push. A template wrapper with a C++03 `throw()` default constructor lets GCC 4.8 emit the retail cleanup sequence. With a non-template wrapper the constructor reached the right size but two destructor calls still had different displacements. The template version matches all 3,452 constructor bytes at `0x47260`, all 45 bytes of its exception table at `0xf3880` including `ff 9b 29 01 26`, and the three 108-byte destructors at `0x49150`, `0x491c0` and `0x49230`. The default constructor remains 3,449 bytes with the `ff ff 01 26` header.

In `shaderapidx8.o`, `.gcc_except_table` grows from 352 to 357 bytes and its alignment rises from one to four. The linker adds two more bytes before this input section and one later in the table. The linked table grows from 4,550 to the retail 4,558 bytes. Only 113 bytes differ, all within offsets 28 through 148. Both builds have 243 unwind records with exception tables.

The table ends at `0xf44ee` instead of `0xf44e6`. The linker moves the writable load segment from `0xf53ac` to `0xf6394` and both GOT sections move up one page. The addresses and contents of `.got` at `0xfaf28` and `.got.plt` at `0xfaff4` now match retail. I used the same linker options for both builds.

### Verification

I rebuilt only `shaderapidx8.cpp` with Scout 0.20221019.0 amd64, GCC 4.8.4 and the i386 assembler. I used private copies of the other 17 objects and read-only focus archives. I linked, generated debug companions and stripped in Scout i386. The default and opt-in libraries are under `obj_bms/probe/game/bin` and `obj_bms/probe/selection/game/bin` respectively in the measurement checkout.

I checked both rows with `raw_hashes.compare`, `verify_ledger.check_pair` and `shasum -a 256`. Both debug companions passed the ID and CRC checks. The test suites in `linux`, `win`, `win9` and `macos/install` passed 16, 3, 21 and 10 tests respectively. Clang preprocessing with and without the option preserved the Win32, macOS and Linux x86-64 tokens from `9769f9e1b` after expanding the local inline files and leaving existing includes as names. I did not build those platforms or run the game.

## Scout shader API at `15c4319d6`

The [incremental shader link](linux-scout-shader.tsv) differs from build 26713286. The [previous shader link](linux-scout-focus.tsv) had 29,000 differing code bytes and 44,573 whole-file differences. The new link has 18,520 differing code bytes and 30,351 whole-file differences. The code sections have equal lengths. The full ledgers still record **0 of 50** whole-file matches.

The vtable check found 63 changed addresses among 1,613 slots, down from 237. Every previously correct slot address stayed correct. I compared each method at the addresses from its two slots. The same 1,056 slots had byte-identical bodies in both comparisons. Of those, 1,017 now also have the retail address, up from 928.

I compared the bytes of every unwind range wholly inside `.text` at its linked address. Of the 2,975 ranges, 1,279 now match the retail address, length and bytes. All 1,218 previous matches remain. This count excludes the PLT range.

Both shader libraries have 243 unwind records with exception tables. Sorting their table pointers and measuring the distance to the next pointer isolates the eight-byte size gap. The 14-byte and 19-byte entries near the start swap places and cancel out. The remaining spans differ as follows.

| Function | Built span | Retail span | Difference |
|---|---:|---:|---|
| `CDynamicMeshDX8::SetVertexFormat` | 9 | 11 | Two trailing zeros |
| `CShaderAPIDx8::SetTextureState` | 21 | 23 | Two trailing zeros |
| `CShaderAPIDx8::CShaderAPIDx8` | 42 | 45 | Different exception table header and cleanup offsets |
| `ShaderFileCache_t::~ShaderFileCache_t` | 5 | 6 | One trailing zero |

The constructor at `0x47260` has a table at `0xf387c` starting with `ff ff 01 26`. The retail table at `0xf3880` starts with `ff 9b 29 01 26`. The latter specifies an indirect PC-relative type table. The spacing includes any alignment before the next entry. These measurements alone do not establish why GCC emitted different tables.

- The 64 bytes of `CompareExchangeShareableTextureLock` at `0x2e840` match. Scout now uses a relaxed atomic load for the shared handle. The 23 bytes of `GetShareableTextureHandle` match retail at different addresses, `0x2ef00` in the build and `0x30320` in retail. A branch hint moved it to the retail address but increased the size to 25 bytes.
- The 14 texture format getters, seven stencil setters and both alpha-to-coverage methods now have the retail addresses. Each still differs by one byte in the addition that computes the base of `.got.plt`. The two bases are `0xf9ff4` and `0xfaff4`. The constructor is still 3,449 bytes against 3,452.
- Moving `Rotate` after `Ortho` put seven matrix methods at their retail addresses but swapped `ClearSelectionNames` and `PopSelectionName`. Moving `ClearSelectionNames` after `PopSelectionName` restored both addresses. Each of the seven matrix bodies still differs in three bytes. Retail puts `Ortho` before `Rotate` and the integer-coordinate overload of `ReadPixels` before the rectangle overload. Both pairs are still reversed.

For this link I rebuilt only `shaderapidx8.cpp` with Scout 0.20221019.0 amd64 and the i386 assembler. I used private copies of the other 17 objects and mounted the existing focus archives read-only. I linked, generated the debug companion and stripped the library in Scout i386. The output is in `obj_bms/scout/game/bin` in this checkout. I checked the digests and byte counts with `raw_hashes.compare` and `verify_ledger.check_pair`, then verified both file digests with `shasum -a 256`. The companion passed the ID and CRC checks. All 16 Linux tests passed. The Clang preprocessing check expanded local inline files and left existing includes as names. Win32, macOS and Linux x86-64 kept their previous tokens. I did not build those platforms or run the game.

### Other object trials

Moving the VVD tangent writes into a helper left the three datacache functions in the previous order. Defining `ByteswapVVD` after `ProcessMDLFields` moved it even later, to `0x10300` at the current link base. Both trials kept the 1,336-byte body size. The retained eight server objects still pass 724 of 724 named checks with no target or literal failures.

Putting the two thread job definitions together in the material system did not fix the deleting destructors or the two reference-counted release methods. Inverting the replay publisher selection left the two 105-byte destructors reversed. Repeating the explicit `CDeleteLocalFileJob` destructor trial without `--param early-inlining-insns=9` left 13 function symbols out of order or with the wrong size. I kept the previous material and replay builds.

## Offline checks at `788a7abe4`

Docker could not reach OrbStack after the reboot. I checked private copies of the retained datacache, replay server, material server and shader API links against their rows in the [datacache](linux-scout-datacache.tsv), [partial](linux-scout-partial.tsv) and [focused](linux-scout-focus.tsv) ledgers. All five pairs reproduced the recorded digests and byte counts with `raw_hashes.compare` and `verify_ledger.check_pair`. All five debug companions passed the ID and CRC checks. All 42 Python tests passed across Linux, Windows and the macOS installer fixtures. No new link ran. The whole-file verdict remains **0 of 50**.

### Datacache

Each library has 7,969 differing bytes outside the server symbol and string tables. Of those, 7,796 are in code and 24 in the build ID and debug checksum. Six jump-table entries at `0x66270` through `0x66284` account for all 12 changed bytes in `.rodata`. Adding the GOT base to each signed word gives a target in `ProcessMDLFields` at the same function offset on both sides. The retail addresses are all `0x540` higher.

The unwind header differs in six bytes and the frame section in 131. I paired `ByteswapVVD`, `ProcessMDLFields` and `ByteswapVTX` by name on the server and used the same address pairs on the client. Their unwind instructions, augmentation bytes, sizes and common information entry offsets agree. The other 1,288 records agree at their original addresses.

On the server, the three functions and five jump labels account for the 16 differing symbol bytes. The string table has 11 differences. GCC numbered the five labels 34 lower in the build, and emitted `CMDLCache::NotifyFileUnloaded` with suffix `.part.112` against retail `.part.114`. The latter belongs to a different translation unit.

I rechecked 178 earlier object files, including 25 control and source placement trials. None of the 25 put `ByteswapVVD` first among the three functions. Only six of the 178 did so. Those six used `large-unit-insns` of 12000, 12500 or 13000, each with and without `max-inline-insns-single=200`. They put VVD at object offset `0x16d0` or `0x18b0`, before the target offset of `0x5b40` at the current link address. They also eliminated all three calls to `SrcNative<int>` and grew VVD from 1,336 to 1,414 bytes. The retained server build still passes 724 of 724 named checks with no target or literal failures.

### Virtual method order

[`vtable_order.py`](../linux/vtable_order.py) reports virtual method addresses even when adjacent methods have identical sizes. It verifies the build's debug companion, compares the relocation layout of `.data.rel.ro`, checks the class name through each primary table's RTTI and requires both local pointers to start unwind ranges. The addresses indicate where to inspect code. Slot correspondence cannot establish a function match.

| Library | Local method slots | Changed addresses | Changed unwind sizes | Differing bytes in those pointers |
|---|---:|---:|---:|---:|
| datacache_srv.so | 450 | 0 | 0 | 0 |
| replay_srv.so | 1,538 | 2 | 0 | 2 |
| materialsystem_srv.so | 4,058 | 14 | 0 | 24 |
| shaderapidx9.so | 1,613 | 237 | 0 | 321 |

In the shader API, 235 changed slots belong to `CShaderAPIDx8` and two to `CHardwareConfig`. The remaining 158 differing bytes in `.data.rel.ro` each belong to a separate `R_386_RELATIVE` word whose retail value is higher by `0x1000`.

- Retail places `GetNullTextureFormat` at `0x2be30`, before the 13 other format getters. The build places it last at `0x2c0a0`. For each 30-byte getter I checked that the call reaches `0x1255f`, the following addition computes that file's GOT base and the final 19 bytes agree with the corresponding retail method. Those 19 bytes distinguish all 14 getters.
- The seven 87-byte stencil setters start at `0x36910`. In retail address order they set the fail operation, comparison function, depth-fail operation, test mask, pass operation, reference value and write mask.
- Retail places `EnableAlphaToCoverage` at `0x36c90` and `DisableAlphaToCoverage` at `0x36d20`. The build reverses the two 123-byte methods.

All three retained replay trials (`rr0`, `rr1`, `rr2`) put the FTP and local publisher destructors in retail order. All three reverse the branch at `SV_PublishFile+0x44` and exchange the vtable references at offsets `0x5d` and `0xbf`. They also change the two deleting-destructor thunks for `CDeleteLocalFileJob` from 10 bytes each to seven and 13. These trials would lose existing code matches.

To inspect another pair, set `G` and `R` to the built and retail game directories and keep the debug companion beside the built library.

```bash
L=devtools/bytematch/bms/linux
python3 "$L/vtable_order.py" "$G/bin/shaderapidx9.so" "$R/bin/shaderapidx9.so"
python3 -m unittest discover -s "$L" -p 'test_*.py'
```

## Datacache at `0b9d75ec8`

Both [incremental links](linux-scout-datacache.tsv) now have the retail code size. The client went from 339,336 differing code bytes to 7,796 and the server from 339,335 to 7,796. Neither file matches retail SHA-256.

In each library, 7,790 differing code bytes fall between `0xcf50` and `0xeec0` exclusive of the upper bound. The server symbol tables show the same three functions in a different order.

| Function | Built address | Retail address | Size in bytes |
|---|---|---|---:|
| ByteswapVVD | 0xe980 | 0xcf50 | 1,336 |
| ProcessMDLFields | 0xcf50 | 0xd490 | 3,913 |
| ByteswapVTX | 0xdea0 | 0xe3e0 | 2,783 |

The other six differing code bytes in each file are in the displacements starting at `0x10a34`, `0x18583` and `0x185bb`. Their changes match the three address shifts. Both pairs have 1,291 unwind records. The sorted sequence of function sizes matches after moving the 1,336-byte record.

I reran `fnmatch_named.py` on the eight server objects against `bin/datacache_srv.so`. All 724 named functions passed the relocation, target and literal checks. They cover 222,163 of 374,358 retail function bytes. I verified both pairs of files with `raw_hashes.compare` and `verify_ledger.check_pair`, then checked both debug companion checksums. The 50-file ledger remains unchanged. The Win32, Darwin and Linux source checks with the new flags disabled produced identical preprocessed tokens with includes omitted. All 35 unit tests passed.

## Focused Scout links on December 12, 2026

The [three new links](linux-scout-focus.tsv) produced **zero whole-file matches**. Both material libraries now match their entire retail `.text` sections. The shader API now has the retail code size. These measurements start at `188d545ef` and include changes through `a716f31fd`. The previous seven-file and 50-file ledgers remain unchanged.

| File in bin | Previous code differences | Current code differences | Current whole-file differences |
|---|---:|---:|---:|
| materialsystem_srv.so | 1,933 | 0 | 57 |
| materialsystem.so | 408 | 0 | 24 |
| shaderapidx9.so | 702,671 | 29,000 | 44,573 |

The client reserves both callback slots with `AddToTailGetPtr`. That left seven code bytes in the constructor. Initializing the thread availability flag before the two queue flags recovered those bytes. The installed client now differs only in the 20-byte GNU build ID and four-byte debug-link checksum.

The dedicated build reserves the restore callback slot and assigns it through the vector base. GCC now emits both pairs of callback methods in retail order. All 4,404 named server functions passed with no target or literal failures. Of the 57 remaining bytes, 24 belong to the build ID and debug-link CRC, 24 to virtual tables, eight to symbol values and one to the string table. The deleting destructors of CThreadAcquire and CThreadRelease trade places, as do the Release methods for IRefCounted and IMatRenderContextInternal. The compiler named a switch table `CSWTCH.2035` instead of `CSWTCH.2034`.

The Linux32 VPC project now compiles SpewDriverInfo separately. It falls between the device and shadow objects and supplies the missing 123-byte vector initializer. Moving the effect methods, inlining mesh builder cleanup and giving the dummy light switch internal linkage recovered the retail sizes of `.text` and `.bss`. Both binaries now have 2,976 unwind entries. The shader API constructor still measures 3,449 bytes against 3,452. The exception table is eight bytes short. The GOT starts one page earlier than retail. Some functions still appear in a different order, including SupportsBilinearPCFSampling and GetShareableTextureHandle.

I rechecked the other four installed pairs from the seven-file run. Video still differs only in the two metadata fields. The dedicated replay library has identical code. Its six other differing bytes come from the 105-byte FTP and local publisher destructors switching addresses at `0x30e10` and `0x30e80`. The two datacache builds remain 64 code bytes short. Four additional template and inlining trials missed the 3,913-byte ProcessMDLFields. The retained server objects still pass 723 of 724 named checks.

I used private copies of the earlier Scout objects and precompiled headers, with the existing dependency archives mounted read-only. I rebuilt `cmaterialsystem.cpp` for both variants and the changed shader sources with the Scout amd64 compiler and i386 assembler, then linked and stripped in Scout i386. I checked the generated Linux32 shader makefile for the new source and definition. The three installed outputs and their companions are in `obj_bms/resume/game/bin` in this checkout. These were incremental builds. I did not run a full rebuild or the game.

For all seven pairs, I compared the files with `raw_hashes.compare`, checked byte counts and code digests with `verify_ledger.check_pair`, verified the debug CRCs and checked all 14 file digests with `shasum -a 256`. A separate `cmp -l` pass counted 24 and 57 different bytes in the material libraries. All nine Python regressions passed. A Clang preprocessor check of the five edited C++ and header files expanded the new local includes and kept existing includes as names. The Win32, macOS and Linux x86-64 token streams matched the starting checkout. I did not build or run those platforms.

## Partial Scout run on December 11, 2026

The [seven focused links](linux-scout-partial.tsv) produced **zero whole-file matches**. The clean build stopped at the user's request after 95 of 101 projects and 2,864 objects with no compilation failures in those projects. No complete link or 50-file regression check ran. The previous full ledgers below remain unchanged. These seven results use private comparison builds with existing dependency archives. The ledger records the whole-file and linked code hashes for each pair.

- A clean GCC 4.8.1 video build compiled 71 objects in five projects using private tier1 and interface sources. Only the 20-byte build ID and four-byte debug-link CRC differ. Use `VIDEO481=1` with `build_tree.sh <variant> video_services` after building the normal libraries for that variant.
- Static curl 7.39.0 recovered every code byte in `replay_srv.so`. Six bytes outside the two identity fields still differ in the read-only relocation data and symbol table.
- The material libraries have 408 client and 1,933 server code bytes left to match. All 4,404 named server functions passed the object checks before the final queue ordering change. The shader API code is 176 bytes short, including a missing 123-byte initializer.
- The datacache inline limit brought the server object check from 720 to 723 of 724 named functions. The code-size difference went from 32 bytes over to 64 under. Both installed files have fewer differing bytes.
- The static OpenSSL 1.0.1j and TLS-enabled curl archives built. The client engine link remains unverified and requires `BMS_ENGINE_HTTP=1`. The first Crypto++ rebuild differed from the cached objects only in debug information. The rebuild with a stable compilation directory was interrupted.

All nine regression tests passed. The partial run used no replacement IDs, checksums or binary patches.

## Previous complete run

**0 of 50 installed files match retail.** Twenty-six files differ only in the GNU build ID and debug-link checksum. The other 24 still differ in code or data. The check includes the 49 default modules and `bin/video_services.so`. [The TSV](linux-raw.tsv) gives both SHA-256 digests for each file, the changed sections and byte counts. A matching digest of two independent files is the only passing result. The checker reads the entire file, including ELF headers, padding, the GNU build ID and debug link. It rejects missing files and comparisons of the same inode.

This run started from the merged Windows and Linux sources with fresh private object directories. The 101 Scout projects built 4,330 objects with no failed compilations or missing outputs. The 50 installed files all have valid links to their own debug companions. The default check and the check with video included agree on the 49 shared files. An independent `shasum -a 256 -c` pass verified all 100 digests.

## 26 files differ only in two fields

I compared every file offset outside the 20-byte GNU build ID descriptor and the four-byte debug-link CRC. The following files have identical lengths, headers, section contents outside those two fields, debug filenames and padding. All 23 files from `70218d39a` remain here. The three additions are in the first row.

| Differing bytes | Files |
|---:|---|
| 24 | `bin/vphysics.so`, `bin/vphysics_srv.so`, `bin/vgui2.so` |
| 24 | `bin/ServerBrowser.so`, `bin/inputsystem.so`, `bin/vguimatsurface.so` |
| 24 | `bin/launcher.so` |
| 24 | `bin/libtier0.so`, `bin/libtier0_srv.so`, `bin/libvstdlib.so`, `bin/libvstdlib_srv.so`, `bin/shaderapiempty.so` |
| 24 | `bin/shaderapiempty_srv.so`, `bin/soundemittersystem.so`, `bin/soundemittersystem_srv.so`, `bin/scenefilecache.so`, `bin/scenefilecache_srv.so` |
| 24 | `bin/libtogl.so`, `bin/stdshader_dbg.so`, `bin/bugreporter_filequeue.so`, `bin/bugreporter_public.so`, `bin/serverplugin_empty.so` |
| 24 | `bin/sourcevr.so`, `bin/vtex_dll.so`, `srcds_linux`, `bms_linux` |

The linker computes its ID before stripping. The debug-link checksum covers the separate debug file. The depot manifests surveyed for this build contain no matching debug companions. The stripped executables lack the original DWARF line tables, compiler records and include paths. The checkout has reconstructed source, changed line numbers and replacement headers. The two hashes cannot identify which combination produced the missing records.

In earlier tests, two independent Scout i386 builds of `srcds_linux` gave `d6021c106de37f450993871dc15ab7498104f7d35477cd9f1a17c3212ba3f89e`. Retail is `9bf1d9ba290c2307e3febcd68270663b3e4e19e680c586e7372aead695a5d5ae`. The TSV records the current fresh build. Using the earlier `dedicated_main/main.cpp` from `2669e1044` changed the native ID and CRC again with identical code. Earlier trials covered DWARF 2, debug levels 0, 1 and 3, GNU C++98 and C++0x, strict C++11, and two changes to optimization flags. None recovered the retail digest. The native sidecar contains compilation units for both `main.cpp` and GCC's `crtfastmath.c`.

## Code and merge checks

The [code ledger](linux-text.tsv) gives SHA-256 digests of each complete linked `.text` section, including relocation results and alignment bytes. The digests agree on the same 26 files listed above. The whole-file verdict remains **0 of 50**.

I built `a27c13ffa` before editing the Linux sources. Compared with the ledger at `70218d39a`, all 50 files kept their code-size deltas, counts of differing code bytes and lists of differing sections. The two-field check still found 23 files. I found no code regression attributable to the Windows merge. The old ledger has no separate code digests, so those counts cannot prove byte equality between builds. Six whole-file counts changed by one byte each. The counts rose for `engine_srv.so`, `materialsystem_srv.so` and `vaudio_vorbis.so`. They fell for `vphysics.so`, `stdshader_dx9.so` and `bms/bin/server.so`. The total stayed at 83,545,860.

| File | Differing code bytes at `a27c13ffa` | Differing code bytes now | Differing whole-file bytes now |
|---|---:|---:|---:|
| `bin/vphysics.so` | 230,463 | 0 | 24 |
| `bin/vphysics_srv.so` | 227,285 | 0 | 24 |
| `bin/vgui2.so` | 257,673 | 0 | 24 |
| `bin/materialsystem.so` | 591,851 | 74,833 | 92,144 |
| `bin/materialsystem_srv.so` | 591,403 | 72,913 | 91,200 |

Across all outputs, differing code bytes fell from 53,487,465 to 51,736,536. Whole-file differences fell from 83,545,860 to 79,788,356. The other 45 files retained the same code digests as the clean merge build.

### Physics

On Linux i386 with GCC 4.8, the Havana local system, hinge and ragdoll methods now appear in retail order. A pre-decrement loop visits the same body indices in reverse order and restores the 1,632-byte `apply_effector_PSI`. The polygon class already derives from `IVP_Real_Object`. Omitting its obsolete Havok include restored the 22,998-byte `qh_initflags` and the order of several IVP destructors. The gravity controller now includes the aligned base in its type information. The implementation unit uses that base's deallocator.

I moved the contact, core and event definitions to the positions used by the Scout compiler and adjusted the listener and minimum-distance class order. The car callback was the last difference in the unwind tables. Defining it in the class recovered the order of four records. Both libraries now match all 5,201 unwind ranges. The server object check below found 4,741 of 4,741 named functions exact, covering 1,294,118 bytes. It reported zero incorrect targets, undecided fields or incorrect literals. The stripped client has no named counterparts in that check. Both installed files pass the independent byte comparison outside the two metadata fields.

### VGUI and materials

The Scout scheme helper selects the scale factor with an unsigned switch before multiplying by the height. `ReloadFontGlyphs` now measures 3,080 bytes. Keeping both scheme-pointer overloads out of line restored the missing 188-byte and 174-byte routines. All 1,387 unwind ranges agree. With the optional survey map for this stripped file, the object check reports 658 of 667 named functions exact, two swapped overload names and seven target discrepancies. The raw comparison includes every linked target byte.

In both material libraries the queued translucency counters now follow `IsTranslucent`. The deferred and quality queries follow `IsCascadedShadowMapping`. I reordered the matrix, texture reference count, shader combo and dummy material methods. Of 85 texture manager trials, setting `--param max-inline-insns-auto=35` on `texturemanager.o` recovered the 2,199-byte `ForceTextureIntoHardware` in place of the 2,217-byte version. Both libraries now have the retail code size. Their exception tables are five bytes shorter than retail.

The server material object check found 4,400 of 4,404 named functions exact, with no target or literal failures. `FindMaterialEx` differs by one byte in length. `ExpandPatchFile` has the right length but different branches. `FogMaxDensity` measures 310 bytes against 194 and `SetCurrentMaterialInternal` measures 184 against 302. Moving the queued effects declarations and placing the density setter before `FogEnd` recovered all 902 named functions in the queued object. That header change also grew `ReloadFilesInList` from 547 to 615 bytes and raised the linked server code difference to 916,788 bytes. I rejected it. All 17 alternative placements tested in the material system object kept the unwanted growth.

The studio renderer retained 934 of 935 named functions. The shader trial changed the integer-parameter checks and compiler inlining options without recovering the 1,368-byte shadow draw function. I kept the existing shader and mesh code.

## The other 24 files

The delta is the built `.text` size minus retail, in bytes. Where both variants share the same finding, the row lists both. The table identifies a concrete difference to investigate in each file. A change in one archive can shift thousands of addresses. The TSV counts unequal bytes at equal offsets, including any trailing bytes in the longer file. It compares `.text` separately at section-relative offsets.

| File under the game root | Delta | Remaining evidence |
|---|---:|---|
| `bin/bsppack.so` | +16 | The BSP swapper and LZMA encoder differ. See the compiler trials below. |
| `bin/datacache.so`, `bin/datacache_srv.so` | +32 | Studio byte swapping emits `ProcessMDLFields` before `ByteswapVVD`. Their lengths and the size of `ByteswapIKRules` differ. |
| `bin/materialsystem.so`, `bin/materialsystem_srv.so` | 0 | The client emits 1,706 bytes for `FindMaterialEx` against 1,705. The server emits 1,710 against 1,709. Queued render methods and linker-selected template copies still differ in order. |
| `bin/studiorender.so`, `bin/studiorender_srv.so` | +16 | `R_StudioBuildMeshGroup` is 8,475 bytes against 8,452. |
| `bin/shaderapidx9.so` | +432 | The shader shadow startup code and hardware configuration methods differ in order. |
| `bin/stdshader_dx9.so` | -32 | The mapped shader methods now occur in retail order within the objects checked. The shadow buffer draw method measures 1,363 bytes against 1,368, and `DrawGB4Way` measures 16,360 against 16,386. |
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

## Earlier changes through `70218d39a`

The reference ledger comes from `56c2da7eb`. The merge added a Hammer launcher change outside the Linux plan. These counts compare bytes at equal offsets in each file's `.text` section. The last column counts all differences in the new file, including metadata.

| File | Code at `56c2da7eb` | Code at `70218d39a` | Whole file at `70218d39a` |
|---|---:|---:|---:|
| `bin/materialsystem.so` | 601,691 | 591,851 | 616,482 |
| `bin/materialsystem_srv.so` | 601,201 | 591,403 | 1,272,037 |
| `bin/vphysics.so` | 683,196 | 230,463 | 1,467,110 |
| `bin/vphysics_srv.so` | 678,539 | 227,285 | 244,185 |
| `bin/inputsystem.so` | 2 | 0 | 24 |
| `bin/stdshader_dx9.so` | 822,950 | 821,148 | 863,207 |
| `bin/vguimatsurface.so` | 1,093 | 0 | 24 |
| `bin/ServerBrowser.so` | 1 | 0 | 24 |

Across the 50 files, differing code bytes went from 54,413,988 to 53,487,465. Whole-file differences went from 84,967,325 to 83,545,860. Eight modules have fewer differing code bytes. The other 42 kept their previous counts. The launcher has 24 differing metadata bytes this time. In the earlier build one generated byte happened to agree.

- In `AnimationController::CancelAnimation`, the Scout build now uses the symbol ID equality predicate. GCC emits the retail operand order at file offset `0x1024d5` in ServerBrowser. The same fix applies to the other users of the VGUI archive.
- The input constructor and both action registration routines call the tier1 memory wrapper on Scout. The exception table grew from 821 to 840 bytes. Initializing the action maps in the constructor and declaring the string comparator earlier restored the unwind order. All 642 ranges agree. The two instructions at `0x51a4` and `0x51b8` now refer to the correct `.jcr` address.
- In the texture dictionary, changing which helpers GCC inlines early and moving the lock wrappers restored the order of `CompareExchangeShareableTextureLock`, `LoadShareableTextureLock`, `GetShareableHandle`, `UpdateSubTextureRGBA` and `SetSubTextureRGBAEx`. GCC warns that it might not inline `GetTextureValue`. The linked image passes the independent two-field check.
- The DX9 build emits the name and flags before fallback in `gblight` and `gbxog`. The two other shader edits move parameter initialization in `nihi_vortex_shield` and `downsample_nohdr`. Both material builds now place the null format, render target allocation and parallax volume methods in retail order. I kept the key and lookup methods in place after another trial changed 19 bytes in `EndFrame`.
- In both physics builds, keeping `ApplyForceOffset` out of line restores the order of the force, torque and velocity methods. Reversing a pair comparison recovers the 545-byte `inter_penetration` body. The Havana archive now starts with `local_constraint_system.o`. In scalar IVP rows the alignment correction is always zero. Omitting it in three helpers recovers `normize_row`, `exchange_rows_l_u`, `increment_l_u` and `decrement_l_u`. Their retail sizes are 199, 164, 470 and 960 bytes. The other matrix functions kept their instruction bytes outside relocation fields.
- Inlining the first point of each triangle recovered the 517-byte `IVP_Compact_Ledge::byte_swap_all`. Disabling early inlining across the object also recovered that body but shrank the tree node routine from 445 to 403 bytes. The retained edit preserves the 445-byte routine. Before the next archive change, the larger body shifted 2,915 later server symbols by 16 bytes. Comparing names against the retail symbol table then identified five extra standalone functions.
- Only the three Scout translation units with the relevant `#pragma implementation` directives use GNU inline semantics for the force accessor, the gravity controller allocation operators and the scalar clamp. The Havok string copy wrapper is inline in the class. The original bodies remain available to callers. Applying the same attributes to all translation units also changed the unrelated `qh_initflags` routine to 23,000 bytes and shifted most of the image by 32 bytes. I rejected that variant. Neither image imports any of the five names.
- The final server comparison found the same 5,779 distinct names for nonempty functions in `.text` on both sides. Of these, 5,053 start at the retail address. Only `apply_effector_PSI` and `qh_initflags` have different lengths. Their size differences cancel after function alignment. The separate object checks passed for 4,739 of 4,741 physics routines and 4,399 of 4,404 material routines in the server object sets below. These checks cover the listed objects and their named retail counterparts.
- I compared 48 compiler settings each for `qh_initflags` and `apply_effector_PSI`. None produced the retail length. Another 48 variants of the constraint body loop also missed. GCC rejected a separate loop parameter, so I excluded those invocations. The 32 `ExpandPatchFile` trials also failed to match. Even at the correct 3,570 bytes, the server method has a different branch layout around the parallax origin and bump map checks.
- I tried 32 studio mesh variants that changed the tangent and normal checks or copies. None matched the 8,452-byte mesh builder. The recorded build keeps the previous source.

## The ten earlier increases

The increases occurred between `7a334cf65` and `56c2da7eb`. I rebuilt the two versions of the PIC KeyValues source with the same Scout flags and headers for each configuration. Comparing functions by name and masking relocations isolated two changed bodies. `SaveKeyToFile` grew from 3,080 to 3,096 bytes. `SaveToFile` grew from 4,804 to 4,836. The table gives the retail addresses in that order. The three numeric columns count unequal bytes at equal offsets in `.text`.

| File | `7a334cf65` | `56c2da7eb` | `70218d39a` | Retail saver addresses |
|---|---:|---:|---:|---|
| `bin/filesystem_stdio.so` | 1,336,262 | 1,336,268 | 1,336,268 | `0x78640` and `0x7f5f0` |
| `bin/engine.so` | 6,909,955 | 6,911,745 | 6,911,745 | `0x56fea0` and `0x576e50` |
| `bin/dedicated.so` | 1,444,605 | 1,446,339 | 1,446,339 | `0x7e280` and `0x85230` |
| `bin/dedicated_srv.so` | 1,444,645 | 1,446,090 | 1,446,090 | `0x7e280` and `0x85230` |
| `bin/studiorender.so` | 271,759 | 297,733 | 297,733 | `0x92d20` and `0x99cd0` |
| `bin/studiorender_srv.so` | 272,338 | 296,536 | 296,536 | `0x92d30` and `0x99ce0` |
| `bin/replay_srv.so` | 760,312 | 760,827 | 760,827 | `0x45fd0` and `0x4cf80` |
| `bin/vgui2.so` | 257,577 | 257,673 | 257,673 | `0x2cb80` and `0x33b30` |
| `bin/bsppack.so` | 380,828 | 406,012 | 406,012 | `0x35720` and `0x3c6d0` |
| `bin/GameUI2.so` | 1,089,471 | 1,094,700 | 1,094,700 | `0x862a0` and `0x8d250` |

Seventeen of the 20 new bodies passed the named comparisons with target and literal checks. The bsppack map lacks both names. Searching its code found each body once and both passed the same checks at the addresses above. The last body, `SaveToFile` in `dedicated.so`, matched the masked instructions and literals. The matcher rejected the call at offset `+0x12d8` because the map names the vector destructor D1 and the object names D2. Both destructor symbols share address `0x88520` in the server twin. I left that result as a target miss.

Of the ten files, engine and GameUI2 also link the changed VGUI objects. In each, the 706-byte frame focus handler grew to the retail 724 bytes. The 1,416-byte control loader went from eight unmasked differences to zero. The 240-byte animation cancellation routine went from three to one and now zero. All six current functions pass the target and literal checks.

The longer matching bodies shift later instructions in these images. The comparisons found no lost function matches in the affected routines. They do not establish that every function elsewhere in the ten files matches.

## Earlier changes through `56c2da7eb`

- Before changing PIC KeyValues, I compared all allocated sections and relocations in the merged KeyValues and ConVar objects against the previous Linux objects. The client, dedicated and non-PIC builds agreed in all six comparisons.
- The PIC KeyValues savers went from 3,080 and 4,804 bytes to 3,096 and 4,836. The color buffer shares the switch scope. The PIC build also uses the later `IsEmpty` definition and checks the allocation in `FromString`. This recovered both savers at the default optimization settings. Both libvstdlib and soundemittersystem variants, launcher and vtex_dll now differ only in the two metadata fields.
- ToGL needed more than the saver fix. I inferred eight static buffer slots from the 16 MiB span between symbols and the 2 MiB stride in the lock routine. Lock selects only the first two. The persistent vertex and index buffer sizes are 16 and 2 MiB. Restoring the half-float draw format, splitting shader name checks and moving the shader-cache scratch buffer into the program-pair routine brought libtogl into the same group.
- Separate focus branches recovered the 724-byte Frame method. Changing the resource cache ownership branches matched BuildGroup. The Linux RTTI marks the Panel virtual base as non-public. The build uses private inheritance for that marker. In that ServerBrowser build the only difference outside the two metadata fields was at file offset `0x1024d5`, in `AnimationController::CancelAnimation` at +0x95. GCC compares the same operands in reverse order for equality. The operand order is already present during RTL expansion. Loop rewrites, symbol types, branch tests, optimization passes and CPU tuning did not remove it.
- Steam Input now emits 482 and 477 bytes for the two action-origin methods. Its method and table order, controller polling and debug strings match. At that stage two instruction bytes referred to a `.jcr` section 16 bytes earlier than in retail. The constructor and both registration routines had different exception tables. The event-vector destructor and string comparator also had different positions in the unwind table.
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

The scope is the 50 first-party targets in `linux/modules.tsv`. The earlier inventory covered both depot binary directories. The nine other unversioned shared libraries are Steam, OpenVR and DXVK dependencies. The 82 suffixed `.so.rNNNNN` files are older revisions. None of those copies contains a `.debug_info` section.

Use Bash in a fresh checkout with the Scout images, VPC, i386 assembler, Python with pyelftools, and the staged SDK and substitute libraries. Use an unused variant for a fresh compile. The existing link substitutes are listed in `$W/build/standins/STANDINS.txt`. They include curl, Crypto++, OpenSSL, protobuf and libedit. Their bytes count in the verdict.

```bash
L=devtools/bytematch/bms/linux
W=/Volumes/Expansion/mac-ports/blackmesa-work
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
export OUT="$PWD/obj_bms/linux27" CPUS=6 JOBS=6 CNAME=bms-a7e33f9d
mkdir -p "$OUT"
df -h .
export BMS_UI_INPUTS="$W/int23/inputs" BMS_QT_SDK="$W/ui-r2/qt-5.9.9"
export BMS_QT_LIB="$R/bin/thirdparty/qt-5.9.x-linux-x86-g++-32/lib"
GAME=bms "$L/gen_makefiles.sh"
python3 "$L/plan.py" --all --src "$PWD" > "$OUT/plan"
FASTAS=1 TARGET=objs "$L/build_tree.sh" fresh --all
"$L/build_tree.sh" fresh --all
G="$OUT/fresh/game"
python3 "$L/test_nonpic.py"
python3 "$L/test_raw_hashes.py"
python3 "$L/debug_links.py" --all "$G" > "$OUT/debug-links.tsv"
python3 "$L/raw_hashes.py" --all "$G" "$R" > "$OUT/raw.tsv"
python3 "$L/raw_hashes.py" "$G" "$R" > "$OUT/default.tsv"
awk -F '\t' -v g="$G/" -v r="$R/" 'NR>1 {print $3"  "g$1;print $4"  "r$1}' "$OUT/raw.tsv" > "$OUT/checksums"
shasum -a 256 -c "$OUT/checksums" > "$OUT/sha-check.log"
python3 "$L/fnmatch_named.py" "$R/bin/vphysics_srv.so" vphysics/obj_fresh_srv ivp/ivp_physics/obj_fresh_srv ivp/ivp_compact_builder/obj_fresh_srv ivp/havana/obj_fresh_srv
python3 "$L/fnmatch_named.py" "$R/bin/materialsystem_srv.so" materialsystem/obj_fresh_srv
python3 "$L/fnmatch_named.py" "$R/bin/studiorender_srv.so" studiorender/obj_fresh_srv
```

Both raw checks exited 1. The checker also returns 1 for a missing file or a comparison with the same inode. All 50 rows here have status `different`. Both Python test suites passed three tests each. The VPC log reported a missing `../bugreporter/trktool.h` and one failed generation step. All 101 makefiles in the plan were available and both full build steps succeeded.

To check the two fields independently on a fresh build, this command reads every byte of each candidate in the raw ledger. It prints offsets and leaves every raw status unchanged.

```bash
python3 - "$OUT/raw.tsv" "$G" "$R" <<'PY'
from csv import DictReader
from io import BytesIO
from pathlib import Path
import sys
from elftools.elf.elffile import ELFFile

def offsets(data):
    elf = ELFFile(BytesIO(data))
    note = elf.get_section_by_name('.note.gnu.build-id')
    link = elf.get_section_by_name('.gnu_debuglink')
    assert note.data()[:16] == bytes.fromhex('040000001400000003000000474e5500')
    assert note['sh_size'] == 36
    assert link['sh_size'] == link.data().index(b'\0') // 4 * 4 + 8
    return note['sh_offset'] + 16, link['sh_offset'] + link['sh_size'] - 4

for row in DictReader(open(sys.argv[1]), delimiter='\t'):
    if row['different_section_contents_or_error'] != '.gnu_debuglink,.note.gnu.build-id':
        continue
    a, b = [(Path(root) / row['file']).read_bytes() for root in sys.argv[2:]]
    start, crc = offsets(a)
    assert offsets(b) == (start, crc) and len(a) == len(b)
    changed = {i for i, (x, y) in enumerate(zip(a, b)) if x != y}
    assert changed and changed <= set(range(start, start + 20)) | set(range(crc, crc + 4))
    assert len(changed) == int(row['file_diff_bytes'])
    print(row['file'], hex(start), hex(crc), len(changed), sep='\t')
PY
```

To reproduce the code ledger separately, hash the unmodified section bytes of both files.

```bash
python3 - "$OUT/raw.tsv" "$G" "$R" > "$OUT/text.tsv" <<'PY'
from csv import DictReader
from hashlib import sha256
from pathlib import Path
import sys
from elftools.elf.elffile import ELFFile

def text_digest(path):
    with path.open('rb') as stream:
        section = ELFFile(stream).get_section_by_name('.text')
        assert section and section['sh_size']
        return sha256(section.data()).hexdigest()

print('file', 'built_text_sha256', 'retail_text_sha256', sep='\t')
for row in DictReader(open(sys.argv[1]), delimiter='\t'):
    paths = [Path(root) / row['file'] for root in sys.argv[2:]]
    assert len(paths) == 2 and not paths[0].samefile(paths[1])
    print(row['file'], *map(text_digest, paths), sep='\t')
PY
cmp "$OUT/text.tsv" "$L/../reports/linux-text.tsv"
```

The installed files and companions are in `/Users/yashsingh/.t3/worktrees/source-engine/t3-a7e33f9d-eb55c09b59a2b195/obj_bms/linux27/fresh/game`. The run directory contains `merge.tsv`, `merge-text.tsv`, `merge-meta.tsv`, `raw.tsv`, `text.tsv`, `default.tsv`, `debug-links.tsv`, `sha-check.log` and `metadata.tsv`.

The initial build logs are in `compile-logs` and `link-logs`. The full 101-project summaries are in `final-compile-logs/summary.tsv` and `pre-texture/full-link-logs/summary.tsv`. After the last material changes, I rebuilt `materialsystem`, `materialsystem_srv` and their dependencies. The 20 projects covered 338 objects. The summaries are in `material-compile-logs/summary.tsv` and `fresh/logs/summary.tsv`. All 48 other files retained their whole-file digests. I repeated both raw checks, the debug link and metadata checks, the section digests and the independent SHA-256 verification on the final build.

The compile used the Scout amd64 front end and i386 assembler. The link used the Scout i386 image. The initial compile started with empty object directories. I reran the full plan before the last material edits.

I checked the conditional source branches of the 26 edited files with Clang's preprocessor. I expanded the new local includes and left existing dependencies as include names. With Windows macros, all 26 kept the same source tokens. With macOS or Linux x86-64 macros, only the paired interface and implementation pragmas for the split `ivp_mindist_base.hxx` header differed. This check did not compile those targets. No game, macOS or Windows runtime tests ran.

The build derives `SOURCE_DATE_EPOCH` from the last commit affecting the blit shader sources or either build-string source, unless explicitly supplied. This run used 1797029960. Qt reads the checkout's blit sources. The packaged Qt shared libraries are read-only link dependencies. No retail build ID, CRC, timestamp or extracted shader was substituted in the recorded outputs.

# Where the Linux code differences come from

On the retained Scout build, 9,121,243 of the 10,176,404 differing `server.so` code bytes lie in retail ranges whose counterparts either match byte for byte or differ only in candidate address fields. Of 31,528 paired ranges, 28,092 moved by more than 1 MiB within `.text`. Comparing the same offsets often compares different functions. `engine.so` also has a large library gap. One link with static curl and OpenSSL reduced the code shortfall by 1,397,024 bytes. It removed only 88,386 same-offset code differences.

These are offline measurements of depot 362892 build 26713286. I used the four retained `linux27/fresh` links from the [full raw ledger](linux-raw.tsv), plus one [engine experiment](linux-scout-engine-http.tsv). I checked the original file and [code hashes](linux-text.tsv) and the built debug companions. The tools and supplemental maps come from `b4ccc969c` plus this comparison change. I did not rebuild the tree at that commit. All five file hashes still differ from retail. The complete ledgers remain unchanged.

## What the earlier percentages measured

The [November run](linux.md) at `0c1a283c7` reported 66,860 of 67,340 named functions exact, or 99.3%, and 94.8% of their bytes. The total covered dedicated-server objects, vaudio_vorbis and selected static libraries counted once. The report listed the stripped modules separately. Its per-module rows cover the project's own object files, before the linker selected duplicate definitions and resolved addresses.

| November module | Exact / named | Exact share of named bytes | Reported name coverage |
|---|---:|---:|---:|
| engine | 12,507 / 12,533 | 99.0% | 59.5% |
| engine_srv | 6,769 / 6,775 | 99.5% | 87.1% |
| client | 19,925 / 20,178 | 92.8% | 76.2% |
| server | 31,201 / 31,681 | 91.2% | 99.4% |

The old coverage column compared paired names with the retail names available to the survey. It could count several aliases at one address. Stripped maps omit unknown names and include inferred names. The [object matcher](../linux/fnmatch_named.py) masks relocation fields and checks the targets and literals it can resolve. Unnamed targets can remain undecided. A successful comparison says nothing about where the linker placed the body, which archive members it included, or whether the debug metadata agrees.

## What the linker emitted

The [linked measurements](linux-linked-gaps.tsv) count distinct, nonoverlapping unwind ranges inside `.text`. This excludes the PLT and code with no unwind entry. The name columns include linked archives. The last column divides paired retail range bytes by **all retail code bytes** in `.text`, including padding. It measures how much code we could compare, regardless of the outcome.

| Link | Built / retail ranges | Paired by name | Extra candidates | Unpaired built / retail | Paired retail bytes / total |
|---|---:|---:|---:|---:|---:|
| engine | 17,449 / 22,463 | 16,976 | 84 | 389 / 5,403 | 5,260,724 / 7,166,308 (73.41%) |
| engine with static HTTP | 22,497 / 22,463 | 20,809 | 226 | 1,462 / 1,428 | 6,267,733 / 7,166,308 (87.46%) |
| engine_srv | 7,782 / 7,683 | 7,667 | 7 | 108 / 9 | 2,235,130 / 2,344,116 (95.35%) |
| client | 27,036 / 26,618 | 26,037 | 343 | 656 / 238 | 7,443,457 / 7,818,228 (95.21%) |
| server | 31,897 / 31,866 | 31,524 | 4 | 369 / 338 | 10,265,366 / 10,542,824 (97.37%) |

[linked_gaps.py](../linux/linked_gaps.py) accepts a name only when its address and size agree with an unwind range on that side. It requires a unique address per side and rejects conflicting alias assignments. It uses all survey confidence tiers, so even named pairs are candidates. For remaining ranges, it looks for a unique byte pattern on each remaining side with the same candidate operand positions and categories. These extra candidates must have at least 24 bytes, including at least 16 outside those fields. The tool leaves ambiguous and short leftovers unpaired.

| Link | Identical bodies (moved) | Address fields only (moved) | Different size | Other equal-size differences |
|---|---:|---:|---:|---:|
| engine | 4,790 (4,783) | 12,044 (12,025) | 25 | 201 |
| engine with static HTTP | 6,237 (6,230) | 12,179 (12,095) | 1,626 | 993 |
| engine_srv | 2,507 (2,256) | 5,107 (4,430) | 4 | 56 |
| client | 8,856 (8,856) | 17,221 (17,221) | 166 | 137 |
| server | 8,037 (8,037) | 23,092 (23,091) | 300 | 99 |

Movement means a changed offset relative to the start of `.text`. Every paired virtual address changed in both engine variants and in server. All but one changed in client. For example, `LzmaDec_DecodeReal2` in engine starts at virtual address `0x5085e0` versus retail `0x59a740`. The sections begin at `0x132740` and `0x1c48f0`. The function moved 80 bytes later within the section. All 6,058 bytes match at the paired starts. The raw comparison counts 5,796 differences at its retail offsets.

### Accounting for every differing code byte

Each row partitions the raw `.text` differences by the retail range at that offset. The last column includes unpaired ranges, code without unwind entries, gaps and any extra built tail. The counts show where differences occur. They cannot predict how many a particular edit will fix.

| Link | All raw code differences | Identical bodies | Address fields only | Different size | Other equal size | Outside pairs |
|---|---:|---:|---:|---:|---:|---:|
| engine | 6,911,745 | 402,346 | 4,422,981 | 37,857 | 162,241 | 1,886,320 |
| engine with static HTTP | 6,823,359 | 457,662 | 4,449,086 | 813,358 | 249,207 | 854,046 |
| engine_srv | 1,966,475 | 187,092 | 1,636,183 | 7,440 | 38,834 | 96,926 |
| client | 7,547,933 | 567,407 | 6,160,492 | 283,108 | 162,958 | 373,968 |
| server | 10,176,404 | 409,320 | 8,711,923 | 592,593 | 195,806 | 266,762 |

After aligning the starts of the address-field pairs, the differing byte counts fall to 313,416 for engine, 292,581 for the trial, 83,914 for engine_srv, 435,565 for client and 705,518 for server. For server these split into 209,093 bytes in relative branches to paired starts, 66,439 in other external branches within code, 53,760 in PLT references, 66,349 in GOT base calculations and 309,877 in possible GOT-relative displacements.

The detector compares the positions and kinds of decoded operands on both sides. It checks direct rel32 destinations against the code or PLT, and checks whether adding the immediate to the instruction address gives the GOT base. For memory displacements it tests whether adding the displacement to the GOT lands in the same section on both sides. It does not track register values, verify PLT symbols or prove that literals and destination objects agree. A changed field can hide a wrong reference. Even identical code can refer to different data. The strict matcher still checks these references separately.

## Where to spend the next build slots

### Engine libraries

I replayed the saved engine link in Scout i386. The control reproduced the original whole-file SHA-256. I then changed only the library arguments to the order selected by `BMS_ENGINE_HTTP=1` in [tu_flags.mk](../linux/tu_flags.mk). I checked the expansion separately with a makefile containing the generated release library variables. Both links used the same retained objects, version script, debug companion procedure and strip options. The trial uses the previously built TLS-enabled curl 7.39.0 and OpenSSL 1.0.1j archives.

| Quantity | Control | Static HTTP | Retail |
|---|---:|---:|---:|
| Code bytes | 5,545,524 | 6,942,548 | 7,166,308 |
| Differing file bytes | 10,807,933 | 10,283,374 | 0 |
| Defined, sized dynamic functions | 65 | 3,677 | 3,772 |
| Start of code | 0x132740 | 0x1b36f0 | 0x1c48f0 |

The trial removes the dependency on `libcurl-gnutls.so.4` and adds `librt.so.1`. Its complete ordered dependency list matches retail. The trial's GNU link map attributes 270,484 input code bytes to libcurlssl, 229,868 to libssl and 891,393 to libcrypto, before linker padding. Pairing exposes more differences because those functions now have counterparts. Of 1,626 size mismatches, 1,328 are in libcrypto and 273 in libssl. Those paired OpenSSL bodies total 87,860 bytes less than their retail counterparts. All 345 paired curl bodies have the same size, though 159 still differ outside the candidate fields. I assigned each pair to the map input section containing its complete built range.

The retained OpenSSL build used `linux-generic32` and GCC 4.6.3. Retail's `.comment` also lists GCC 4.5.1 and 4.8.1, absent from the trial. That section cannot identify which compiler built a given archive. A small compiler and configuration test on the object defining `SSL_new` would distinguish candidates before another library rebuild. Its trial body is 1,126 bytes versus 1,086, and `SSL_get_error` is 374 versus 348. I left the trial opt-in. This comparison does not establish a usable runtime configuration.

### Movement and missing names

The [Scout server link trial](linux-scout-server-order.md) later restored project order. It reduced the number of server pairs displaced by more than 1 MiB from 28,092 to two on the same objects with the updated DMX archive.

In server, `ai_basenpc.o` has a run of 404 paired ranges starting at `0x284a70` versus `0x431090` in retail. The function offsets differ by about 1.75 million bytes throughout that run. Meanwhile `gamemovement.o` puts `CGameMovement::LadderMove` at `0xac82c0` versus `0x36d210`. The opposite shifts point to object ordering as a higher priority for raw equality than correcting isolated instructions. The linked client has only 371 pairs displaced by more than 1 MiB, but even its 8,856 byte-identical pairs all moved.

The dedicated engine shows why a count of unmatched ranges cannot measure missing code. The two symbol tables each contain 7,780 distinct starts of sized functions. Retail has 98 without unwind entries, totaling 50,488 symbol bytes, in the zlib region starting at `gzclose`. The build has none without entries. For example, retail `inflate` at `0x24632e` has 7,897 bytes. The SDK libz copy at `0x246db0` has 8,552. The build's extra unwind coverage accounts for 98 of the 99 extra entries even though both functions exist.

Two object names that failed to pair in the four dedicated engine objects below both passed the name-independent masked search. The new tool independently found the two ranges. The retail symbol table identifies `CMapLoadHelper::Init.part.38` at `0x12bbd0` versus the build's `.part.37`, both 546 bytes. It identifies `OnValidateAuthTicketResponse.part.43` at `0x1b3690` versus `.part.42`, both 839 bytes. Neither candidate changes the strict named score.

### Confirmed object differences

I reran the default object matcher on selected inputs. The four dedicated engine objects passed 538 of 542 named checks, with no undecided fields among those passes. The remaining four bodies also differ in the stripped engine at the mapped addresses. In both variants the signed size differences are +11 for `WriteTempEntities`, -8 for `IntersectRayWithBoxBrush`, -5 for `Map_LoadModel` and -34 for `DownloadSubscribedUGCs`.

| Link | Example | Built / retail bytes | Retail start |
|---|---|---:|---:|
| engine | Shader_WorldGBufferFill | 4,606 / 4,678 | 0x3d81e0 |
| client | CDetailObjectSystem::BuildOutSortedSprites | 1,771 / 1,443 | 0x5b0250 |
| server | CGameMovement::LadderMove | 4,120 / 64 | 0x36d210 |

Each example has map confidence 0.99 and failed the name-independent masked search. Retail server also has a 4,778-byte `LadderMove.part.36` at `0x36bf60`. Comparing just the wrapper sizes overstates the difference in total code.

One shared archive object, `dmxattribute.o`, accounts for four size mismatches with identical sizes across engine, client and server. The built and retail lengths are 2,493 / 2,679 for `Serialize`, 1,182 / 1,216 for `SerializeElement`, 1,082 / 978 for `FreeDataMemory` and 2,849 / 2,979 for `UnserializeElement`. All four failed the masked search in each link. The maps give these names 0.99 confidence in server and 0.85 in client and engine. Correcting this object would affect all three links.

The selected stripped-object checks still have undecided targets. Four additional server target warnings involve constructor or destructor aliases. For example, the matcher reports `CUtlBufferC1` versus `C2` in `GetValueAsString`. The built aliases share `0xb9ca80`. The linked comparison pairs that start with `0xb9b7e0`. I did not count a different spelling as proof of different behavior or change the matcher.

## Recheck the measurements

These paths identify the retained local inputs. I used Python 3.11, pyelftools 0.33 and Capstone 5.0.6. Use a new scratch directory and run each command separately through the shared slot. The first four comparisons need no Docker build. I ran no game or runtime tests.

```bash
slot=/tmp/bms-build-slot.4TT41yoz/run
L=$PWD/devtools/bytematch/bms/linux
W=/Users/yashsingh/.t3/worktrees/source-engine
T=$W/t3-a7e33f9d-eb55c09b59a2b195
B=$T/obj_bms/linux27/fresh/game
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286
H=$W/t3-3ff370a0-d8a235e44e1f8f4a/obj_bms/linux28/archives/lib/common/linux32/http
D=$(mktemp -d)
engine_maps=(--retail-map "$M/engine.lnx.map.r3g" --retail-map "$L/../maps/engine.lnx.extra.map" --retail-map "$L/../maps/engine.lnx.libs.extra.map")
client_maps=(--retail-map "$M/client.lnx.map.r3g" --retail-map "$L/../maps/client.lnx.extra.map" --retail-map "$L/../maps/client.lnx.libs.extra.map")
server_maps=(--retail-map "$M/server.lnx.map" --retail-map "$L/../maps/server.lnx.extra.map")
"$slot" python3 "$L/linked_gaps.py" "$B/bin/engine.so" "$R/bin/engine.so" "${engine_maps[@]}" --pairs "$D/engine.pairs"
"$slot" python3 "$L/linked_gaps.py" "$B/bin/engine_srv.so" "$R/bin/engine_srv.so" --pairs "$D/engine_srv.pairs"
"$slot" python3 "$L/linked_gaps.py" "$B/bms/bin/client.so" "$R/bms/bin/client.so" "${client_maps[@]}" --pairs "$D/client.pairs"
"$slot" python3 "$L/linked_gaps.py" "$B/bms/bin/server.so" "$R/bms/bin/server.so" "${server_maps[@]}" --pairs "$D/server.pairs"
"$slot" python3 -m unittest discover -s "$L" -p 'test_*.py'
dmx=$T/dmxloader/obj_fresh/dmxattribute.o
"$slot" python3 "$L/fnmatch_named.py" --json "$D/srv.json" "$R/bin/engine_srv.so" "$T"/engine/obj_fresh_srv/{baseserver,modelloader,cmodel,sv_steamauth}.o
"$slot" python3 "$L/fnmatch_named.py" --json "$D/engine.json" "${engine_maps[@]}" "$R/bin/engine.so" "$T/engine/obj_fresh/gl_rsurf.o" "$dmx"
"$slot" python3 "$L/fnmatch_named.py" --json "$D/client.json" "${client_maps[@]}" "$R/bms/bin/client.so" "$T/game/client/obj_fresh/detailobjectsystem.o" "$dmx"
"$slot" python3 "$L/fnmatch_named.py" --json "$D/server.json" "${server_maps[@]}" "$R/bms/bin/server.so" "$T/game/server/obj_fresh/gamemovement.o" "$dmx"
```

The scoped summary adds a `run` column to the tool's stdout. In each pair file, `raw` counts differences at the retail section offset, and `aligned` compares the two bodies at their respective starts, including any length difference. To reproduce the server movement count, filter the pair file for absolute `offset_delta` above 1,048,576. To check the library totals, use the input address and length columns between `.text` and `.fini` in the generated link map. Sum lengths by archive and join on the built range. The first 12 hex digits of the SHA-256 digests for libcurlssl, libssl and libcrypto are `12a53a7441b3`, `c0d186d05b62` and `92f87d16aea7`.

This replays the retained GCC arguments with one link per call. The control and trial each write only to their own scratch directory. No retail file enters the container.

```bash
relink_engine() {
  "$slot" python3 - "$1" "$D" "$T" "$H" <<'PY'
from pathlib import Path
import shlex, subprocess, sys

mode, scratch, tree, http = sys.argv[1:]
assert mode in ('control', 'http')
out = Path(scratch, mode)
out.mkdir()
base = Path(tree, 'obj_bms/linux27')
log = (base / 'link-logs/engine__engine_linux32.log').read_text()
line = next(s for s in log.splitlines() if s.startswith('gcc-4.8 ')).rstrip(';')
line = line.replace('obj_fresh/engine.map', '/out/engine.map')
line = line.replace('./obj_fresh/engine.so', '/out/engine.so')
if mode == 'http':
    z = '../lib/public/linux32/libz.a'
    line = line.replace('-lcurl-gnutls', '').replace(z, '/http/libcurlssl.a /http/libssl.a ' + z)
    line = line.replace('../lib/common/ubuntu12_32/libcrypto.a', '/http/libcrypto.a')
args = shlex.split(line)
assert args[args.index('-o') + 1] == '/out/engine.so'
subprocess.run([
    'docker', 'run', '--rm', '--network', 'none', '--platform', 'linux/amd64', '--cpus=0.65',
    '-v', f'{out}:/out', '-v', f'{tree}/engine/obj_fresh:/workspace/src/engine/obj_fresh:ro',
    '-v', f'{base}/fresh/lib:/workspace/src/lib:ro', '-v', f'{tree}/devtools:/workspace/src/devtools:ro',
    '-v', f'{http}:/http:ro',
    '-v', '/Volumes/Expansion/mac-ports/blackmesa-work/build/standins/syslib:/standins/syslib:ro',
    '-e', 'LIBRARY_PATH=/standins/syslib', '-w', '/workspace/src/engine',
    'registry.gitlab.steamos.cloud/steamrt/scout/sdk/i386:0.20221019.0', 'bash', '-ec',
    '"$@"; cd /out; objcopy engine.so engine.so.dbg; objcopy --add-gnu-debuglink=engine.so.dbg engine.so; '
    'strip -x -S engine.so; sha256sum engine.so', 'link', *args], check=True)
PY
}
relink_engine control
relink_engine http
"$slot" cmp "$D/control/engine.so" "$B/bin/engine.so"
"$slot" python3 "$L/linked_gaps.py" "$D/http/engine.so" "$R/bin/engine.so" "${engine_maps[@]}" --pairs "$D/http.pairs"
"$slot" env PYTHONPATH="$L" python3 - "$L" "$D" "$R" <<'PY'
import csv, sys
from pathlib import Path
import raw_hashes, verify_ledger

tools, scratch, depot = map(Path, sys.argv[1:])
with (tools / '../reports/linux-scout-engine-http.tsv').open() as stream:
    row, = csv.DictReader(stream, delimiter='\t')
paths = scratch / 'http/engine.so', depot / row['file']
assert list(map(str, raw_hashes.compare(*paths))) == list(row.values())[1:8]
assert verify_ledger.check_pair(row, *paths) == list(row.values())[8:]
PY
```

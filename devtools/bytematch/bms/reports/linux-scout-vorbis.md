# Scout i386 Vorbis for build 26713286

The [scoped link](linux-scout-vorbis.tsv) has 2,807 differing code bytes and 44,401 differing file bytes. The previous link at `81654fa77` had 2,837 and 44,412. Both code sections now contain 212,824 bytes. The full ledgers still describe the last complete build.

| Linked variant | Code size minus retail | Differing code bytes | Differing file bytes |
|---|---:|---:|---:|
| Control | -208 | 202,895 | 284,389 |
| Split after the first complete page | 0 | 2,838 | 44,412 |
| Inline reads, split after page submission, cache frames per block | 0 | 2,841 | 44,435 |
| First complete page split and explicit factory destructor | 0 | 2,837 | 44,412 |
| Pass the stream to the parser after page submission | 0 | 2,825 | 44,419 |
| Use the stream argument for the first packet and compute the block limit before the frame size | 0 | 2,807 | 44,401 |

GCC 4.8.4 now inlines `ReadMore` and the first page submission into the factory. The factory grew from 257 to 354 bytes. Retail uses 738. Inlining the whole checked parser in one trial grew the factory to 860 bytes. A split after the identification header moved `CreateInterfaceInternal` 16 bytes late and left 200,998 differing code bytes.

The selected split puts the PC thunk at retail's `0x7202`, one byte later than before. Every code byte from there to the end of `.text` matches, including the eight calls that differed beyond `CreateInterfaceInternal` at `0x7210`. All 177 named Xiph functions with nonzero sizes and `CreateInterface` match in address, size and bytes. The rebuild has 632 unwind entries against retail's 631, down from 633. The staged archives still lack retail's stock Ubuntu GCC 4.6.3 comment.

Of 630 retail unwind ranges in `.text`, 616 match in address, size and bytes, up from 605. Of 22 virtual slots, 13 match in address and 13 in body. The new address match is `Decode` at `0x6690`. Its body spans 1,079 bytes against retail's 926. All previous matches remain. The object checks with targets and literals enabled still match the same 18 of 21 named functions. The misses are `Decode`, `Init` and `CreateMP3StreamDecoder`.

On Scout i386 the decoder now checks the stored event after initializing the Ogg sync state and before requesting data. The destructor clears that state if the event is null. The sample count still respects both the block limit and the space left in the output buffer. The pending seek path is unchanged.

## Reproduction

The current measurement checkout is `/Users/yashsingh/.t3/worktrees/source-engine/t3-f56b257e-6733339527501f47`. Its private `obj_bms/vor` directory retains the inputs, commands, objects and traces. The `final` subdirectory holds the previous link from `81654fa77` and `accepted` holds the new one. Both debug links passed the ID and CRC checks. The new debug companion SHA-256 is `1565d902c8e99455e3a87b7179a829a4e204691d892d12113c7300945952a28d`. A repeat compile and link reproduced the object, stripped module and companion byte for byte.

The original control from `a37654c13` is in `/Users/yashsingh/.t3/worktrees/source-engine/t3-bf8695d5-1cde885d36c41ca8/obj_bms/vor/control`. It differs from the full ledger build only in the build ID and debug CRC. Its SHA-256 is `1dbf9b1b0c06bc2f93220c5b06b2b4fe21f8c53630750ceace65ae3bac0aa251` and its code SHA-256 is `4bb3341fb470627b28152ee5f99ccf8e63415599160766f5c11f2c4b29b6091c`.

Use the Scout `0.20221019.0` images, the Linux 27 fresh tier1 and tier0 inputs and the int23 Xiph install. Mount the source at `/workspace/src`, the input root at `/bms-ui`, and private output directories at `/workspace/game` and `/workspace/src/vaudio_vorbis`. Copy `VorbisStream.cpp` and `linux.mak.in` to the private project directory, naming the latter `vaudio_vorbis_linux32.mak`. Run each make goal separately there. Compile `obj_fresh/memoverride.o` and `obj_fresh/VorbisStream.o` in amd64 Scout with the i386 assembler on `COMPILER_PATH`. Link `all` in i386 Scout. For the previous link, use the source and makefile from `81654fa77`. For the original control, use both from `a37654c13`.

```bash
export BMS_UI_INPUTS=/bms-ui STEAM_RUNTIME_PATH=/usr
mak=vaudio_vorbis_linux32.mak
make -j1 -f "$mak" -f ../devtools/bytematch/bms/linux/tu_flags.mk "$goal" \
  BMS_MAK="$mak" CC=gcc-4.8 CXX=g++-4.8 OBJ_DIR=./obj_fresh BASE_CXXFLAGS=-std=gnu++11 \
  ARCH_FLAGS="-m32 -march=i686 -msse -mfpmath=sse" \
  GCC_ExtraCompilerFlags="-fPIC -finline-functions -fno-tree-vectorize"
```

From the checkout, set `GAME` and `RETAIL` to the private game and depot 362892 build 26713286 roots. Set `OBJ` to the private `obj_fresh` directory. The checks use the stripped module for the raw comparison and its unstripped companion for symbol resolution.

```bash
L=devtools/bytematch/bms/linux
PYTHONPATH="$L" python3 - "$GAME" "$RETAIL" <<'PY'
import csv, sys
from pathlib import Path
import raw_hashes, debug_links, verify_ledger
with open('devtools/bytematch/bms/reports/linux-scout-vorbis.tsv') as stream:
    row, = csv.DictReader(stream, delimiter='\t')
a, b = [Path(root) / row['file'] for root in sys.argv[1:]]
assert list(map(str, raw_hashes.compare(a, b))) == list(row.values())[1:8]
assert verify_ledger.check_pair(row, a, b) == [row['built_text_sha256'], row['retail_text_sha256']]
assert debug_links.check(a)[0] == 'verified'

from elftools.elf.elffile import ELFFile
import vtable_order
def inspect(path):
    with path.open('rb') as f:
        elf = ELFFile(f)
        section = elf.get_section_by_name('.text')
        base, code = section['sh_addr'], section.data()
        assert base == 0x5ee0 and len(code) == 212824
        frames = vtable_order.Image(elf).frames
        bodies = {(i,n): code[i-base:i-base+n] for i,n in frames.items()
                  if base <= i and i+n <= base+len(code)}
        symbols = {s.name: (s['st_value'], s['st_size'])
                   for s in elf.get_section_by_name('.symtab').iter_symbols()
                   if s['st_info']['type'] == 'STT_FUNC' and s['st_value'] and s['st_size']}
        return code, bodies, symbols
code, bodies, _ = inspect(a)
target, ranges, names = inspect(b)
_, _, linked = inspect(a.with_suffix('.so.dbg'))
assert code[0x7202-0x5ee0:] == target[0x7202-0x5ee0:]
assert len(names) == 178 and 'CreateInterface' in names
for name, (i, n) in names.items():
    assert linked[name] == (i, n)
    assert code[i-0x5ee0:i-0x5ee0+n] == target[i-0x5ee0:i-0x5ee0+n]
assert len(ranges) == 630 and sum(bodies.get(k) == v for k,v in ranges.items()) == 616
slots, _ = vtable_order.compare(a, b)
assert len(slots) == 22 and sum(i == j for _,_,i,j,_,_ in slots) == 13
assert sum(bodies[i,n] == ranges[j,m] for _,_,i,j,n,m in slots) == 13
PY
python3 "$L/fnmatch_named.py" "$RETAIL/bin/vaudio_vorbis.so" "$OBJ/VorbisStream.o" \
  "$OBJ/memoverride.o" --retail-map vaudio_vorbis/retail.lnx.map \
  --linked "$GAME/bin/vaudio_vorbis.so.dbg"
```

## Headless checks

The int13 Vorbis smoke program generated mono and stereo clips and produced the same 114 lines for both modules. The trace SHA-256 was `403e56ad7418918554663eeca0ce5edf72a997a97485a02c919c1658daaf8579`.

The [PCM probe](../win9/check_vorbis.cpp) passed all ten mono and stereo comparisons, including 257-byte input reads and reassembly with 129-byte output buffers. It rejected null and invalid input on the rebuild. After a partial decode, forward seeks to granules 38,592 and 23,232 returned the same PCM as the corresponding full first reads. Generate the clips on the host with NumPy and SoundFile, setting `OUT` to private scratch.

```bash
PYTHONPATH=devtools/bytematch/bms/win9 python3 - "$OUT" <<'PY'
from check_vorbis import fixture
from pathlib import Path
import sys
out = Path(sys.argv[1])
seeks = [fixture(out / name, n) for n, name in enumerate(('mono.ogg', 'stereo.ogg'), 1)]
(out / 'seeks').write_text(' '.join(seeks) + '\n')
PY
```

In i386 Scout, work in that directory with retail and rebuilt modules available as `original.so` and `candidate.so`, respectively, and retail `libtier0.so` on `LD_LIBRARY_PATH`.

```bash
g++-4.8 -std=gnu++11 -O2 -DBMS_SCOUT_VORBIS -I/workspace/src/public \
  /workspace/src/devtools/bytematch/bms/win9/check_vorbis.cpp -ldl -o check_vorbis
./check_vorbis mono.ogg stereo.ogg $(cat seeks)
```

The Linux and win9 suites passed 16 and 43 tests. Preprocessing the decoder and probe with includes removed gave unchanged tokens for MSVC x86 and x64, ordinary Linux x86 and x64, and macOS Intel and arm64. No other platform builds or game sessions ran.

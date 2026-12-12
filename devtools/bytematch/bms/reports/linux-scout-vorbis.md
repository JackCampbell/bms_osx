# Scout i386 Vorbis for build 26713286

The [scoped link](linux-scout-vorbis.tsv) has 2,837 differing code bytes, down from 202,895 at `a37654c13`. Both code sections now contain 212,824 bytes. The full ledgers still describe the last complete build.

| Linked variant | Code size minus retail | Differing code bytes | Differing file bytes |
|---|---:|---:|---:|
| Control | -208 | 202,895 | 284,389 |
| Split after the first complete page | 0 | 2,838 | 44,412 |
| Inline reads, split after page submission, cache frames per block | 0 | 2,841 | 44,435 |
| First complete page split and explicit factory destructor | 0 | 2,837 | 44,412 |

GCC 4.8 inlines the checked first read and page extraction into the factory and shares the remaining parser through `InitFromFirstPage`. Declaring the factory destructor before the other methods puts it ahead of `DestroyMP3StreamDecoder` in the link. The factory grew from 123 to 257 bytes. Retail inlines more of the parser and uses 738 bytes. The later split placed `Decode` at retail's address but increased both difference counts. The selected version leaves the decoder loop and all error checks intact.

The link puts `CreateInterfaceInternal` at `0x7210`. Only eight code bytes differ at or beyond that address. They belong to calls to the PC thunk at `0x7201` (retail `0x7202`). All 177 named Xiph functions with nonzero sizes match in address, size and bytes. The other such function, `CreateInterface`, also matches. The staged archives lack retail's stock Ubuntu GCC 4.6.3 comment. The rebuild has 633 unwind entries against retail's 631, up from 632 in the control.

Of the 630 retail unwind ranges inside `.text`, 605 match in address, size and bytes, up from 21. Of 22 virtual slots, 12 match in address and 13 in body, up from 6 and 10. Each new set contains the entire control set. Both builds match the same 18 of 21 named object functions with target and literal checks enabled. The misses are `Decode`, `Init` and `CreateMP3StreamDecoder`. The retail unwind ranges end at `0x6e0b` for `Init` and `0x728e` for `CreateInterfaceInternal`. Correcting those two map lengths left all object results unchanged.

## Reproduction

The measurement checkout is `/Users/yashsingh/.t3/worktrees/source-engine/t3-bf8695d5-1cde885d36c41ca8`. Its private `obj_bms/vor` directory retains the input archives, build commands, linked variants, object results and traces. The control differs from the full ledger build only in the build ID and debug CRC. Its SHA-256 is `1dbf9b1b0c06bc2f93220c5b06b2b4fe21f8c53630750ceace65ae3bac0aa251` and its code SHA-256 is `4bb3341fb470627b28152ee5f99ccf8e63415599160766f5c11f2c4b29b6091c`. The final debug companion SHA-256 is `a4bcb4e30d1e7562b4446c0f79407b0614037f55d3b29a8377f4c8d3062f0511`. Both debug links passed the ID and CRC checks. A repeat compile and link reproduced the final files byte for byte.

Use the Scout `0.20221019.0` images, the Linux 27 fresh tier1 and tier0 inputs and the int23 Xiph install. Mount the source at `/workspace/src`, the input root at `/bms-ui`, and private output directories at `/workspace/game` and `/workspace/src/vaudio_vorbis`. Copy `VorbisStream.cpp` and `linux.mak.in` to the private project directory, naming the latter `vaudio_vorbis_linux32.mak`. Run each make goal separately there. Compile `obj_fresh/memoverride.o` and `obj_fresh/VorbisStream.o` in amd64 Scout with the i386 assembler on `COMPILER_PATH`. Link `all` in i386 Scout. Use the same procedure with both source files from `a37654c13` for the control.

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

The Linux and win9 suites passed 16 and 40 tests. Preprocessing the decoder and probe with includes removed gave unchanged tokens for MSVC x86 and x64, ordinary Linux x86 and x64, and macOS Intel and arm64. No other platform builds or game sessions ran.

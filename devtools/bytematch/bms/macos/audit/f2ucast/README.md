# Float to unsigned/narrow integer conversions: i386 vs arm64 audit (lane bms-r11-f2ucast)

Converting a float that is negative, NaN or out of range to an integer type is undefined in C++, and the two
targets really disagree:

| Conversion | Linux i386 (g++-4.8 `-msse -mfpmath=sse -ffast-math`) | macOS arm64 (Apple clang) |
|---|---|---|
| float → `unsigned int`/`size_t`/unsigned bit-field, negative | through a signed 64-bit `fistpll`, low bits kept (−1 → 0xFFFFFFFF) | `fcvtzu`: 0 |
| float → `unsigned char`/`short`, stored to memory | `cvttss2si` to int32, low bits stored (−1 → 255, 300 → 44) | `fcvtzs` to int32, `strb`/`strh`: same bytes |
| float → `unsigned char`/`short`, used as a wider value in the same function | the masked byte (255) | **not masked**: the int32 (−1, 300). Clang keeps the narrow type's range assumption (`AssertZext`), so array indices, sums, `/255.0f` and packed `Color`s see the raw value |
| float → int, \|x\| ≥ 2³¹ or ±inf | 0x80000000 | saturates (INT_MIN for −inf, INT_MAX for +inf) |
| float → int, NaN | 0x80000000 | 0 |

Files:

- `convsem.cpp`, `convuse.cpp`: host programs that show the table above. Build each one with both toolchains.
  The flags are in the lane report.
- `sitecheck.cpp`: the sites a sanitized game run hit, with the values seen at run time.
- `f2u.query`: clang-query matchers for every `CK_FloatingToIntegral` cast to an unsigned or 8/16-bit type.
- `scan.py <waf out dir> <out.tsv>`: runs `f2u.query` over every TU in `compile_commands.json`.
- `run.py`, `fc_*.cfg`: background game runs of a `--sanitize=float-cast-overflow` build through `launch.sh`.
  Each run collects the UBSan logs.

Sanitizer build (private out dir; Darwin-only flags):

```sh
WAFLOCK=.lock-waf-f2ucast-san python3 waf configure --bms-arch=arm64 --sanitize=float-cast-overflow --out=<dir> ...
WAFLOCK=.lock-waf-f2ucast-san python3 waf build -j4
cp "$(clang -print-resource-dir)/lib/darwin/libclang_rt.ubsan_osx_dynamic.dylib" <dir>/game/bin/   # so stage.py bundles it
python3 devtools/bytematch/bms/macos/build/stage.py --arch arm64 <dir> <stage parent>
```

Results and the per-site table: `/Volumes/Storage/sco/bms-survey/lane-bms-r11-f2ucast.md`.

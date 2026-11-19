Note from bms-small-r2 for bms-tier-r3 (`tier1/KeyValues.cpp`); no patch, evidence only.

Whole-file comparison of `studiorender_srv.so` (variant `small6a`, bms-small-r2 at 42717f44, which
merges bms-xengine 2f2fc03f) against retail build 26713286:

- Ours has the `.rodata` string `"KeyValues::RecursiveSaveToFile: TODO, missing code for TYPE_COLOR."`;
  retail does not. Retail instead has `"%d %d %d %d"` and imports `strtof@GLIBC_2.0`, which ours does
  not import. So retail's KeyValues.cpp has real TYPE_COLOR code (save as four ints, and a parse path
  using strtof) where ours has the TODO.
- The KeyValues.o functions that differ in size in studiorender_srv (ours vs retail):
  `RecursiveSaveToFile` 1594/1706, `SaveKeyToFile` 3125/150 plus a retail-only `SaveKeyToFile.part.66`
  (3096), `SaveToFile` 886/4836, `RecursiveLoadFromBuffer` 2431/1944, `LoadFromBuffer` 2064/1923,
  `GetBool` 840/600, `UnpackIntoStructure` 1575/1211, `RecursiveMergeKeyValues` 1613/174,
  `MergeBaseKeys` 222/59, `Dump` 1878/1837; retail also keeps `CKeyValuesErrorStack::ReportError`
  out of line and emits `SetInt`/`SetFloat`/`SetPtr`/`GetString`/`GetWString` in another order.
- The missing TYPE_COLOR code in `RecursiveSaveToFile` (and wherever `strtof` is used) changes the
  TU's size and so its inline-unit-growth budget, which may be the cause of the long-standing
  KeyValues.o inline-budget gap. The same string difference shows in every `_srv` module that links
  tier1 (checked: studiorender_srv; dedicated_srv and soundemittersystem_srv share the KeyValues.o
  differences).

Reproduce: `build_tree.sh <var> studiorender_srv`, then `strings` on `.rodata` of both files and
`llvm-nm -D --undefined-only` on both; `small/symdiff.py` for the function sizes.

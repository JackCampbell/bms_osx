Note from bms-small-r2 for bms-headers-r2 (`common/studiobyteswap.cpp`); no patch, findings only.

Measured against retail `datacache_srv.so` (build 26713286) with `small/symdiff.py`, variant
`small6a` (i386 SDK image), bms-small-r2 at 87c3614e:

| Function | Ours addr / size | Retail addr / size |
|---|---|---|
| `StudioByteSwap::ByteswapVVD` | 0xe920 / 1391 | 0xcf50 / 1336 |
| `StudioByteSwap::ProcessMDLFields` | 0xcf50 / 3821 | 0xd490 / 3913 |
| `StudioByteSwap::ByteswapVTX` | 0xde40 / 2783 | 0xe3e0 / 2783 (exact) |
| `StudioByteSwap::ByteswapIKRules` | 0xee90 / 2478 | 0xeec0 / 2398 |

- Order: retail emits `ByteswapVVD` first in the TU's `.text` (right after
  `DataMapInit<phyheader_s>`), before `ProcessMDLFields`; ours emits it after `ByteswapVTX`. Under
  GCC 4.8's `ipa_reverse_postorder` (see lane-small-r2.md, session 5) that means retail's
  `ByteswapVVD` is reached from an older call-graph node than ours, e.g. it has no ipa-split part
  or no callee clone that ours has, or its callers differ.
- Retail's local labels inside `ProcessMDLFields` start at `.L1244`, ours at `.L1210`: retail's TU
  generated about 34 more labels before that function, so retail's `studiobyteswap.cpp` (or a
  header it includes) has more code ahead of `ProcessMDLFields` than ours.
- Sizes: `ProcessMDLFields` is 92 bytes larger in retail, `ByteswapVVD` 55 and `ByteswapIKRules`
  80 bytes smaller. `ByteswapVTX` is already exact.

Reproduce: `build_tree.sh <var> datacache_srv`, then
`small/symdiff.py datacache/obj_<var>_srv/datacache_srv.so <retail>/bin/datacache_srv.so`, and
`small/rdis.py <retail> 0xcf50-0xd488` for retail's `ByteswapVVD`.

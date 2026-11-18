# Request from bms-dedicated: newer CStringPool (owner: bms-tier)

Patch: `dedicated-stringpool.patch` (`public/tier1/stringpool.h`, `tier1/stringpool.cpp`).

filesystem_stdio.so 0x86100 (`CStringPool` constructor; the map calls it `C1Ev`, but it takes an
argument) builds a 0x24-byte tree: less func chosen by the argument (0 -> `StrLess`, the
`V_stricmp` one at 0x86080; non-zero -> a `strcmp` comparator at 0x860c0), then an int-indexed
`CUtlRBTree` (256 nodes of 0x14 bytes allocated up front = 0x1400, grow size 32; root, first-free
and last-alloc are 32-bit -1). `CFileTracker2`'s constructor passes 0 explicitly. The patch adds
`StringPoolCase_t` with a defaulted constructor argument and makes `CStrSet` int-indexed.

Effect: filesystem_stdio.so first-party filesystem code 554 -> 602 retail functions exact (every
`CFileTracker2` member shifts by 8 bytes without it, and with it `CBaseFileSystem::m_FileNames`
and later members). No change in dedicated_srv.so (its CFileTracker2 is the DEDICATED stub).
The name of the strcmp comparator is not known (`StrLessCaseSensitive` is a placeholder).

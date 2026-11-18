# Request from bms-dedicated: build with -std=gnu++0x (owner: bms-build)

`devtools/makefile_base_posix.mak` sets `BASE_CXXFLAGS = -std=c++11`. Retail was built with a GNU
dialect (`-std=gnu++0x` or `-std=gnu++11`; the two give identical code).

Evidence: under strict `-std=c++11` GCC does not treat `stpcpy` as an implicit builtin, so its
strlen pass cannot fuse `strcpy(dst, src); strlen(dst)` into `__stpcpy_chk`. Retail does exactly that,
for example in `UTIL_GetBaseDir` (dedicated_srv.so 0x752bb `call __stpcpy_chk`), and
`CTextConsoleUnix::Init` / `editline_threadproc` change the same way.

Measured on the 20 dedicated TUs (`tu_variants.sh`, all other flags r3): 1835 -> 1837 exact with no
regressions; with the full lane overlay the retail-side dedicated component goes from 118/124 to
123/124. The linux-elf survey saw +1 of 664 engine functions with `-std=gnu++0x`.

Local use without touching devtools/:
`MAKEVARS_EXTRA="BASE_CXXFLAGS=-std=gnu++0x" build_batch.sh <variant> ...`

The launchers depend on it entirely: `srcds_linux` `main` (944 bytes) and `bms_linux` `main` (359)
miss under `-std=c++11` (970 and 321 bytes compiled) and are byte-exact under `-std=gnu++0x`.
One function regresses in dedicated_srv.so (`CFileHandle::Read`: GCC now inlines
`CMemoryFileHandle::Read`, which retail calls out of line).

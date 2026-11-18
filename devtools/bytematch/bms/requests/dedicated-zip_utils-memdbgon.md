# Request from bms-dedicated: public/zip_utils.cpp without tier0/memdbgon.h (owner: bms-headers)

Patch: `dedicated-zip_utils-memdbgon.patch`. Retail `zip_utils.cpp` calls `malloc`/`free` through
the PLT (e.g. `CZipFile::CZipEntry::CZipEntry(const CZipEntry&)` at dedicated_srv.so 0x6ddb0 calls
`malloc@plt`); the leak includes `tier0/memdbgon.h`, which turns them into inline
`g_pMemAlloc->Alloc/Free` calls. Dropping the include: 14 more exact functions in dedicated_srv.so
(zip_utils.o 54 -> 68 of 70 named). Check filesystem_stdio.so, engine and the tools that link it.

The patch also adds the `Warning("AddFileToZip(%s, %s) failed! %s not found.\n", ...)` that retail
`CZipFile::AddFileToZip` (0x71e20) and the inlined copy in `CZip::AddFileToZip` (0x71f50) print when
`fopen` fails: 2 more exact functions.

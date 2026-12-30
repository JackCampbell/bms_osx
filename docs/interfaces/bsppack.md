# bsppack

Interfaces provided by `bsppack.dll` on Windows and `bsppack.so` on Linux. [Back to the index](README.md).

## IBSPPack

- **Version name:** `IBSPPACK004`
- **Declared in:** [public/ibsppack.h](../../public/ibsppack.h#L20)
- **Provided by:** `CBSPPack` in [utils/bsppack/bsppack.cpp](../../utils/bsppack/bsppack.cpp#L111)
- **Version name in the SP SDK:** `IBSPPACK003`, which Black Mesa does not have

| # | Function | Notes |
|--:|---|---|
| 0 | `void LoadBSPFile( IFileSystem *pFileSystem, char *filename )` |  |
| 1 | `void WriteBSPFile( char *filename )` |  |
| 2 | `void ClearPackFile( void )` |  |
| 3 | `void AddFileToPack( const char *relativename, const char *fullpath )` |  |
| 4 | `void AddBufferToPack( const char *relativename, void *data, int length, bool bTextMode )` |  |
| 5 | `void SetHDRMode( bool bHDR )` |  |
| 6 | `bool SwapBSPFile( IFileSystem *pFileSystem, const char *filename, const char *swapFilename, bool bSwapOnLoad, VTFConvertFunc_t pVTFConvertFunc, VHVFixupFunc_t pVHVFixupFunc, CompressFunc_t pCompressFunc )` |  |
| 7 | `bool RepackBSP( CUtlBuffer &inputBuffer, CUtlBuffer &outputBuffer, eRepackBSPFlags repackFlags )` | **Not in the SP SDK.** |
| 8 | `bool GetPakFileLump( IFileSystem *pFileSystem, const char *pBSPFilename, void **pPakData, int *pPakSize )` | used to get/set the pak file from a BSP |
| 9 | `bool SetPakFileLump( IFileSystem *pFileSystem, const char *pBSPFilename, const char *pNewFilename, void *pPakData, int pakSize )` |  |
| 10 | `bool GetBSPDependants( IFileSystem *pFileSystem, const char *pBSPFilename, CUtlVector< CUtlString > *pList )` | populates list of files that bsp owns, i.e. world/cubmap materials, statis props, etc |

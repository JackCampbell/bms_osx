# Request from bms-dedicated: IFileSystem VPK slots

Patch: `dedicated-ifilesystem-vpk.patch` (owner: bms-headers; `public/filesystem.h`,
`public/filesystem_passthru.h`). Apply after `dedicated-appsystem-csgo.patch`: the pass-through part
also forwards the three new `IAppSystem` methods.

Evidence (vtable of `CFileSystem_Stdio` in `dedicated_srv.so`): six slots follow
`InstallDirtyDiskReportFunc` and precede `CreateFileCache`:

    AddVPKFile(const char *, const char *, SearchPathAdd_t)
    RemoveVPKFile(const char *)
    MoveOrAddVPKFile(const char *, const char *, SearchPathAdd_t)
    GetVPKFileNames(CUtlVector<CUtlString> &)
    FindFileAbsoluteList(CUtlVector<CUtlString> &, const char *pWildCard, const char *pPathID)
    RegisterVPKWithFileTracker(CPackedStore *)

All return void (no result register set before any return). Without them every `CBaseFileSystem`
virtual after slot 105 is called 0x18 bytes too low, and the secondary `IBaseFileSystem` vtable
starts at +0x26c instead of +0x284.

The implementations are in `filesystem/basefilesystem.cpp` (bms-dedicated); all six are
byte-exact in dedicated_srv.so with both request patches applied.

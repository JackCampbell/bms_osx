# bugreporter_filequeue

Interfaces provided by `bugreporter_filequeue.dll` on Windows and `bugreporter_filequeue.so` on Linux. [Back to the index](README.md).

## IBugReporter

- **Version name:** `BugReporter004`
- **Declared in:** [common/bugreporter/bugreporter.h](../../common/bugreporter/bugreporter.h#L15)
- **Provided by:** `CBugReporter` in [utils/bugreporter_filequeue/bugreporter.cpp](../../utils/bugreporter_filequeue/bugreporter.cpp#L922)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool Init( CreateInterfaceFn engineFactory )` |  |
| 3 | 2 | `void Shutdown()` |  |
| 4 | 3 | `bool IsPublicUI()` |  |
| 5 | 4 | `char const *GetUserName()` |  |
| 6 | 5 | `char const *GetUserName_Display()` |  |
| 7 | 6 | `int GetNameCount()` |  |
| 8 | 7 | `char const *GetName( int index )` |  |
| 9 | 8 | `int GetDisplayNameCount()` |  |
| 10 | 9 | `char const *GetDisplayName( int index )` |  |
| 11 | 10 | `char const *GetDisplayNameForUserName( char const *username )` |  |
| 12 | 11 | `char const *GetUserNameForDisplayName( char const *display )` |  |
| 13 | 12 | `int GetSeverityCount()` |  |
| 14 | 13 | `char const *GetSeverity( int index )` |  |
| 15 | 14 | `int GetPriorityCount()` |  |
| 16 | 15 | `char const *GetPriority( int index )` |  |
| 17 | 16 | `int GetAreaCount()` |  |
| 18 | 17 | `char const *GetArea( int index )` |  |
| 19 | 18 | `int GetAreaMapCount()` |  |
| 20 | 19 | `char const *GetAreaMap( int index )` |  |
| 21 | 20 | `int GetMapNumberCount()` |  |
| 22 | 21 | `char const *GetMapNumber( int index )` |  |
| 23 | 22 | `int GetReportTypeCount()` |  |
| 24 | 23 | `char const *GetReportType( int index )` |  |
| 25 | 24 | `char const *GetRepositoryURL( void )` |  |
| 26 | 25 | `char const *GetSubmissionURL( void )` |  |
| 27 | 26 | `int GetLevelCount(int area)` |  |
| 28 | 27 | `char const *GetLevel(int area, int index )` |  |
| 29 | 28 | `void StartNewBugReport()` | Submission API |
| 30 | 29 | `void CancelNewBugReport()` |  |
| 31 | 30 | `bool CommitBugReport( int& bugSubmissionId )` |  |
| 32 | 31 | `void SetTitle( char const *title )` |  |
| 33 | 32 | `void SetDescription( char const *description )` |  |
| 34 | 33 | `void SetSubmitter( char const *username = 0 )` | NULL for current user |
| 35 | 34 | `void SetOwner( char const *username )` |  |
| 36 | 35 | `void SetSeverity( char const *severity )` |  |
| 37 | 36 | `void SetPriority( char const *priority )` |  |
| 38 | 37 | `void SetArea( char const *area )` |  |
| 39 | 38 | `void SetMapNumber( char const *area )` |  |
| 40 | 39 | `void SetReportType( char const *reporttype )` |  |
| 41 | 40 | `void SetLevel( char const *levelnamne )` |  |
| 42 | 41 | `void SetPosition( char const *position )` |  |
| 43 | 42 | `void SetOrientation( char const *pitch_yaw_roll )` |  |
| 44 | 43 | `void SetBuildNumber( char const *build_num )` |  |
| 45 | 44 | `void SetScreenShot( char const *screenshot_unc_address )` |  |
| 46 | 45 | `void SetSaveGame( char const *savegame_unc_address )` |  |
| 47 | 46 | `void SetBSPName( char const *bsp_unc_address )` |  |
| 48 | 47 | `void SetVMFName( char const *vmf_unc_address )` |  |
| 49 | 48 | `void AddIncludedFile( char const *filename )` |  |
| 50 | 49 | `void ResetIncludedFiles()` |  |
| 51 | 50 | `void SetZipAttachmentName( char const *zipfilename )` |  |
| 52 | 51 | `void SetDriverInfo( char const *info )` |  |
| 53 | 52 | `void SetMiscInfo( char const *info )` |  |
| 54 | 53 | `void SetCSERAddress( const struct netadr_s& adr )` |  |
| 55 | 54 | `void SetExeName( char const *exename )` |  |
| 56 | 55 | `void SetGameDirectory( char const *gamedir )` |  |
| 57 | 56 | `void SetRAM( int ram )` |  |
| 58 | 57 | `void SetCPU( int cpu )` |  |
| 59 | 58 | `void SetProcessor( char const *processor )` |  |
| 60 | 59 | `void SetDXVersion( unsigned int high, unsigned int low, unsigned int vendor, unsigned int device )` |  |
| 61 | 60 | `void SetOSVersion( char const *osversion )` |  |
| 62 | 61 | `void SetSteamUserID( void *steamid, int idsize )` |  |

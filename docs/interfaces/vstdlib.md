# vstdlib

Interfaces provided by `vstdlib.dll` on Windows and `libvstdlib.so` on Linux. [Back to the index](README.md).

## ICvar

DLL interface to ConVars/ConCommands

- **Version name:** `VEngineCvar004`
- **Declared in:** [public/icvar.h](../../public/icvar.h#L56)
- **Provided by:** `CCvar` in [vstdlib/cvar.cpp](../../vstdlib/cvar.cpp#L210)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `CVarDLLIdentifier_t AllocateDLLIdentifier()` |  |
| 9 | 9 | `void RegisterConCommand( ConCommandBase *pCommandBase )` | Register, unregister commands |
| 10 | 10 | `void UnregisterConCommand( ConCommandBase *pCommandBase )` |  |
| 11 | 11 | `void UnregisterConCommands( CVarDLLIdentifier_t id )` |  |
| 12 | 12 | `const char* GetCommandLineValue( const char *pVariableName )` | If there is a +&lt;varname> &lt;value> on the command line, this returns the value. Otherwise, it returns NULL. |
| 13 | 14 | `ConCommandBase *FindCommandBase( const char *name )` | Try to find the cvar pointer by name |
| 14 | 13 | `const ConCommandBase *FindCommandBase( const char *name ) const` |  |
| 15 | 16 | `ConVar *FindVar ( const char *var_name )` |  |
| 16 | 15 | `const ConVar *FindVar ( const char *var_name ) const` |  |
| 17 | 18 | `ConCommand *FindCommand( const char *name )` |  |
| 18 | 17 | `const ConCommand *FindCommand( const char *name ) const` |  |
| 19 | 20 | `ConCommandBase *GetCommands( void )` | Get first ConCommandBase to allow iteration |
| 20 | 19 | `const ConCommandBase *GetCommands( void ) const` |  |
| 21 | 21 | `void InstallGlobalChangeCallback( FnChangeCallback_t callback )` | Install a global change callback (to be called when any convar changes) |
| 22 | 22 | `void RemoveGlobalChangeCallback( FnChangeCallback_t callback )` |  |
| 23 | 23 | `void CallGlobalChangeCallbacks( ConVar *var, const char *pOldString, float flOldValue )` |  |
| 24 | 24 | `void InstallConsoleDisplayFunc( IConsoleDisplayFunc* pDisplayFunc )` | Install a console printer |
| 25 | 25 | `void RemoveConsoleDisplayFunc( IConsoleDisplayFunc* pDisplayFunc )` |  |
| 26 | 26 | `void ConsoleColorPrintf( const Color& clr, PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 3, 4 )` |  |
| 27 | 27 | `void ConsolePrintf( PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 2, 3 )` |  |
| 28 | 28 | `void ConsoleDPrintf( PRINTF_FORMAT_STRING const char *pFormat, ... ) const FMTFUNCTION( 2, 3 )` |  |
| 29 | 29 | `void RevertFlaggedConVars( int nFlag )` | Reverts cvars which contain a specific flag |
| 30 | 30 | `void InstallCVarQuery( ICvarQuery *pQuery )` | Method allowing the engine ICvarQuery interface to take over A little hacky, owing to the fact the engine is loaded well after ICVar, so we can't use the standard connect pattern |
| 31 | 31 | `bool IsMaterialThreadSetAllowed( ) const` |  |
| 32 | 35 | `void QueueMaterialThreadSetValue( ConVar *pConVar, const char *pValue )` |  |
| 33 | 34 | `void QueueMaterialThreadSetValue( ConVar *pConVar, int nValue )` |  |
| 34 | 33 | `void QueueMaterialThreadSetValue( ConVar *pConVar, float flValue )` |  |
| 35 | 32 | `void QueueMaterialThreadSetValue( ConVar *pConVar, const Vector &vecValue )` | **Changed for Black Mesa.** |
| 36 | 36 | `bool HasQueuedMaterialThreadConVarSets() const` |  |
| 37 | 37 | `int ProcessQueuedMaterialThreadConVarSets()` |  |
| 38 | 38 | `ICVarIteratorInternal *FactoryInternalIterator( void )` |  |

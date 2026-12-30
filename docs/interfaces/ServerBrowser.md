# ServerBrowser

Interfaces provided by `ServerBrowser.dll` on Windows and `ServerBrowser.so` on Linux. [Back to the index](README.md).

## IServerBrowser

Interface to server browser module

- **Version name:** `ServerBrowser005`
- **Declared in:** [common/ServerBrowser/IServerBrowser.h](../../common/ServerBrowser/IServerBrowser.h#L19)
- **Provided by:** `CServerBrowser` in [serverbrowser/ServerBrowser.cpp](../../serverbrowser/ServerBrowser.cpp#L12)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Activate()` |  |
| 1 | 2 | `bool JoinGame( uint32 unGameIP, uint16 usGamePort, const char *pszConnectCode )` | joins a game directly |
| 2 | 1 | `bool JoinGame( uint64 ulSteamIDFriend, const char *pszConnectCode )` | joins a specified game - game info dialog will only be opened if the server is fully or passworded |
| 3 | 3 | `bool OpenGameInfoDialog( uint64 ulSteamIDFriend, const char *pszConnectCode )` | opens a game info dialog to watch the specified server; associated with the friend 'userName' |
| 4 | 4 | `void CloseGameInfoDialog( uint64 ulSteamIDFriend )` | forces the game info dialog closed |
| 5 | 5 | `void CloseAllGameInfoDialogs()` | closes all the game info dialogs |
| 6 | 6 | `const char *GetMapFriendlyNameAndGameType( const char *pszMapName, char *szFriendlyMapName, int cchFriendlyName )` | Given a map name, strips off some stuff and returns the "friendly" name of the map. Returns the cleaned out map name into the caller's buffer, and returns the friendly game type name. |
| 7 | 7 | `void SetWorkshopEnabled( bool bManaged )` | Enable filtering of workshop maps, requires the game/tool loading us to feed subscription data. This is a slightly ugly workaround to TF2 not yet having native workshop UI in quickplay, once that is in place this should either be stripped back out or expanded to be directly aware of the steam workshop without being managed. |
| 8 | 8 | `void AddWorkshopSubscribedMap( const char *pszMapName )` |  |
| 9 | 9 | `void RemoveWorkshopSubscribedMap( const char *pszMapName )` |  |

## IVGuiModule

Standard interface to loading vgui modules

- **Version name:** `VGuiModuleServerBrowser001`
- **Declared in:** [common/IVguiModule.h](../../common/IVguiModule.h#L20)
- **Provided by:** `CServerBrowser` in [serverbrowser/ServerBrowser.cpp](../../serverbrowser/ServerBrowser.cpp#L13)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool Initialize(CreateInterfaceFn *vguiFactories, int factoryCount)` |  |
| 3 | 2 | `bool PostInitialize(CreateInterfaceFn *modules, int factoryCount)` | called after all the modules have been initialized modules should use this time to link to all the other module interfaces |
| 4 | 3 | `bool Activate()` | called when the module is selected from the menu or otherwise activated |
| 5 | 4 | `bool IsValid()` | returns true if the module is successfully initialized and available |
| 6 | 5 | `void Deactivate()` | requests that the UI is temporarily disabled and all data files saved |
| 7 | 6 | `void Reactivate()` | restart from a Deactivate() |
| 8 | 7 | `void Shutdown()` | called when the module is about to be shutdown |
| 9 | 8 | `vgui::VPANEL GetPanel()` | returns a handle to the main module panel |
| 10 | 9 | `void SetParent(vgui::VPANEL parent)` | sets the parent of the main module panel |

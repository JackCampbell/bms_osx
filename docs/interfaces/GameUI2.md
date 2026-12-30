# GameUI2

Interfaces provided by `GameUI2.dll` on Windows and `GameUI2.so` on Linux. [Back to the index](README.md).

## IGameConsole

interface to game/dev console

- **Version name:** `GameConsole004`
- **Declared in:** [common/GameUI/IGameConsole.h](../../common/GameUI/IGameConsole.h#L19)
- **Provided by:** `CGameConsole` in [gameui2/GameConsole.cpp](../../gameui2/GameConsole.cpp#L33)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void Activate()` |  |
| 3 | 2 | `void Initialize()` |  |
| 4 | 3 | `void Hide()` | hides the console |
| 5 | 4 | `void Clear()` | clears the console |
| 6 | 5 | `bool IsConsoleVisible()` | return true if the console has focus |
| 7 | 6 | `void SetParent( intp parent )` | a VPANEL |

## IGameUI

contains all the functions that the GameUI dll exports

- **Version name:** `GameUI011`
- **Declared in:** [common/GameUI/IGameUI.h](../../common/GameUI/IGameUI.h#L44)
- **Provided by:** `CGameUI` in [gameui2/GameUI_Interface.cpp](../../gameui2/GameUI_Interface.cpp#L85)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IGameUI()` |  |
| 2 | 1 | `void Initialize( CreateInterfaceFn appFactory )` | initialization/shutdown |
| 3 | 2 | `void PostInit()` |  |
| 4 | 3 | `void Connect( CreateInterfaceFn gameFactory )` | connect to other interfaces at the same level (gameui.dll/server.dll/client.dll) |
| 5 | 4 | `void Start()` |  |
| 6 | 5 | `void Shutdown()` |  |
| 7 | 6 | `void RunFrame()` |  |
| 8 | 7 | `void OnGameUIActivated()` | notifications |
| 9 | 8 | `void OnGameUIHidden()` |  |
| 10 | 9 | `void OLD_OnConnectToServer(const char *game, int IP, int port)` | OLD: Use OnConnectToServer2 |
| 11 | 10 | `void OnDisconnectFromServer_OLD( uint8 eSteamLoginFailure, const char *username )` |  |
| 12 | 11 | `void OnLevelLoadingStarted( const char *levelName, bool bLocalServer, bool bShowProgressDialog )` | **Changed for Black Mesa.** |
| 13 | 12 | `void OnLevelLoadingFinished(bool bError, const char *failureReason, const char *extendedReason)` |  |
| 14 | 13 | `bool UpdateProgressBar(float progress, const char *statusText)` | level loading progress, returns true if the screen needs updating |
| 15 | 14 | `bool SetShowProgressText( bool show )` | Shows progress desc, returns previous setting... (used with custom progress bars ) |
| 16 | 15 | `void ShowNewGameDialog( int chapter )` | !!!!!!!!!members added after "GameUI011" initial release!!!!!!!!!!!!!!!!!!! |
| 17 | 16 | `void SessionNotification( const int notification, const int param = 0 )` | Xbox 360 |
| 18 | 17 | `void SystemNotification( const int notification )` |  |
| 19 | 18 | `void ShowMessageDialog( const uint nType, vgui::Panel *pOwner )` |  |
| 20 | 19 | `void UpdatePlayerInfo( uint64 nPlayerId, const char *pName, int nTeam, byte cVoiceState, int nPlayersNeeded, bool bHost )` |  |
| 21 | 20 | `void SessionSearchResult( int searchIdx, void *pHostData, XSESSION_SEARCHRESULT *pResult, int ping )` |  |
| 22 | 21 | `void OnCreditsFinished( void )` |  |
| 23 | 22 | `void SetLoadingBackgroundDialog( vgui::VPANEL panel )` | inserts specified panel as background for level load dialog |
| 24 | 23 | `void BonusMapUnlock( const char *pchFileName = NULL, const char *pchMapName = NULL )` | Bonus maps interfaces |
| 25 | 24 | `void BonusMapComplete( const char *pchFileName = NULL, const char *pchMapName = NULL )` |  |
| 26 | 25 | `void BonusMapChallengeUpdate( const char *pchFileName, const char *pchMapName, const char *pchChallengeName, int iBest )` |  |
| 27 | 26 | `void BonusMapChallengeNames( char *pchFileName, char *pchMapName, char *pchChallengeName )` |  |
| 28 | 27 | `void BonusMapChallengeObjectives( int &iBronze, int &iSilver, int &iGold )` |  |
| 29 | 28 | `void BonusMapDatabaseSave( void )` |  |
| 30 | 29 | `int BonusMapNumAdvancedCompleted( void )` |  |
| 31 | 30 | `void BonusMapNumMedals( int piNumMedals[ 3 ] )` |  |
| 32 | 31 | `void OnConnectToServer2(const char *game, int IP, int connectionPort, int queryPort)` |  |
| 33 | 32 | `bool ValidateStorageDevice( int *pStorageDeviceValidated )` | X360 Storage device validation: returns true right away if storage device has been previously selected. otherwise returns false and will set the variable pointed by pStorageDeviceValidated to 1 once the storage device is selected by user. |
| 34 | 33 | `void SetProgressOnStart()` |  |
| 35 | 34 | `void OnDisconnectFromServer( uint8 eSteamLoginFailure )` |  |
| 36 | 35 | `void OnConfirmQuit( void )` |  |
| 37 | 36 | `bool IsMainMenuVisible( void )` |  |
| 38 | 37 | `void SetMainMenuOverride( vgui::VPANEL panel )` | Client DLL is providing us with a panel that it wants to replace the main menu with |
| 39 | 38 | `void SendMainMenuCommand( const char *pszCommand )` | Client DLL is telling us that a main menu command was issued, probably from its custom main menu panel |

## IRunGameEngine

Interface to running the game engine

- **Version name:** `RunGameEngine005`
- **Declared in:** [common/IRunGameEngine.h](../../common/IRunGameEngine.h#L22)
- **Provided by:** `CRunGameEngine` in [gameui2/RunGameEngine.cpp](../../gameui2/RunGameEngine.cpp#L153)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `bool IsRunning()` |  |
| 3 | 2 | `bool AddTextCommand(const char *text)` | Adds text to the engine command buffer. Only works if IsRunning() returns true on success, false on failure |
| 4 | 4 | `bool RunEngine(const char *gameDir, const char *commandLineParams)` | runs the engine with the specified command line parameters. Only works if !IsRunning() returns true on success, false on failure |
| 5 | 5 | `bool IsInGame()` | returns true if the player is currently connected to a game server |
| 6 | 6 | `bool GetGameInfo(char *infoBuffer, int bufferSize)` | gets information about the server the engine is currently connected to returns true on success, false on failure |
| 7 | 7 | `void SetTrackerUserID(int trackerID, const char *trackerName)` | tells the engine our userID |
| 8 | 8 | `int GetPlayerCount()` | this next section could probably moved to another interface iterates users returns the number of user |
| 9 | 9 | `unsigned int GetPlayerFriendsID(int playerIndex)` | returns a playerID for a player playerIndex is in the range [0, GetPlayerCount) |
| 10 | 10 | `const char *GetPlayerName(int friendsID, char *name, int namelen)` | gets the in-game name of another user, returns NULL if that user doesn't exists |
| 11 | 11 | `const char *GetPlayerFriendsName(int friendsID, char *name, int namelen)` | gets the friends name of a player |
| 12 | 12 | `unsigned int GetEngineBuildNumber()` | returns the engine build number and mod version string for server versioning |
| 13 | 13 | `const char *GetProductVersionString()` |  |
| 14 | 14 | `bool RunEngine2(const char *gameDir, const char *commandLineParams, bool isSourceGame)` | new interface to RunEngine (done so we don't have to roll the interface version) |
| 15 | 3 | `ERunResult RunEngine( int iAppID, const char *gameDir, const char *commandLineParams )` |  |

## IVGuiModuleLoader

interface to accessing all loaded modules

- **Version name:** `VGuiModuleLoader003`
- **Declared in:** [common/IVGuiModuleLoader.h](../../common/IVGuiModuleLoader.h#L19)
- **Provided by:** `CVGuiSystemModuleLoader` in [gameui2/VGuiSystemModuleLoader.cpp](../../gameui2/VGuiSystemModuleLoader.cpp#L47)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `int GetModuleCount()` |  |
| 3 | 2 | `const char *GetModuleLabel(int moduleIndex)` |  |
| 4 | 3 | `CreateInterfaceFn GetModuleFactory(int moduleIndex)` |  |
| 5 | 5 | `bool ActivateModule(int moduleIndex)` |  |
| 6 | 4 | `bool ActivateModule(const char *moduleName)` |  |
| 7 | 6 | `void SetPlatformToRestart()` |  |

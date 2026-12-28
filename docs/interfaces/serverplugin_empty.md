# serverplugin_empty

Interfaces provided by `serverplugin_empty.dll` on Windows and `serverplugin_empty.so` on Linux. [Back to the index](README.md).

## IServerPluginCallbacks

callbacks the engine exposes to the 3rd party plugins (ala MetaMod)

- **Version name:** `ISERVERPLUGINCALLBACKS003`
- **Declared in:** [public/engine/iserverplugin.h](../../public/engine/iserverplugin.h#L54)
- **Provided by:** `CEmptyServerPlugin` in [utils/serverplugin_sample/serverplugin_empty.cpp](../../utils/serverplugin_sample/serverplugin_empty.cpp#L110)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Load( CreateInterfaceFn interfaceFactory, CreateInterfaceFn gameServerFactory )` |  |
| 1 | `void Unload( void )` | Called when the plugin should be shutdown |
| 2 | `void Pause( void )` | called when a plugins execution is stopped but the plugin is not unloaded |
| 3 | `void UnPause( void )` | called when a plugin should start executing again (sometime after a Pause() call) |
| 4 | `const char *GetPluginDescription( void )` | Returns string describing current plugin. e.g., Admin-Mod. |
| 5 | `void LevelInit( char const *pMapName )` | Called any time a new level is started (after GameInit() also on level transitions within a game) |
| 6 | `void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )` | The server is about to activate |
| 7 | `void GameFrame( bool simulating )` | The server should run physics/think on all edicts |
| 8 | `void LevelShutdown( void )` | Called when a level is shutdown (including changing levels) |
| 9 | `void ClientActive( edict_t *pEntity )` | Client is going active |
| 10 | `void ClientDisconnect( edict_t *pEntity )` | Client is disconnecting from server |
| 11 | `void ClientPutInServer( edict_t *pEntity, char const *playername )` | Client is connected and should be put in the game |
| 12 | `void SetCommandClient( int index )` | Sets the client index for the client who typed the command into their console |
| 13 | `void ClientSettingsChanged( edict_t *pEdict )` | A player changed one/several replicated cvars (name etc) |
| 14 | `PLUGIN_RESULT ClientConnect( bool *bAllowConnect, edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen )` | Client is connecting to server ( set retVal to false to reject the connection ) You can specify a rejection message by writing it into reject |
| 15 | `PLUGIN_RESULT ClientCommand( edict_t *pEntity, const CCommand &args )` | The client has typed a command at the console |
| 16 | `PLUGIN_RESULT NetworkIDValidated( const char *pszUserName, const char *pszNetworkID )` | A user has had their network id setup and validated |
| 17 | `void OnQueryCvarValueFinished( QueryCvarCookie_t iCookie, edict_t *pPlayerEntity, EQueryCvarValueStatus eStatus, const char *pCvarName, const char *pCvarValue )` | This is called when a query from IServerPluginHelpers::StartQueryCvarValue is finished. iCookie is the value returned by IServerPluginHelpers::StartQueryCvarValue. Added with version 2 of the interface. |
| 18 | `void OnEdictAllocated( edict_t *edict )` | added with version 3 of the interface. |
| 19 | `void OnEdictFreed( const edict_t *edict )` |  |

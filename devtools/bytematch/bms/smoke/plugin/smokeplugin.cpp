// Server plugin for the Black Mesa dedicated-server smoke test.
//
//   smoke_bot_add [name]     create a bot through the game's BotManager001
//   smoke_as_bot <command>   run <command> as that bot (so ent_create etc. have
//                            a command client); needs sv_cheats 1 for cheats
//   smoke_frames <n> [tag]   print "SMOKE_FRAMES_DONE <tag> <n>" after n more
//                            server frames
//
// SDK 2013 tier1 supplies the ConCommand class (its vtable matches Black
// Mesa's slot for slot), but registration bypasses tier1: Black Mesa's ICvar
// derives from the CS:GO-era IAppSystem with three more virtuals, so SDK
// g_pCVar calls would land three slots early. ConVars are not used either,
// because Black Mesa's ConVar vtable is larger than SDK 2013's.

#include <stdlib.h>
#include "tier1/interface.h"
#include "tier1/convar.h"
#include "tier0/dbg.h"

struct edict_t;
class KeyValues;
class CCommand;

typedef enum { PLUGIN_CONTINUE = 0, PLUGIN_OVERRIDE, PLUGIN_STOP } PLUGIN_RESULT;
typedef int QueryCvarCookie_t;
typedef int EQueryCvarValueStatus;

// engine/iserverplugin.h, ISERVERPLUGINCALLBACKS003
class IServerPluginCallbacks
{
public:
	virtual bool Load( CreateInterfaceFn interfaceFactory, CreateInterfaceFn gameServerFactory ) = 0;
	virtual void Unload() = 0;
	virtual void Pause() = 0;
	virtual void UnPause() = 0;
	virtual const char *GetPluginDescription() = 0;
	virtual void LevelInit( char const *pMapName ) = 0;
	virtual void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax ) = 0;
	virtual void GameFrame( bool simulating ) = 0;
	virtual void LevelShutdown() = 0;
	virtual void ClientActive( edict_t *pEntity ) = 0;
	virtual void ClientDisconnect( edict_t *pEntity ) = 0;
	virtual void ClientPutInServer( edict_t *pEntity, char const *playername ) = 0;
	virtual void SetCommandClient( int index ) = 0;
	virtual void ClientSettingsChanged( edict_t *pEdict ) = 0;
	virtual PLUGIN_RESULT ClientConnect( bool *bAllowConnect, edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen ) = 0;
	virtual PLUGIN_RESULT ClientCommand( edict_t *pEntity, const CCommand &args ) = 0;
	virtual PLUGIN_RESULT NetworkIDValidated( const char *pszUserName, const char *pszNetworkID ) = 0;
	virtual void OnQueryCvarValueFinished( QueryCvarCookie_t iCookie, edict_t *pPlayerEntity, EQueryCvarValueStatus eStatus, const char *pCvarName, const char *pCvarValue ) = 0;
	virtual void OnEdictAllocated( edict_t *edict ) = 0;
	virtual void OnEdictFreed( const edict_t *edict ) = 0;
};

// engine/iserverplugin.h, ISERVERPLUGINHELPERS001
class IServerPluginHelpers
{
public:
	virtual void CreateMessage( edict_t *pEntity, int type, KeyValues *data, IServerPluginCallbacks *plugin ) = 0;
	virtual void ClientCommand( edict_t *pEntity, const char *cmd ) = 0;
};

// game/server/iplayerinfo.h, BotManager001
class IBotManager
{
public:
	virtual void *GetBotController( edict_t *pEdict ) = 0;
	virtual edict_t *CreateBot( const char *botname ) = 0;
};

// VEngineCvar004 as laid out by CCvar's vtable in Black Mesa's libvstdlib_srv.so.
class IBmsCvar
{
public:
	virtual bool Connect( CreateInterfaceFn factory ) = 0;
	virtual void Disconnect() = 0;
	virtual void *QueryInterface( const char *pInterfaceName ) = 0;
	virtual int Init() = 0;
	virtual void Shutdown() = 0;
	virtual const void *GetDependencies() = 0;
	virtual int GetTier() = 0;
	virtual void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName ) = 0;
	virtual int AllocateDLLIdentifier() = 0;
	virtual void RegisterConCommand( ConCommandBase *pCommandBase ) = 0;
	virtual void UnregisterConCommand( ConCommandBase *pCommandBase ) = 0;
};

static IBmsCvar *g_pBmsCvar;
static IServerPluginHelpers *g_pHelpers;
static IBotManager *g_pBotManager;
static edict_t *g_pBot;
static int g_nFramesLeft = -1;
static int g_nFramesAsked;
static char g_szFramesTag[64];

CON_COMMAND( smoke_bot_add, "smoke test: create a bot" )
{
	const char *name = args.ArgC() > 1 ? args[1] : "smokebot";
	if ( !g_pBotManager )
	{
		Msg( "SMOKE_BOT FAILED no BotManager001\n" );
		return;
	}
	g_pBot = g_pBotManager->CreateBot( name );
	Msg( "SMOKE_BOT %s %s\n", g_pBot ? "CREATED" : "FAILED", name );
}

CON_COMMAND( smoke_as_bot, "smoke test: run a command as the last smoke bot" )
{
	if ( !g_pBot )
	{
		Msg( "SMOKE_AS_BOT FAILED no bot\n" );
		return;
	}
	g_pHelpers->ClientCommand( g_pBot, args.ArgS() );
	Msg( "SMOKE_AS_BOT DONE %s\n", args.ArgS() );
}

CON_COMMAND( smoke_frames, "smoke test: report after n server frames" )
{
	g_nFramesAsked = args.ArgC() > 1 ? atoi( args[1] ) : 100;
	V_strncpy( g_szFramesTag, args.ArgC() > 2 ? args[2] : "-", sizeof( g_szFramesTag ) );
	g_nFramesLeft = g_nFramesAsked > 0 ? g_nFramesAsked : 1;
	Msg( "SMOKE_FRAMES_START %s %d\n", g_szFramesTag, g_nFramesAsked );
}

static ConCommand *const g_Commands[] = { &smoke_bot_add_command, &smoke_as_bot_command, &smoke_frames_command };

class CSmokePlugin : public IServerPluginCallbacks
{
public:
	bool Load( CreateInterfaceFn interfaceFactory, CreateInterfaceFn gameServerFactory )
	{
		g_pBmsCvar = (IBmsCvar *)interfaceFactory( "VEngineCvar004", NULL );
		g_pHelpers = (IServerPluginHelpers *)interfaceFactory( "ISERVERPLUGINHELPERS001", NULL );
		g_pBotManager = (IBotManager *)gameServerFactory( "BotManager001", NULL );
		if ( !g_pBmsCvar || !g_pHelpers )
		{
			Warning( "SMOKE_PLUGIN: missing interfaces (cvar %p helpers %p)\n", g_pBmsCvar, g_pHelpers );
			return false;
		}
		for ( size_t i = 0; i < sizeof( g_Commands ) / sizeof( g_Commands[0] ); i++ )
			g_pBmsCvar->RegisterConCommand( g_Commands[i] );
		Msg( "SMOKE_PLUGIN: loaded (botmanager %s)\n", g_pBotManager ? "yes" : "no" );
		return true;
	}
	void Unload()
	{
		for ( size_t i = 0; i < sizeof( g_Commands ) / sizeof( g_Commands[0] ); i++ )
			g_pBmsCvar->UnregisterConCommand( g_Commands[i] );
	}
	void Pause() {}
	void UnPause() {}
	const char *GetPluginDescription() { return "bms smoke test helper"; }
	void LevelInit( char const *pMapName ) { Msg( "SMOKE_PLUGIN: LevelInit %s\n", pMapName ); }
	void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )
	{
		Msg( "SMOKE_PLUGIN: ServerActivate edicts=%d maxclients=%d\n", edictCount, clientMax );
	}
	void GameFrame( bool simulating )
	{
		if ( g_nFramesLeft > 0 && --g_nFramesLeft == 0 )
		{
			g_nFramesLeft = -1;
			Msg( "SMOKE_FRAMES_DONE %s %d\n", g_szFramesTag, g_nFramesAsked );
		}
	}
	void LevelShutdown()
	{
		g_pBot = NULL;
		Msg( "SMOKE_PLUGIN: LevelShutdown\n" );
	}
	void ClientActive( edict_t *pEntity ) {}
	void ClientDisconnect( edict_t *pEntity )
	{
		if ( pEntity == g_pBot )
			g_pBot = NULL;
	}
	void ClientPutInServer( edict_t *pEntity, char const *playername ) {}
	void SetCommandClient( int index ) {}
	void ClientSettingsChanged( edict_t *pEdict ) {}
	PLUGIN_RESULT ClientConnect( bool *bAllowConnect, edict_t *pEntity, const char *pszName, const char *pszAddress, char *reject, int maxrejectlen ) { return PLUGIN_CONTINUE; }
	PLUGIN_RESULT ClientCommand( edict_t *pEntity, const CCommand &args ) { return PLUGIN_CONTINUE; }
	PLUGIN_RESULT NetworkIDValidated( const char *pszUserName, const char *pszNetworkID ) { return PLUGIN_CONTINUE; }
	void OnQueryCvarValueFinished( QueryCvarCookie_t iCookie, edict_t *pPlayerEntity, EQueryCvarValueStatus eStatus, const char *pCvarName, const char *pCvarValue ) {}
	void OnEdictAllocated( edict_t *edict ) {}
	void OnEdictFreed( const edict_t *edict ) {}
};

static CSmokePlugin g_SmokePlugin;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CSmokePlugin, IServerPluginCallbacks, "ISERVERPLUGINCALLBACKS003", g_SmokePlugin );

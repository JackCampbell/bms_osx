//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa client connection and game rules hooks called by the engine
//
//=============================================================================//

#include "cbase.h"
#include "bms_player.h"
#include "gamerules.h"
#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar coop;
extern ConVar teamplay;
extern bool g_fGameOver;

extern void Bot_RunAll();

void FinishSingleplayerClientPutInServer( CBlackMesaPlayer *pPlayer, bool bLoadGame )
{
	pPlayer->InitialSpawn();

	if ( !bLoadGame )
	{
		DispatchSpawn( pPlayer );
		pPlayer->Activate();
	}
}

void FinishMultiplayerClientPutInServer( CBlackMesaPlayer *pPlayer )
{
	bool bAllowed = engine->LockNetworkStringTables( false );
	pPlayer->InitialSpawn();
	pPlayer->Spawn();
	engine->LockNetworkStringTables( bAllowed );

	char sName[128];
	Q_strncpy( sName, pPlayer->GetPlayerName(), sizeof( sName ) );

	// First parse the name and remove any %'s
	for ( char *pApersand = sName; pApersand != NULL && *pApersand != 0; pApersand++ )
	{
		// Replace it with a space
		if ( *pApersand == '%' )
			*pApersand = ' ';
	}

	// notify other clients of player joining the game
	if ( !pPlayer->IsFakeClient() )
	{
		UTIL_ClientPrintAll( HUD_PRINTNOTIFY, "#Game_connected", sName[0] != 0 ? sName : "<unconnected>" );
	}
}

void ClientPutInServer( edict_t *pEdict, const char *playername )
{
	// Allocate a CBlackMesaPlayer for pev, and call spawn
	CBlackMesaPlayer *pPlayer = CBlackMesaPlayer::CreatePlayer( "player", pEdict );
	pPlayer->pl.netname = AllocPooledString( playername );
	pPlayer->SetPlayerName( playername );
}

void ClientActive( edict_t *pEdict, bool bLoadGame, bool bIsBot )
{
	CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( CBaseEntity::Instance( pEdict ) );

	if ( bIsBot )
	{
		pPlayer->AddFlag( FL_CLIENT | FL_FAKECLIENT );
	}

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
	{
		FinishMultiplayerClientPutInServer( pPlayer );
	}
	else
	{
		FinishSingleplayerClientPutInServer( pPlayer, bLoadGame );
	}
}

void ClientFullyConnect( edict_t *pEntity )
{
	CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( pEntity->GetIServerEntity()->GetBaseEntity() );
	if ( pPlayer )
	{
		pPlayer->OnFullyConnected();
	}
}

const char *GetGameDescription()
{
	if ( g_pGameRules ) // this function may be called before the world has spawned, and the game rules initialized
		return g_pGameRules->GetGameDescription();
	else
		return "Black Mesa";
}

void ClientGamePrecache( void )
{
}

void InitBodyQue()
{
}

void respawn( CBaseEntity *pEdict, bool fCopyCorpse )
{
	if ( gpGlobals->coop || gpGlobals->deathmatch )
	{
		if ( fCopyCorpse )
		{
			// make a copy of the dead body for appearances sake
			((CBasePlayer *)pEdict)->CreateCorpse();
		}

		// respawn player
		pEdict->Spawn();
	}
	else
	{
		// restart the entire server
		engine->ServerCommand( "reload\n" );
	}
}

void GameStartFrame( void )
{
	VPROF( "GameStartFrame()" );

	if ( g_fGameOver )
		return;

	gpGlobals->teamplay = ( teamplay.GetInt() != 0 );

	Bot_RunAll();
}

// Picks the game mode at map start: one player slot = singleplayer, then mp_coop 1, then mp_teamplay 1,
// else deathmatch
void InstallGameRules()
{
	if ( gpGlobals->maxClients == 1 )
	{
		CreateGameRulesObject( "CBM_SP_GameRules" );
	}
	else if ( coop.GetInt() )
	{
		CreateGameRulesObject( "CBM_MP_Coop_GameRules" );
	}
	else if ( teamplay.GetInt() )
	{
		CreateGameRulesObject( "CBM_MP_Teamplay_GameRules" );
	}
	else
	{
		CreateGameRulesObject( "CBM_MP_GameRules" );
	}
}

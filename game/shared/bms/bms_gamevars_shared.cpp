//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The console variables sv_always_run (singleplayer) and sv_show_enemy_hp
//
//=============================================================================//

#include "cbase.h"
#include "gamerules.h"

#ifdef CLIENT_DLL
#include "c_bms_player.h"
#else
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_always_run( "sv_always_run", "0", FCVAR_ARCHIVE | FCVAR_REPLICATED, "If set to 1, will force player to run all the time.",
	[]( IConVar *var, const char *pOldValue, float flOldValue )
	{
#ifndef CLIENT_DLL
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
			return;

		CBlackMesaPlayer *pPlayer = dynamic_cast< CBlackMesaPlayer * >( UTIL_GetLocalPlayer() );
		if ( !pPlayer )
			return;

		ConVarRef sv_always_run( "sv_always_run" );
		pPlayer->OnAutoRunChanged( sv_always_run.GetBool() );
#endif
	} );

ConVar sv_show_enemy_hp( "sv_show_enemy_hp", "0", FCVAR_NOTIFY | FCVAR_REPLICATED, "Allows players to see the hp of the enemy they are looking at" );

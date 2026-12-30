//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Test players for multiplayer (bot_add). They fill player slots, wander and can be made to fire, but they
//			don't fight. The NextBot zombies of co-op are something else (BotAI.cpp).
//
//=============================================================================//

#include "cbase.h"
#include "player.h"
#include "bms_player.h"
#include "in_buttons.h"
#include "movehelper_server.h"
#include "gameinterface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaBot;
void Bot_Think( CBlackMesaBot *pBot );

ConVar bot_forcefireweapon( "bot_forcefireweapon", "", 0, "Force bots with the specified weapon to fire." );
ConVar bot_forceattack2( "bot_forceattack2", "0", 0, "When firing, use attack2." );
ConVar bot_forceattackon( "bot_forceattackon", "0", 0, "When firing, don't tap fire, hold it down." );
ConVar bot_flipout( "bot_flipout", "0", 0, "When on, all bots fire their guns." );
// Nothing reads this.
ConVar bot_changeclass( "bot_changeclass", "0", 0, "Force all bots to change to the specified class." );
static ConVarRef bot_mimic( "bot_mimic", true );
ConVar bot_mimic_yaw_offset( "bot_mimic_yaw_offset", "0", 0, "Offsets the bot yaw." );

// Does nothing: Bot_HandleSendCmd only empties it.
ConVar bot_sendcmd( "bot_sendcmd", "", 0, "Forces bots to send the specified command." );

// Only works together with bot_mimic.
ConVar bot_crouch( "bot_crouch", "0", 0, "Bot crouches" );

ConVar bot_model( "bot_model", "models/player/mp_scientist_hev.mdl", 0 );
ConVar bot_freeze( "bot_freeze", "0", 0 );

static int g_CurBotNumber = 1;

// This is our bot class.
class CBlackMesaBot : public CBlackMesaPlayer
{
public:
	bool			m_bBackwards;

	float			m_flNextTurnTime;
	bool			m_bLastTurnToRight;

	float			m_flNextStrafeTime;
	float			m_flSideMove;

	QAngle			m_ForwardAngle;
	QAngle			m_LastAngles;
};

LINK_ENTITY_TO_CLASS( bms_bot, CBlackMesaBot );

class CBotManager
{
public:
	static CBasePlayer* ClientPutInServerOverride_Bot( edict_t *pEdict, const char *playername )
	{
		// This tells it which edict to use rather than creating a new one.
		CBasePlayer::s_PlayerEdict = pEdict;

		CBlackMesaBot *pPlayer = static_cast<CBlackMesaBot *>( CreateEntityByName( "bms_bot" ) );
		if ( pPlayer )
		{
			const char *pszModel = bot_model.GetString();

			char szModel[MAX_PATH];
			if ( !Q_strncmp( pszModel, "player/", 7 ) )
			{
				Q_snprintf( szModel, sizeof( szModel ), "models/%s", pszModel );
			}
			else if ( strncmp( pszModel, "models/", 7 ) )
			{
				Q_snprintf( szModel, sizeof( szModel ), "models/player/%s", pszModel );
			}
			else
			{
				strcpy( szModel, pszModel );
			}

			pPlayer->SetModel( szModel );
			pPlayer->SetPlayerName( playername );
		}

		return pPlayer;
	}
};

//-----------------------------------------------------------------------------
// Purpose: Create a new Bot and put it in the game.
// Output : Pointer to the new Bot, or NULL if there's no free clients.
//-----------------------------------------------------------------------------
CBasePlayer *BotPutInServer( bool bFrozen )
{
	char botname[ 64 ];
	Q_snprintf( botname, sizeof( botname ), "Bot%02i", g_CurBotNumber );

	// This trick lets us create a CBlackMesaBot for this client instead of the CBlackMesaPlayer
	// that we would normally get when ClientPutInServer is called.
	ClientPutInServerOverride( &CBotManager::ClientPutInServerOverride_Bot );
	edict_t *pEdict = engine->CreateFakeClient( botname );
	ClientPutInServerOverride( NULL );

	if ( !pEdict )
	{
		Msg( "Failed to create Bot.\n" );
		return NULL;
	}

	// Allocate a player entity for the bot, and call spawn
	CBlackMesaBot *pPlayer = ( (CBlackMesaBot *)CBaseEntity::Instance( pEdict ) );

	pPlayer->ClearFlags();
	pPlayer->AddFlag( FL_CLIENT | FL_FAKECLIENT );

	if ( bFrozen )
		pPlayer->AddEFlags( EFL_BOT_FROZEN );

	if ( g_pGameRules && g_pGameRules->IsMultiplayer() && g_pGameRules )
	{
		if ( g_pGameRules->IsTeamplay() )
		{
			int iTeam = RandomInt( TEAM_SPECTATOR + 1, TEAM_SPECTATOR + 2 );
			pPlayer->ChangeTeam( iTeam );
		}
		else
			pPlayer->ChangeTeam( TEAM_UNASSIGNED );
	}

	g_CurBotNumber++;

	return pPlayer;
}

// Handler for the "bot" command.
CON_COMMAND_F( bot_add, "Add a bot.", FCVAR_CHEAT )
{
	// Look at -count.
	int count = args.FindArgInt( "-count", 1 );
	count = clamp( count, 1, 16 );

	// Look at -frozen.
	// Has no lasting effect, because Bot_Think sets it from bot_freeze every tick. Use bot_freeze 1.
	bool bFrozen = !!args.FindArg( "-frozen" );

	// Ok, spawn all the bots.
	while ( --count >= 0 )
	{
		BotPutInServer( bFrozen );
	}
}

void Bot_UpdateStrafing( CBlackMesaBot *pBot, CUserCmd &cmd )
{
	if ( gpGlobals->curtime >= pBot->m_flNextStrafeTime )
	{
		pBot->m_flNextStrafeTime = gpGlobals->curtime + 1.0f;

		if ( random->RandomInt( 0, 5 ) == 0 )
		{
			pBot->m_flSideMove = -600.0f + 1200.0f * random->RandomFloat( 0, 2 );
		}
		else
		{
			pBot->m_flSideMove = 0;
		}
		cmd.sidemove = pBot->m_flSideMove;

		if ( random->RandomInt( 0, 20 ) == 0 )
		{
			pBot->m_bBackwards = true;
		}
		else
		{
			pBot->m_bBackwards = false;
		}
	}
}

void Bot_UpdateDirection( CBlackMesaBot *pBot )
{
	float angledelta = 15.0;
	QAngle angle;

	int maxtries = (int)360.0/angledelta;

	if ( pBot->m_bLastTurnToRight )
	{
		angledelta = -angledelta;
	}

	angle = pBot->GetLocalAngles();

	trace_t trace;
	Vector vecSrc, vecEnd, forward;
	while ( --maxtries >= 0 )
	{
		AngleVectors( angle, &forward );

		vecSrc = pBot->GetLocalOrigin() + Vector( 0, 0, 36 );

		vecEnd = vecSrc + forward * 10;

		UTIL_TraceHull( vecSrc, vecEnd, VEC_HULL_MIN_SCALED( pBot ), VEC_HULL_MAX_SCALED( pBot ),
			MASK_PLAYERSOLID, pBot, COLLISION_GROUP_NONE, &trace );

		if ( trace.fraction == 1.0 )
		{
			if ( gpGlobals->curtime < pBot->m_flNextTurnTime )
			{
				break;
			}
		}

		angle.y += angledelta;

		if ( angle.y > 180 )
			angle.y -= 360;
		else if ( angle.y < -180 )
			angle.y += 360;

		pBot->m_flNextTurnTime = gpGlobals->curtime + 2.0;
		pBot->m_bLastTurnToRight = random->RandomInt( 0, 1 ) == 0 ? true : false;

		pBot->m_ForwardAngle = angle;
		pBot->m_LastAngles = angle;
	}

	pBot->SetLocalAngles( angle );
}

void Bot_FlipOut( CBlackMesaBot *pBot, CUserCmd &cmd )
{
	// 1 fires, 2 also shakes the aim by up to 15 degrees.
	if ( bot_flipout.GetInt() > 0 && pBot->IsAlive() )
	{
		if ( bot_forceattackon.GetBool() || (RandomFloat(0.0,1.0) > 0.5) )
		{
			cmd.buttons |= bot_forceattack2.GetBool() ? IN_ATTACK2 : IN_ATTACK;
		}

		if ( bot_flipout.GetInt() >= 2 )
		{
			QAngle angOffset = RandomAngle( -1, 1 );

			pBot->m_LastAngles += angOffset;

			for ( int i = 0 ; i < 2; i++ )
			{
				if ( fabs( pBot->m_LastAngles[ i ] - pBot->m_ForwardAngle[ i ] ) > 15.0f )
				{
					if ( pBot->m_LastAngles[ i ] > pBot->m_ForwardAngle[ i ] )
					{
						pBot->m_LastAngles[ i ] = pBot->m_ForwardAngle[ i ] + 15;
					}
					else
					{
						pBot->m_LastAngles[ i ] = pBot->m_ForwardAngle[ i ] - 15;
					}
				}
			}

			pBot->m_LastAngles[ 2 ] = 0;

			pBot->SetLocalAngles( pBot->m_LastAngles );
		}
	}
}

void Bot_ForceFireWeapon( CBlackMesaBot *pBot, CUserCmd &cmd )
{
	if ( bot_forcefireweapon.GetString() )
	{
		CBaseCombatWeapon *pWeapon = pBot->Weapon_OwnsThisType( bot_forcefireweapon.GetString() );
		if ( pWeapon )
		{
			// Switch to it if we don't have it out.
			CBaseCombatWeapon *pActiveWeapon = pBot->GetActiveWeapon();

			// Switch?
			if ( pActiveWeapon != pWeapon )
			{
				pBot->Weapon_Switch( pWeapon );
			}
			else
			{
				// Start firing
				// Some weapons require releases, so randomise firing
				if ( bot_forceattackon.GetBool() || (RandomFloat(0.0,1.0) > 0.5) )
				{
					cmd.buttons |= bot_forceattack2.GetBool() ? IN_ATTACK2 : IN_ATTACK;
				}
			}
		}
	}
}

void Bot_SetForwardMovement( CBlackMesaBot *pBot, CUserCmd &cmd )
{
	if ( !pBot->IsEFlagSet(EFL_BOT_FROZEN) )
	{
		// Exactly 100: a bot that was hurt, or has more, stands still.
		if ( pBot->m_iHealth == 100 )
		{
			cmd.forwardmove = 600 * ( pBot->m_bBackwards ? -1 : 1 );
			if ( pBot->m_flSideMove != 0.0f )
			{
				cmd.forwardmove *= random->RandomFloat( 0.1, 1.0f );
			}
		}
		else
		{
			// Stop when shot
			cmd.forwardmove = 0;
		}
	}
}

void Bot_HandleRespawn( CBlackMesaBot *pBot, CUserCmd &cmd )
{
	// Wait for Reinforcement wave
	if ( !pBot->IsAlive() )
	{
		// Try hitting my buttons occasionally
		if ( random->RandomInt( 0, 100 ) > 80 )
		{
			// Respawn the bot
			if ( random->RandomInt( 0, 1 ) == 0 )
			{
				cmd.buttons |= IN_JUMP;
			}
			else
			{
				cmd.buttons = 0;
			}
		}
	}
}

CON_COMMAND_F( bot_kill, "Kills the bot with the specified userid or kills all of them if no id is given.", FCVAR_CHEAT )
{
	CUtlVector< int > botIds;
	if ( args.ArgC() == 2 )
	{
		// The number is the player index (1 to maxplayers), not the user id from "status".
		CBlackMesaBot *pBot = dynamic_cast< CBlackMesaBot * >( UTIL_PlayerByIndex( V_atoi( args[1] ) ) );
		if ( pBot && pBot->IsBot() )
		{
			pBot->CommitSuicide( true, true );
		}
		else
		{
			Msg( "Player with user id of %s is not valid.\n", args.Arg( 1 ) );
		}
		return;
	}
	else
	{
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBlackMesaBot *pBot = dynamic_cast< CBlackMesaBot * >( UTIL_PlayerByIndex( i ) );
			if ( pBot )
			{
				pBot->CommitSuicide( true, true );
			}
		}
	}
}

bool Bot_RunMimicCommand( CUserCmd& cmd )
{
	if ( bot_mimic.GetInt() <= 0 )
		return false;

	if ( bot_mimic.GetInt() > gpGlobals->maxClients )
		return false;

	CBasePlayer *pPlayer = UTIL_PlayerByIndex( bot_mimic.GetInt() );
	if ( !pPlayer )
		return false;

	if ( !pPlayer->GetLastUserCommand() )
		return false;

	cmd = *pPlayer->GetLastUserCommand();
	cmd.viewangles[YAW] += bot_mimic_yaw_offset.GetFloat();

	if ( bot_crouch.GetInt() )
		cmd.buttons |= IN_DUCK;

	return true;
}

void Bot_HandleSendCmd( CBlackMesaBot *pBot )
{
	if ( strlen( bot_sendcmd.GetString() ) > 0 )
	{
		bot_sendcmd.SetValue( "" );
	}
}

static void RunPlayerMove( CBlackMesaPlayer *fakeclient, CUserCmd &cmd, float frametime )
{
	if ( !fakeclient )
		return;

	// Store off the globals.. they're gonna get whacked
	float flOldFrametime = gpGlobals->frametime;
	float flOldCurtime = gpGlobals->curtime;

	float flTimeBase = gpGlobals->curtime + gpGlobals->frametime - frametime;
	fakeclient->SetTimeBase( flTimeBase );

	MoveHelperServer()->SetHost( fakeclient );
	fakeclient->PlayerRunCommand( &cmd, MoveHelperServer() );

	// save off the last good usercmd
	fakeclient->SetLastUserCommand( cmd );

	// Clear out any fixangle that has been set
	fakeclient->pl.fixangle = FIXANGLE_NONE;

	// Restore the globals..
	gpGlobals->frametime = flOldFrametime;
	gpGlobals->curtime = flOldCurtime;
}

void Bot_Think( CBlackMesaBot *pBot )
{
	// Make sure we stay being a bot
	pBot->AddFlag( FL_FAKECLIENT );

	CUserCmd cmd;
	Q_memset( &cmd, 0, sizeof( cmd ) );

	if ( bot_freeze.GetInt() )
		pBot->AddEFlags( EFL_BOT_FROZEN );
	else
		pBot->RemoveEFlags( EFL_BOT_FROZEN );

	// Finally, override all this stuff if the bot is being forced to mimic a player.
	if ( !Bot_RunMimicCommand( cmd ) )
	{
		cmd.sidemove = pBot->m_flSideMove;

		if ( pBot->IsAlive() && (pBot->GetSolid() == SOLID_BBOX) )
		{
			Bot_SetForwardMovement( pBot, cmd );

			// Only turn if I haven't been hurt
			if ( !pBot->IsEFlagSet(EFL_BOT_FROZEN) && pBot->m_iHealth == 100 )
			{
				Bot_UpdateDirection( pBot );
				Bot_UpdateStrafing( pBot, cmd );
			}

			// Handle console settings.
			Bot_ForceFireWeapon( pBot, cmd );
			Bot_HandleSendCmd( pBot );
		}
		else
		{
			Bot_HandleRespawn( pBot, cmd );
		}

		Bot_FlipOut( pBot, cmd );

		// Fix up the m_fEffects flags
		// pBot->PostClientMessagesSent();

		cmd.viewangles = pBot->GetLocalAngles();
		cmd.upmove = 0;
		cmd.impulse = 0;
	}

	float frametime = gpGlobals->frametime;
	RunPlayerMove( pBot, cmd, frametime );
}

//-----------------------------------------------------------------------------
// Purpose: Run through all the Bots in the game and let them think.
//-----------------------------------------------------------------------------
void Bot_RunAll( void )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBlackMesaPlayer *pPlayer = ToBlackMesaPlayer( UTIL_PlayerByIndex( i ) );

		if ( pPlayer && (pPlayer->GetFlags() & FL_FAKECLIENT) )
		{
			CBlackMesaBot *pBot = dynamic_cast< CBlackMesaBot* >( pPlayer );
			if ( pBot )
				Bot_Think( pBot );
		}
	}
}

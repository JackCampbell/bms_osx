//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Multiplayer hit and kill feedback sounds for the local player.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "GameEventListener.h"
#include "gamerules.h"
#include "c_recipientfilter.h"
#include "tier2/resourceprecacher.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_hitsounds( "cl_hitsounds", "1", FCVAR_ARCHIVE, "Enable or disable hit and kill feedback sounds: 0 = Off, 1 = On" );

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheHitSounds )
	PRECACHE( GAMESOUND, "Player.HitSound.Ally" )
	PRECACHE( GAMESOUND, "Player.HitSound.Enemy" )
	PRECACHE( GAMESOUND, "Player.KillSound.Ally" )
	PRECACHE( GAMESOUND, "Player.KillSound.Enemy" )
PRECACHE_REGISTER_END()

class CBlackMesaHitSounds : public CAutoGameSystem, public CGameEventListener
{
public:
	CBlackMesaHitSounds();

	virtual bool Init();
	virtual void FireGameEvent( IGameEvent *event );
};

bool CBlackMesaHitSounds::Init()
{
	ListenForGameEvent( "player_hurt" );
	ListenForGameEvent( "player_death" );
	return true;
}

void CBlackMesaHitSounds::FireGameEvent( IGameEvent *event )
{
	if ( !cl_hitsounds.GetBool() )
		return;

	if ( !event )
	{
		DevWarning( "GameEvent was nullptr at '%s'\n", __FUNCTION__ );
		return;
	}

	CGameRules *pRules = g_pGameRules;
	if ( pRules )
	{
		if ( !pRules->IsMultiplayer() )
			return;

		int iUserID = event->GetInt( "userid" );
		int iAttackerID = event->GetInt( "attacker" );

		if ( !strcmp( event->GetName(), "player_hurt" ) && event->GetInt( "health" ) <= 0 )
			return;

		if ( iUserID == iAttackerID || !iUserID || !iAttackerID )
			return;

		C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pLocalPlayer )
			return;

		C_BasePlayer *pVictim = UTIL_PlayerByIndex( engine->GetPlayerForUserID( iUserID ) );
		if ( !pVictim )
			return;

		C_BasePlayer *pAttacker = UTIL_PlayerByIndex( engine->GetPlayerForUserID( iAttackerID ) );
		if ( !pAttacker )
			return;

		if ( !( ( pLocalPlayer->GetObserverMode() != OBS_MODE_NONE && pAttacker == pLocalPlayer->GetObserverTarget() ) || pLocalPlayer == pAttacker ) )
			return;

		const char *pszSound;
		if ( pRules->IsTeamplay() && pVictim->InSameTeam( pAttacker ) )
		{
			pszSound = !strcmp( event->GetName(), "player_death" ) ? "Player.KillSound.Ally" : "Player.HitSound.Ally";
		}
		else
		{
			pszSound = !strcmp( event->GetName(), "player_death" ) ? "Player.KillSound.Enemy" : "Player.HitSound.Enemy";
		}

		CLocalPlayerFilter filter;
		C_BaseEntity::EmitSound( filter, -1, pszSound );
	}
}

static CBlackMesaHitSounds g_BlackMesaHitSounds;

CBlackMesaHitSounds *BlackMesaHitSounds()
{
	return &g_BlackMesaHitSounds;
}

CBlackMesaHitSounds::CBlackMesaHitSounds() : CAutoGameSystem( "CBlackMesaHitSounds" )
{
}

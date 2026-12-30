//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "playercollector.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

bool PlayerCollector::operator()( CBasePlayer *pPlayer )
{
	CBlackMesaPlayer *pBlackMesaPlayer = ToBlackMesaPlayer( pPlayer );

	if ( m_iTeam != TEAM_ANY && pBlackMesaPlayer->GetTeamNumber() != m_iTeam )
		return true;

	if ( !pBlackMesaPlayer->IsBot() && !( m_fPlayerType & COLLECT_HUMANS ) )
		return true;

	if ( pBlackMesaPlayer->IsBot() && !( m_fPlayerType & COLLECT_BOTS ) )
		return true;

	if ( !pBlackMesaPlayer->IsAlive() && ( m_fLifeState & COLLECT_DEAD ) )
		m_Players.AddToTail( pBlackMesaPlayer );

	if ( pBlackMesaPlayer->IsAlive() && ( m_fLifeState & COLLECT_ALIVE ) )
		m_Players.AddToTail( pBlackMesaPlayer );

	// Same test as COLLECT_ALIVE: asking for both adds each living player twice.
	if ( pBlackMesaPlayer->IsAlive() && ( m_fLifeState & COLLECT_ACTIVE ) )
		m_Players.AddToTail( pBlackMesaPlayer );

	return true;
}

#endif // !CLIENT_DLL

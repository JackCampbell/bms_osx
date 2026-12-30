//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: ForEachPlayer() functor that collects Black Mesa players by team,
//			human/bot and life state. Nothing uses it.
//
//=============================================================================//

#ifndef PLAYERCOLLECTOR_H
#define PLAYERCOLLECTOR_H
#ifdef _WIN32
#pragma once
#endif

#ifndef CLIENT_DLL

#include "utlvector.h"

class CBasePlayer;
class CBlackMesaPlayer;

class PlayerCollector
{
public:
	enum
	{
		COLLECT_DEAD	= 0x1,
		COLLECT_ALIVE	= 0x2,
		COLLECT_ACTIVE	= 0x4,
	};

	enum
	{
		COLLECT_HUMANS	= 0x1,
		COLLECT_BOTS	= 0x2,
	};

	PlayerCollector( int iTeam, int fLifeState, int fPlayerType )
		: m_iTeam( iTeam ), m_fLifeState( fLifeState ), m_fPlayerType( fPlayerType )
	{
	}

	bool operator()( CBasePlayer *pPlayer );

	int								m_iTeam;			// 0x00, TEAM_ANY for every team
	int								m_fLifeState;		// 0x04
	int								m_fPlayerType;		// 0x08
	CUtlVector< CBlackMesaPlayer * >	m_Players;			// 0x0c
};

#endif // !CLIENT_DLL

#endif // PLAYERCOLLECTOR_H

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Game system that tracks, for every AI node, how far each nearby
//			character is and whether it is looking towards the node.
//
//=============================================================================//

#ifndef GAMESYSTEM_TACTICALAWARENESS_H
#define GAMESYSTEM_TACTICALAWARENESS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "ehandle.h"

class CJob;

#define TACTICAL_AWARENESS_MAX_ENTITIES		512
#define TACTICAL_AWARENESS_MAX_NODES		2048
#define TACTICAL_AWARENESS_MAX_JOBS			8

struct TacticalAwarenessEntry_t
{
	float	m_flDistance;								// eyes to node, in units
	float	m_flDot;									// 1 = looks at the node, -1 = away, NAN = a wall is between (players only)
};

struct TacticalAwarenessEntity_t
{
	Vector	m_vecEyePosition;
	Vector	m_vecEyeForward;
	int		m_fFlags;
};

class CGameSystemTacticalAwareness : public CAutoGameSystemPerFrame
{
public:
	CGameSystemTacticalAwareness( const char *pszName );
	virtual ~CGameSystemTacticalAwareness();

	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePostEntityThink();

	int FindTacticalAwarenessEntryIndex( const CBaseEntity *pEntity ) const;
	const TacticalAwarenessEntry_t *GetTacticalAwarenessEntryByIndex( int iNode, int iEntry ) const;

private:
	void UpdateTacticalAwareness( int iFirstNode, int iLastNode );
	void ResetAwarenessData();
	void CancelPendingUpdates();

	int							m_nEntities;
	EHANDLE						m_hEntities[TACTICAL_AWARENESS_MAX_ENTITIES];
	TacticalAwarenessEntity_t	m_Entities[TACTICAL_AWARENESS_MAX_ENTITIES];
	TacticalAwarenessEntry_t	m_Entries[TACTICAL_AWARENESS_MAX_NODES][TACTICAL_AWARENESS_MAX_ENTITIES];
	float						m_flNextUpdateTime;
	int							m_nJobsStarted;
	CJob						*m_pJobs[TACTICAL_AWARENESS_MAX_JOBS];

	friend class CTacticalAwarenessLayoutCheck;
};

CGameSystemTacticalAwareness *GameSystemTacticalAwareness();

#endif // GAMESYSTEM_TACTICALAWARENESS_H

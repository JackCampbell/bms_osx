//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Networks the co-op director's state (scenario, scene, stage,
//			countdown, survival wave) to clients.
//
//=============================================================================//

#ifndef DIRECTOR_RESOURCE_H
#define DIRECTOR_RESOURCE_H
#ifdef _WIN32
#pragma once
#endif

class CDirectorResource : public CBaseEntity
{
public:
	DECLARE_CLASS( CDirectorResource, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CDirectorResource();
	virtual ~CDirectorResource();

	virtual void	Spawn( void ) {}
	virtual int		UpdateTransmitState( void );

	CNetworkVar( int, m_nActiveScenarioID );			// 0x368
	CNetworkVar( int, m_nActiveSceneID );				// 0x36c
	CNetworkVar( int, m_nStage );						// 0x370
	CNetworkVar( int, m_nStageRestartReason );			// 0x374
	CNetworkVar( float, m_flCountdownTime );			// 0x378
	CNetworkVar( int, m_nSurivalWaveIndex );			// 0x37c
	CNetworkVar( int, m_nSurivalWaveMaxCount );			// 0x380
	CNetworkVar( int, m_nSurivalRemainingBotCount );	// 0x384; sizeof 0x388
};

extern CDirectorResource *g_pDirectorResource;

#endif // DIRECTOR_RESOURCE_H

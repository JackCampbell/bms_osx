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

// m_nStage and m_nStageRestartReason values (names unknown)
enum EDirectorStage
{
	DIRECTOR_STAGE_NONE = 0,
	DIRECTOR_STAGE_COUNTDOWN,
	DIRECTOR_STAGE_ACTIVE,
};

enum EDirectorRestartReason
{
	DIRECTOR_RESTART_NONE = 0,
	DIRECTOR_RESTART_WAVE_CLEARED,
	DIRECTOR_RESTART_WAVE_FAILED,
};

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

	void SetActiveSceneID( int nSceneID ) { m_nActiveSceneID.GetForModify() = nSceneID; }
	void SetStage( int nStage ) { m_nStage.GetForModify() = nStage; }
	void SetStageRestartReason( int nReason ) { m_nStageRestartReason.GetForModify() = nReason; }
	void SetSurvivalWaveIndex( int nWave );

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

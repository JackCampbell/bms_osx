//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Networks the co-op director's state to clients.
//
//=============================================================================//

#include "cbase.h"
#include "coop/director_resource.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CDirectorResource *g_pDirectorResource = nullptr;

IMPLEMENT_SERVERCLASS_ST_NOBASE( CDirectorResource, DT_DirectorResource )
	SendPropInt( SENDINFO( m_nActiveScenarioID ), 1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nActiveSceneID ), 1, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nStage ), 2, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nStageRestartReason ), 2, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flCountdownTime ) ),
	// Limits on what the HUD can show: 63 waves (survival_wavecount allows 99) and 127 bots left.
	SendPropInt( SENDINFO( m_nSurivalWaveIndex ), 6, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nSurivalWaveMaxCount ), 6, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nSurivalRemainingBotCount ), 7, SPROP_UNSIGNED ),
END_SEND_TABLE()

BEGIN_DATADESC( CDirectorResource )
END_DATADESC()

LINK_ENTITY_TO_CLASS( director_resource, CDirectorResource );

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorResource::CDirectorResource()
{










#line 46 "/workspace/src/game/server/bms/coop/director_resource.cpp"
	AssertFatal( g_pDirectorResource == nullptr );
	g_pDirectorResource = this;

	m_nActiveScenarioID = 0;
	m_nActiveSceneID = 0;
	m_nStage = 0;
	m_nStageRestartReason = 0;
	m_flCountdownTime = 0.0f;
	m_nSurivalWaveIndex = 0;
	m_nSurivalWaveMaxCount = 0;
	m_nSurivalRemainingBotCount = 0;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorResource::~CDirectorResource()
{
	g_pDirectorResource = nullptr;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CDirectorResource::UpdateTransmitState( void )
{
	return SetTransmitState( FL_EDICT_ALWAYS );
}

#ifndef BMS_WIN32_SERVER
void CDirectorResource::SetSurvivalWaveIndex( int nWave )
{
	m_nSurivalWaveIndex = nWave;
}
#endif

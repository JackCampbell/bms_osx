//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the co-op director's networked state.
//
//=============================================================================//

#include "cbase.h"
#include "c_director_resource.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

C_DirectorResource *g_pDirectorResource = nullptr;

IMPLEMENT_CLIENTCLASS_DT_NOBASE( C_DirectorResource, DT_DirectorResource, CDirectorResource )
	RecvPropInt( RECVINFO( m_nActiveScenarioID ) ),
	RecvPropInt( RECVINFO( m_nActiveSceneID ) ),
	RecvPropInt( RECVINFO( m_nStage ) ),
	RecvPropInt( RECVINFO( m_nStageRestartReason ) ),
	RecvPropFloat( RECVINFO( m_flCountdownTime ) ),
	RecvPropInt( RECVINFO( m_nSurivalWaveIndex ) ),
	RecvPropInt( RECVINFO( m_nSurivalWaveMaxCount ) ),
	RecvPropInt( RECVINFO( m_nSurivalRemainingBotCount ) ),
END_RECV_TABLE()










//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
C_DirectorResource::C_DirectorResource()
{
	AssertFatal( g_pDirectorResource == nullptr );

	m_nActiveScenarioID = 0;
	m_nActiveSceneID = 0;
	m_nStage = 0;
	m_nStageRestartReason = 0;
	m_flCountdownTime = 0;
	m_nSurivalWaveIndex = 0;
	m_nSurivalWaveMaxCount = 0;
	m_nSurivalRemainingBotCount = 0;

	g_pDirectorResource = this;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
C_DirectorResource::~C_DirectorResource()
{
	g_pDirectorResource = nullptr;
}

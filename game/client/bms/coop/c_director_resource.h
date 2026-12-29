//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the co-op director's networked state.
//
//=============================================================================//

#ifndef C_DIRECTOR_RESOURCE_H
#define C_DIRECTOR_RESOURCE_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseentity.h"

class C_DirectorResource final : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_DirectorResource, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_DirectorResource();
	virtual ~C_DirectorResource();

	int		m_nActiveScenarioID;
	int		m_nActiveSceneID;
	int		m_nStageRestartReason;
	int		m_nStage;
	float	m_flCountdownTime;
	int		m_nSurivalWaveIndex;
	int		m_nSurivalWaveMaxCount;
	int		m_nSurivalRemainingBotCount;
};

extern C_DirectorResource *g_pDirectorResource;

#endif // C_DIRECTOR_RESOURCE_H

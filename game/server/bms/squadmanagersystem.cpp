//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "igamesystem.h"
#include "ai_squad.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Tells the squad members once per level that every squad has been set up
//-----------------------------------------------------------------------------
class CSquadManagerSystem : public CAutoGameSystem
{
public:
	DECLARE_CLASS( CSquadManagerSystem, CAutoGameSystem );

	CSquadManagerSystem()
	{
		m_bSquadsInitialized = false;
	}
#ifndef BMS_WIN32_SERVER
	virtual ~CSquadManagerSystem();
#endif

	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePostEntityThink();

private:
	bool m_bSquadsInitialized;
};

CSquadManagerSystem g_SquadManagerSystem;

void CSquadManagerSystem::LevelShutdownPostEntity()
{
	m_bSquadsInitialized = false;
}

#ifndef BMS_WIN32_SERVER
CSquadManagerSystem::~CSquadManagerSystem()
{
}
#endif

void CSquadManagerSystem::FrameUpdatePostEntityThink()
{
	if ( m_bSquadsInitialized )
		return;

	// Waits for the first frame with any squad at all, then never again on this level.
	if ( g_AI_SquadManager.NumSquads() > 0 )
	{
		g_AI_SquadManager.OnSquadsInitialized();
		m_bSquadsInitialized = true;
	}
}

//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "igamesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CSquadManagerSystem : public CAutoGameSystem
{
public:
	DECLARE_CLASS( CSquadManagerSystem, CAutoGameSystem );

	virtual void LevelShutdownPostEntity();
	virtual void FrameUpdatePostEntityThink();

private:
};

void CSquadManagerSystem::LevelShutdownPostEntity()
{
	BaseClass::LevelShutdownPostEntity();
}

void CSquadManagerSystem::FrameUpdatePostEntityThink()
{
}


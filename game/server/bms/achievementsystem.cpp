//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Server achievement manager instance
//
//=============================================================================//

#include "cbase.h"
#include "achievementmgr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CAchievementSystem : public CAchievementMgr
{
public:
	CAchievementSystem() : CAchievementMgr( SteamCloudPersist_Off )
	{
	}
};

CAchievementSystem g_AchievementSystem;

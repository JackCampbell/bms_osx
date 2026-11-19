//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-activity flags for the Black Mesa bot AI.
//
//=============================================================================//

#include "cbase.h"
#include "BotAIActivityFlags.h"
#ifndef CLIENT_DLL
#include "NextBot/NextBotEventResponderInterface.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

int GetActivityFlags( Activity activity )
{
	switch ( activity )
	{
	case ACT_WALK:
	case ACT_RUN:
		return BOTAI_ACTIVITY_FLAG_MOVEMENT;

	default:
		return BOTAI_ACTIVITY_FLAG_NONE;
	}
}

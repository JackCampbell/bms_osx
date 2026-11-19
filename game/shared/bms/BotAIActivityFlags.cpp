//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-activity flags for the Black Mesa bot AI.
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "BotAIActivityFlags.h"
#include "NextBot/NextBotEventResponderInterface.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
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
#endif // !CLIENT_DLL

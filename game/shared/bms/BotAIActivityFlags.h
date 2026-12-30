//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-activity flags for the Black Mesa bot AI.
//
//=============================================================================//

#ifndef BOTAIACTIVITYFLAGS_H
#define BOTAIACTIVITYFLAGS_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_activity.h"

enum BotAIActivityFlags_t
{
	BOTAI_ACTIVITY_FLAG_NONE		= 0,
	BOTAI_ACTIVITY_FLAG_MOVEMENT	= ( 1 << 0 ),		// plays at normal speed, however fast the bot moves
};

int GetActivityFlags( Activity activity );

#endif // BOTAIACTIVITYFLAGS_H

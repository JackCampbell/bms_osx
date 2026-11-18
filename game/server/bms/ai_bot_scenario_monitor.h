//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: runs the scenario specific behaviors.
//
//=============================================================================//

#ifndef AI_BOT_SCENARIO_MONITOR_H
#define AI_BOT_SCENARIO_MONITOR_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"

class CBotScenarioMonitor : public Action< CBotAI >
{
public:
	virtual Action< CBotAI > *InitialContainedAction( CBotAI *me );

	virtual const char *GetName( void ) const;
};

#endif // AI_BOT_SCENARIO_MONITOR_H

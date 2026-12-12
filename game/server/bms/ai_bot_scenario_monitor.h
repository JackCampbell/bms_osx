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

#ifdef BMS_WIN32_SERVER
	virtual const char *GetName( void ) const { return "ScenarioMonitor"; }
#else
	virtual const char *GetName( void ) const;
#endif
};

#endif // AI_BOT_SCENARIO_MONITOR_H

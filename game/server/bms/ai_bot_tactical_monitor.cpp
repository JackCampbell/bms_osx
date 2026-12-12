//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: watches the tactical situation.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_tactical_monitor.h"
#include "ai_bot_scenario_monitor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
Action< CBotAI > *CBotTacticalMonitor::InitialContainedAction( CBotAI *me )
{
	return new CBotScenarioMonitor;
}

#ifndef BMS_WIN32_SERVER
//-----------------------------------------------------------------------------
const char *CBotTacticalMonitor::GetName( void ) const
{
	return "TacticalMonitor";
}
#endif

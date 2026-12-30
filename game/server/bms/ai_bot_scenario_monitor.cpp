//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: runs the scenario specific behaviors.
//
//=============================================================================//

#include "cbase.h"
#include "ai_bot_scenario_monitor.h"
#include "ai_bot_seek_and_destroy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// There is only one scenario: roam and attack, without a time limit.
Action< CBotAI > *CBotScenarioMonitor::InitialContainedAction( CBotAI *me )
{
	return new CBotSeekAndDestroy( -1.0f );
}

#ifndef BMS_WIN32_SERVER
//-----------------------------------------------------------------------------
const char *CBotScenarioMonitor::GetName( void ) const
{
	return "ScenarioMonitor";
}
#endif

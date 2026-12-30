//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its child again until it fails, then reports that failure (not success).
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_repeatuntilfail.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeRepeatUntilFail );

BEGIN_DATADESC( CBehaviorTreeNodeRepeatUntilFail )
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeRepeatUntilFail::Update()
{
	if ( m_pChild )
	{
		BehaviorResult_e result = m_pChild->Tick();
		if ( result == BEHAVIOR_SUCCESS )
			return BEHAVIOR_RUNNING;

		return result;
	}

	return BEHAVIOR_INVALID;
}

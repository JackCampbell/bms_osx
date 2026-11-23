//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Inverts the result of its child.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_inverter.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeInverter );

BEGIN_DATADESC( CBehaviorTreeNodeInverter )
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeInverter::Update()
{
	if ( m_pChild )
	{
		BehaviorResult_e result = m_pChild->Tick();
		if ( m_pChild->IsFinished() )
			return ( result == BEHAVIOR_SUCCESS ) ? BEHAVIOR_FAILURE : BEHAVIOR_SUCCESS;

		return result;
	}

	return BEHAVIOR_INVALID;
}

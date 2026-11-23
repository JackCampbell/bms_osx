//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Reports success whenever its child finished.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_succeeder.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeSucceeder );

BEGIN_DATADESC( CBehaviorTreeNodeSucceeder )
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeSucceeder::Update()
{
	if ( m_pChild )
	{
		BehaviorResult_e result = m_pChild->Tick();
		if ( m_pChild->IsFinished() )
			return BEHAVIOR_SUCCESS;

		return result;
	}

	return BEHAVIOR_INVALID;
}

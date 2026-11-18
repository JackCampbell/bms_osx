//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its children in order until one of them doesn't fail.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_selector.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeSelector );

BEGIN_DATADESC( CBehaviorTreeNodeSelector )
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeSelector::Update()
{
	for ( ; m_iCurrentChildIndex != m_iChildrenCount; m_iCurrentChildIndex++ )
	{
		BehaviorResult_e result = m_pChildrenArray[m_iCurrentChildIndex]->Tick();
		if ( result != BEHAVIOR_FAILURE )
			return result;
	}

	return BEHAVIOR_FAILURE;
}

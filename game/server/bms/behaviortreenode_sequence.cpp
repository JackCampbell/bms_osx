//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its children in order until one of them doesn't succeed.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_sequence.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeSequence );

BEGIN_DATADESC( CBehaviorTreeNodeSequence )
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeSequence::Update()
{
	for ( ; m_iCurrentChildIndex != m_iChildrenCount; m_iCurrentChildIndex++ )
	{
		BehaviorResult_e result = m_pChildrenArray[m_iCurrentChildIndex]->Tick();
		if ( result != BEHAVIOR_SUCCESS )
			return result;
	}

	return BEHAVIOR_SUCCESS;
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Aborts its child when its NPC gets one of a set of conditions.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basenpc.h"
#include "saverestore_utlvector.h"
#include "behaviortreenode_npc_interrupter.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeNPCInterrupter );

BEGIN_DATADESC( CBehaviorTreeNodeNPCInterrupter )
	DEFINE_FIELD( m_pOuter, FIELD_CLASSPTR ),
	DEFINE_UTLVECTOR( m_listCheckConditions, FIELD_INTEGER ),
	DEFINE_UTLVECTOR( m_listClearConditions, FIELD_INTEGER ),
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeNPCInterrupter::Update()
{
	// Also checked before the child starts, so a condition that is already set keeps the child from running at all.
	// List it in "ClearOnInterrupted" to get past it next time.
	bool bInterrupted = false;
	if ( m_pOuter )
	{
		for ( int i = 0; i < m_listCheckConditions.Count() && !bInterrupted; i++ )
		{
			int iCondition = m_listCheckConditions[i];
			if ( m_pOuter->HasCondition( iCondition, true ) || m_pOuter->HasCondition( iCondition, false ) )
			{
				bInterrupted = true;
			}
		}
	}

	if ( bInterrupted )
	{
		for ( int j = 0; j < m_listClearConditions.Count(); j++ )
		{
			m_pOuter->ClearCondition( m_listClearConditions[j] );
		}

		if ( m_pChild )
			m_pChild->Terminate();

		return BEHAVIOR_FAILURE;
	}

	return BaseClass::Update();
}

//-----------------------------------------------------------------------------
CBehaviorTreeNodeNPCInterrupter::CBehaviorTreeNodeNPCInterrupter( CAI_BaseNPC *pOuter ) : m_pOuter( pOuter )
{
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeNPCInterrupter::AppendConditionToClear( int iCondition )
{
	m_listClearConditions.AddToTail( iCondition );
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeNPCInterrupter::AppendConditionToCheck( int iCondition )
{
	m_listCheckConditions.AddToTail( iCondition );
}

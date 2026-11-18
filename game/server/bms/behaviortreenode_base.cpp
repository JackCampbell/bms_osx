//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the behavior tree nodes.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeBase );

BEGIN_DATADESC_NO_BASE( CBehaviorTreeNodeBase )
	DEFINE_FIELD( m_iStatus, FIELD_INTEGER ),
	DEFINE_FIELD( m_bFrozen, FIELD_BOOLEAN ),
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeBase::Tick()
{
	if ( m_iStatus != BEHAVIOR_RUNNING )
	{
		if ( m_bFrozen )
			return BEHAVIOR_RUNNING;

		Initialize();
	}

	m_iStatus = Update();

	if ( m_iStatus != BEHAVIOR_RUNNING && m_iStatus != BEHAVIOR_ABORTED )
	{
		Shutdown( m_iStatus );
	}

	return m_iStatus;
}

//-----------------------------------------------------------------------------
bool CBehaviorTreeNodeBase::IsFinished() const
{
	return m_iStatus == BEHAVIOR_SUCCESS || m_iStatus == BEHAVIOR_FAILURE;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeBase::Terminate()
{
	if ( m_iStatus == BEHAVIOR_RUNNING )
	{
		m_iStatus = BEHAVIOR_ABORTED;
		Shutdown( BEHAVIOR_ABORTED );
	}
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeBase::Freeze()
{
	m_bFrozen = true;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeBase::UnFreeze()
{
	m_bFrozen = false;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeBase::Initialize()
{
}

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeBase::Update()
{
	return BEHAVIOR_INVALID;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeBase::Shutdown( BehaviorResult_e result )
{
}

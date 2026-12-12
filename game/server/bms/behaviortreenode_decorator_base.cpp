//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Behavior tree node with a single child.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_decorator_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeDecoratorBase );

BEGIN_DATADESC( CBehaviorTreeNodeDecoratorBase )
	DEFINE_CUSTOM_FIELD( m_pChild, BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
END_DATADESC()

//-----------------------------------------------------------------------------
BehaviorResult_e CBehaviorTreeNodeDecoratorBase::Update()
{
	if ( m_pChild )
		return m_pChild->Tick();

	return BEHAVIOR_INVALID;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeDecoratorBase::Terminate()
{
	if ( m_pChild )
	{
		m_pChild->Terminate();
	}

	BaseClass::Terminate();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeDecoratorBase::Freeze()
{
	if ( m_pChild )
	{
		m_pChild->Freeze();
	}

	BaseClass::Freeze();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeDecoratorBase::UnFreeze()
{
	if ( m_pChild )
	{
		m_pChild->UnFreeze();
	}

	BaseClass::UnFreeze();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeDecoratorBase::SetChildNode( CBehaviorTreeNodeBase *pNode )
{
#ifdef BMS_WIN32_SERVER
	// CRefPtr takes ownership of the new child without releasing the old tree.
	if ( m_pChild )
		m_pChild->Release();
#elif !defined( _MSC_VER )
	m_pChild.SafeRelease();
#endif
	m_pChild = pNode;
}

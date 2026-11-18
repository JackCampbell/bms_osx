//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Behavior tree node with a list of children.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_composite_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_BEHAVIORTREENODE( CBehaviorTreeNodeCompositeBase );

BEGIN_DATADESC( CBehaviorTreeNodeCompositeBase )
	DEFINE_FIELD( m_iCurrentChildIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_iChildrenCount, FIELD_INTEGER ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[0], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[1], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[2], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[3], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[4], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[5], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[6], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[7], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[8], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[9], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[10], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[11], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[12], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[13], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[14], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
	DEFINE_CUSTOM_FIELD( m_pChildrenArray[15], BehaviorTreeNodeSafePointerSaveRestoreOperations() ),
END_DATADESC()

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCompositeBase::Initialize()
{
	m_iCurrentChildIndex = 0;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCompositeBase::Terminate()
{
	for ( int i = 0; i < m_iChildrenCount; i++ )
	{
		m_pChildrenArray[i]->Terminate();
	}

	BaseClass::Terminate();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCompositeBase::Freeze()
{
	for ( int i = 0; i < m_iChildrenCount; i++ )
	{
		m_pChildrenArray[i]->Freeze();
	}

	BaseClass::Freeze();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeCompositeBase::UnFreeze()
{
	for ( int i = 0; i < m_iChildrenCount; i++ )
	{
		m_pChildrenArray[i]->UnFreeze();
	}

	BaseClass::UnFreeze();
}

//-----------------------------------------------------------------------------
bool CBehaviorTreeNodeCompositeBase::AppendChildNode( CBehaviorTreeNodeBase *pNode )
{
	if ( m_iChildrenCount < ARRAYSIZE( m_pChildrenArray ) && pNode )
	{
		m_pChildrenArray[m_iChildrenCount] = pNode;
		m_iChildrenCount++;
		return true;
	}

	return false;
}

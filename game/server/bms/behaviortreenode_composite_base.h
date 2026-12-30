//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Behavior tree node with a list of children.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_COMPOSITE_BASE_H
#define BEHAVIORTREENODE_COMPOSITE_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_base.h"

// Further children in a tree file are dropped without a message. The save table lists each slot by hand
// (behaviortreenode_composite_base.cpp), so raise both together.
#define BEHAVIORTREENODE_MAX_CHILDREN 16

class CBehaviorTreeNodeCompositeBase : public CBehaviorTreeNodeBase
{
	DECLARE_CLASS( CBehaviorTreeNodeCompositeBase, CBehaviorTreeNodeBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeCompositeBase );

public:
	virtual void Terminate();
	virtual void Freeze();
	virtual void UnFreeze();

	bool AppendChildNode( CBehaviorTreeNodeBase *pNode );

protected:
	virtual void Initialize();

	int m_iCurrentChildIndex = 0;
	int m_iChildrenCount = 0;
	CBehaviorTreeNodeSafePointer m_pChildrenArray[BEHAVIORTREENODE_MAX_CHILDREN];
};

#endif // BEHAVIORTREENODE_COMPOSITE_BASE_H

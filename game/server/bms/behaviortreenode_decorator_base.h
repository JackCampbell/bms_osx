//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Behavior tree node with a single child.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_DECORATOR_BASE_H
#define BEHAVIORTREENODE_DECORATOR_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_base.h"

class CBehaviorTreeNodeDecoratorBase : public CBehaviorTreeNodeBase
{
	DECLARE_CLASS( CBehaviorTreeNodeDecoratorBase, CBehaviorTreeNodeBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeDecoratorBase );

public:
	virtual void Terminate();
	virtual void Freeze();
	virtual void UnFreeze();

	void SetChildNode( CBehaviorTreeNodeBase *pNode );

protected:
	virtual BehaviorResult_e Update();

	CBehaviorTreeNodeSafePointer m_pChild;
};

#endif // BEHAVIORTREENODE_DECORATOR_BASE_H

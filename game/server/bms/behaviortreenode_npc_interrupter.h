//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Aborts its child when its NPC gets one of a set of conditions.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_NPC_INTERRUPTER_H
#define BEHAVIORTREENODE_NPC_INTERRUPTER_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"
#include "utlvector.h"

class CAI_BaseNPC;

class CBehaviorTreeNodeNPCInterrupter : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeNPCInterrupter, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeNPCInterrupter );

public:
	CBehaviorTreeNodeNPCInterrupter() = default;
	CBehaviorTreeNodeNPCInterrupter( CAI_BaseNPC *pOuter );

	void AppendConditionToClear( int iCondition );
	void AppendConditionToCheck( int iCondition );

protected:
	virtual BehaviorResult_e Update();

	CAI_BaseNPC *m_pOuter = NULL;
	CUtlVector<int> m_listCheckConditions;
	CUtlVector<int> m_listClearConditions;
};

#endif // BEHAVIORTREENODE_NPC_INTERRUPTER_H

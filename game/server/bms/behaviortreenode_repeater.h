//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its child a fixed number of times.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_REPEATER_H
#define BEHAVIORTREENODE_REPEATER_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeRepeater : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeRepeater, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeRepeater );

public:
	CBehaviorTreeNodeRepeater() = default;
	CBehaviorTreeNodeRepeater( int iRepeatValue );

protected:
	virtual void Initialize();
	virtual BehaviorResult_e Update();

	int m_iTimesRepeated = 0;
	int m_iRepeatValue = 1;
};

#endif // BEHAVIORTREENODE_REPEATER_H

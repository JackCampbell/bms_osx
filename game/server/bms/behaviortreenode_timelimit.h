//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Aborts its child when it runs for too long.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_TIMELIMIT_H
#define BEHAVIORTREENODE_TIMELIMIT_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeTimeLimit : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeTimeLimit, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeTimeLimit );

public:
	CBehaviorTreeNodeTimeLimit() = default;
	CBehaviorTreeNodeTimeLimit( float flTimeValue );

protected:
	virtual void Initialize();
	virtual BehaviorResult_e Update();

	float m_flTimeOnInitialization = 0.0f;
	float m_flTimeValue = 65536.0f;
};

#endif // BEHAVIORTREENODE_TIMELIMIT_H

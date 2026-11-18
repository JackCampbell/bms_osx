//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Blocks its child for a while after it ran.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_COOLDOWN_H
#define BEHAVIORTREENODE_COOLDOWN_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeCooldown : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeCooldown, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeCooldown );

public:
	CBehaviorTreeNodeCooldown() = default;
	CBehaviorTreeNodeCooldown( float flTimeValue );

protected:
	virtual void Initialize();
	virtual BehaviorResult_e Update();
	virtual void Shutdown( BehaviorResult_e result );

	float m_flLastNodeExecutionTime = -65535.0f;
	float m_flTimeValue = 0.0f;
	bool m_bBlockNodeExecution = false;
};

#endif // BEHAVIORTREENODE_COOLDOWN_H

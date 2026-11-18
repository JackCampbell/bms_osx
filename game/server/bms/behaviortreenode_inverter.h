//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Inverts the result of its child.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_INVERTER_H
#define BEHAVIORTREENODE_INVERTER_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeInverter : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeInverter, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeInverter );

protected:
	virtual BehaviorResult_e Update();
};

#endif // BEHAVIORTREENODE_INVERTER_H

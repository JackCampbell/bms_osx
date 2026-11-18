//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its child again until it fails.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_REPEATUNTILFAIL_H
#define BEHAVIORTREENODE_REPEATUNTILFAIL_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeRepeatUntilFail : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeRepeatUntilFail, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeRepeatUntilFail );

protected:
	virtual BehaviorResult_e Update();
};

#endif // BEHAVIORTREENODE_REPEATUNTILFAIL_H

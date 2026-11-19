//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Reports success whenever its child finished.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_SUCCEEDER_H
#define BEHAVIORTREENODE_SUCCEEDER_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_decorator_base.h"

class CBehaviorTreeNodeSucceeder : public CBehaviorTreeNodeDecoratorBase
{
	DECLARE_CLASS( CBehaviorTreeNodeSucceeder, CBehaviorTreeNodeDecoratorBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeSucceeder );

protected:
	virtual BehaviorResult_e Update();
};

#endif // BEHAVIORTREENODE_SUCCEEDER_H

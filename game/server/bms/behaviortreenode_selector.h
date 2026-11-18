//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its children in order until one of them doesn't fail.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_SELECTOR_H
#define BEHAVIORTREENODE_SELECTOR_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_composite_base.h"

class CBehaviorTreeNodeSelector : public CBehaviorTreeNodeCompositeBase
{
	DECLARE_CLASS( CBehaviorTreeNodeSelector, CBehaviorTreeNodeCompositeBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeSelector );

protected:
	virtual BehaviorResult_e Update();
};

#endif // BEHAVIORTREENODE_SELECTOR_H

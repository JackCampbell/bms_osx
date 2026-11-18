//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Runs its children in order until one of them doesn't succeed.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_SEQUENCE_H
#define BEHAVIORTREENODE_SEQUENCE_H
#ifdef _WIN32
#pragma once
#endif

#include "behaviortreenode_composite_base.h"

class CBehaviorTreeNodeSequence : public CBehaviorTreeNodeCompositeBase
{
	DECLARE_CLASS( CBehaviorTreeNodeSequence, CBehaviorTreeNodeCompositeBase );
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeSequence );

protected:
	virtual BehaviorResult_e Update();
};

#endif // BEHAVIORTREENODE_SEQUENCE_H

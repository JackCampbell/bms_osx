//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the behaviour tree nodes. How trees work is explained in ai_behaviortreehost.h.
//			To add a node type: a class like the ones next to this file, plus its name in TraverseKeyValuesNode there.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_BASE_H
#define BEHAVIORTREENODE_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/refcount.h"
#include "datamap.h"

enum BehaviorResult_e
{
	BEHAVIOR_INVALID = 0,								// also a decorator without a child; not a failure, so a Selector stops there
	BEHAVIOR_SUCCESS,
	BEHAVIOR_FAILURE,
	BEHAVIOR_RUNNING,
	BEHAVIOR_ABORTED,									// stopped from outside, by an Interrupter for example
};

class CBehaviorTreeNodeBase;

typedef CBehaviorTreeNodeBase *(*BehaviorTreeNodeFactory_t)();
typedef CRefPtr<CBehaviorTreeNodeBase> CBehaviorTreeNodeSafePointer;

#define DECLARE_BEHAVIORTREENODE( className ) \
	public: \
		static CBehaviorTreeNodeBase *className##Create() { return new className(); } \
		virtual BehaviorTreeNodeFactory_t GetFactory();

#define IMPLEMENT_BEHAVIORTREENODE( className ) \
	static CBehaviorTreeNodeFactoryInstaller g_##className##FactoryInstaller( &className::className##Create, #className ); \
	BehaviorTreeNodeFactory_t className::GetFactory() { return &className::className##Create; }

class CBehaviorTreeNodeBase : public CRefCounted<>
{
public:
	DECLARE_DATADESC();
	DECLARE_BEHAVIORTREENODE( CBehaviorTreeNodeBase );

public:
	virtual BehaviorResult_e Tick();
	virtual bool IsFinished() const;
	virtual void Terminate();
	// Nothing calls Freeze or UnFreeze from outside the nodes.
	virtual void Freeze();
	virtual void UnFreeze();

protected:
	// Tick calls these: Initialize when it starts, Update every think, Shutdown when it ends or is stopped.
	virtual void Initialize();
	virtual BehaviorResult_e Update();
	virtual void Shutdown( BehaviorResult_e result );

	BehaviorResult_e m_iStatus = BEHAVIOR_INVALID;
	bool m_bFrozen = false;
};

class CBehaviorTreeNodeFactoryInstaller
{
public:
	CBehaviorTreeNodeFactoryInstaller( BehaviorTreeNodeFactory_t pfnFactory, const char *pszName );
};

#include "behaviortreenode_saverestoreoperations.h"

inline CBehaviorTreeNodeFactoryInstaller::CBehaviorTreeNodeFactoryInstaller( BehaviorTreeNodeFactory_t pfnFactory, const char *pszName )
{
	BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( pfnFactory, pszName );
}

#endif // BEHAVIORTREENODE_BASE_H

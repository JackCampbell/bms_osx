//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the behavior tree nodes.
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
	BEHAVIOR_INVALID = 0,
	BEHAVIOR_SUCCESS,
	BEHAVIOR_FAILURE,
	BEHAVIOR_RUNNING,
	BEHAVIOR_ABORTED,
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
	virtual void Freeze();
	virtual void UnFreeze();

protected:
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

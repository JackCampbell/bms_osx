//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Save/restore of reference counted behavior tree node pointers.
//
//=============================================================================//

#ifndef BEHAVIORTREENODE_SAVERESTOREOPERATIONS_H
#define BEHAVIORTREENODE_SAVERESTOREOPERATIONS_H
#ifdef _WIN32
#pragma once
#endif

#include "isaverestore.h"
#include "tier1/utldict.h"

class CBehaviorTreeNodeSafePointerSaveRestoreOperations : public CDefSaveRestoreOps
{
public:
#ifndef BMS_WIN32_SERVER
	~CBehaviorTreeNodeSafePointerSaveRestoreOperations();
#endif

	virtual void Save( const SaveRestoreFieldInfo_t &fieldInfo, ISave *pSave );
	virtual void Restore( const SaveRestoreFieldInfo_t &fieldInfo, IRestore *pRestore );
	virtual bool IsEmpty( const SaveRestoreFieldInfo_t &fieldInfo );
	virtual void MakeEmpty( const SaveRestoreFieldInfo_t &fieldInfo );

	BehaviorTreeNodeFactory_t FindFactory( const char *pszName );
	const char *FindFactoryName( const BehaviorTreeNodeFactory_t &factory );
	void InstallFactory( const BehaviorTreeNodeFactory_t &factory, const char *pszName );

private:
	CUtlDict< BehaviorTreeNodeFactory_t, unsigned short > m_Factories;
};

CBehaviorTreeNodeSafePointerSaveRestoreOperations *BehaviorTreeNodeSafePointerSaveRestoreOperations();

#endif // BEHAVIORTREENODE_SAVERESTOREOPERATIONS_H

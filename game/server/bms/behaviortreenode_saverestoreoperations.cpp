//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Save/restore of reference counted behavior tree node pointers.
//
//=============================================================================//

#include "cbase.h"
#include "behaviortreenode_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
CBehaviorTreeNodeSafePointerSaveRestoreOperations::~CBehaviorTreeNodeSafePointerSaveRestoreOperations()
{
	for ( unsigned short i = m_Factories.FirstInorder(); i != m_Factories.InvalidIndex(); i = m_Factories.NextInorder( i ) )
	{
		free( (void *)m_Factories.Key( i ) );
	}
	m_Factories.RemoveAll();
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeSafePointerSaveRestoreOperations::Save( const SaveRestoreFieldInfo_t &fieldInfo, ISave *pSave )
{
	CBehaviorTreeNodeBase *pNode = *(CBehaviorTreeNodeSafePointer *)fieldInfo.pField;
	if ( pNode )
	{
		const char *pszFactoryName = FindFactoryName( pNode->GetFactory() );
		pSave->WriteString( pszFactoryName );
		datamap_t *pDataMap = pNode->GetDataDescMap();
		pSave->WriteAll( pNode, pDataMap );
	}
	else
	{
		int nNull = 0;
		pSave->WriteData( (const char *)&nNull, sizeof( nNull ) );
	}
}

//-----------------------------------------------------------------------------
bool CBehaviorTreeNodeSafePointerSaveRestoreOperations::IsEmpty( const SaveRestoreFieldInfo_t &fieldInfo )
{
	return false;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeSafePointerSaveRestoreOperations::MakeEmpty( const SaveRestoreFieldInfo_t &fieldInfo )
{
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeSafePointerSaveRestoreOperations::Restore( const SaveRestoreFieldInfo_t &fieldInfo, IRestore *pRestore )
{
	CBehaviorTreeNodeSafePointer &node = *(CBehaviorTreeNodeSafePointer *)fieldInfo.pField;

	char szFactoryName[1024] = { 0 };
	pRestore->ReadString( szFactoryName, sizeof( szFactoryName ), 0 );

	CBehaviorTreeNodeBase *pNode = NULL;
	BehaviorTreeNodeFactory_t pfnFactory = FindFactory( szFactoryName );
	if ( pfnFactory )
	{
		pNode = pfnFactory();
		datamap_t *pDataMap = pNode->GetDataDescMap();
		pRestore->ReadAll( pNode, pDataMap );
	}

	node = pNode;
}

//-----------------------------------------------------------------------------
CBehaviorTreeNodeSafePointerSaveRestoreOperations *BehaviorTreeNodeSafePointerSaveRestoreOperations()
{
	static CBehaviorTreeNodeSafePointerSaveRestoreOperations behaviorTreeNodeSafePointerSaveRestoreOperations;
	return &behaviorTreeNodeSafePointerSaveRestoreOperations;
}

//-----------------------------------------------------------------------------
BehaviorTreeNodeFactory_t CBehaviorTreeNodeSafePointerSaveRestoreOperations::FindFactory( const char *pszName )
{
	if ( pszName )
	{
		unsigned short i = m_Factories.Find( pszName );
		if ( i != m_Factories.InvalidIndex() )
			return m_Factories[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
const char *CBehaviorTreeNodeSafePointerSaveRestoreOperations::FindFactoryName( const BehaviorTreeNodeFactory_t &factory )
{
	for ( unsigned short i = 0; i < m_Factories.Count(); i++ )
	{
		if ( m_Factories[i] == factory )
			return m_Factories.Key( i );
	}

	return NULL;
}

//-----------------------------------------------------------------------------
void CBehaviorTreeNodeSafePointerSaveRestoreOperations::InstallFactory( const BehaviorTreeNodeFactory_t &factory, const char *pszName )
{
	m_Factories.Insert( strdup( pszName ), factory );
}

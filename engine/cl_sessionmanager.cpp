//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client session manager (ClientSessionManager001)
//
//=============================================================================//

#include "client_pch.h"
#include "cl_sessionmanager.h"
#include "mathlib/vector4d.h"
#include "cdll_int.h"
#include "tier1/interface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern IVEngineClient *engineClient;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CClientSessionManager, IClientSessionManager, CLIENT_SESSION_MANAGER_INTERFACE_VERSION, (*CClientSessionManager::GetSingleton()) );

CClientSessionManager *CClientSessionManager::GetSingleton()
{
	static CClientSessionManager s_Instance;
	return &s_Instance;
}

CClientSessionManager::CClientSessionManager()
	: m_nDirtyFlags( 0 )
{
	m_pRoot = new KeyValues( "ClientSession" );
	m_pRoot->AddSubKey( new KeyValues( "ModelData" ) );
}

CClientSessionManager::~CClientSessionManager()
{
	m_pRoot->deleteThis();
	m_pRoot = NULL;
}

KeyValues *CClientSessionManager::GetData( int eType )
{
	return m_pRoot->FindKey( eType != 0 ? "INVALID" : "ModelData", false );
}

void CClientSessionManager::MergeData( KeyValues *pKV, int eType, KeyValues::MergeKeyValuesOp_t eOp )
{
	if ( eType != 0 || !m_pRoot || !pKV )
		return;

	m_nDirtyFlags |= 1;
	KeyValues *pSub = m_pRoot->FindKey( "ModelData", false );
	if ( pSub )
	{
		pSub->MergeFrom( pKV, eOp );
	}
}

void CClientSessionManager::SendToServer( bool bForce )
{
	if ( m_nDirtyFlags || bForce )
	{
		if ( engineClient )
		{
			KeyValues *pKV = new KeyValues( "ClientSession" );
			if ( bForce || ( m_nDirtyFlags & 1 ) )
			{
				KeyValues *pModelData = m_pRoot->FindKey( "ModelData", false );
				if ( pModelData )
				{
					pKV->AddSubKey( pModelData->MakeCopy() );
				}
			}
			engineClient->ServerCmdKeyValues( pKV );
		}
		m_nDirtyFlags = 0;
	}
}

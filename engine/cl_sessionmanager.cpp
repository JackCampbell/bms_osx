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

static const char *GetSessionDataName( int eType )
{
	return eType != 0 ? "INVALID" : "ModelData";
}

CClientSessionManager::~CClientSessionManager()
{
	m_pRoot->deleteThis();
	m_pRoot = NULL;
}

KeyValues *CClientSessionManager::GetData( int eType )
{
	return m_pRoot->FindKey( GetSessionDataName( eType ), false );
}

void CClientSessionManager::MergeData( KeyValues *pKV, int eType, KeyValues::MergeKeyValuesOp_t eOp )
{
	if ( eType != 0 || !m_pRoot || !pKV )
		return;

	m_nDirtyFlags |= 1;
	KeyValues *pSub = m_pRoot->FindKey( GetSessionDataName( eType ), false );
	if ( pSub )
	{
		pSub->MergeFrom( pKV, eOp );
	}
}

CClientSessionManager *CClientSessionManager::GetSingleton()
{
	static CClientSessionManager s_Instance;
	return &s_Instance;
}

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CClientSessionManager, IClientSessionManager, CLIENT_SESSION_MANAGER_INTERFACE_VERSION, (*CClientSessionManager::GetSingleton()) );

CClientSessionManager::CClientSessionManager()
	: m_nDirtyFlags( 0 )
{
	m_pRoot = new KeyValues( "ClientSession" );
	for ( int i = 0; i < 1; ++i )
	{
		m_pRoot->AddSubKey( new KeyValues( GetSessionDataName( i ) ) );
	}
}

void CClientSessionManager::SendToServer( bool bForce )
{
	if ( m_nDirtyFlags || bForce )
	{
		if ( engineClient )
		{
			KeyValues *pKV = new KeyValues( "ClientSession" );
			for ( int i = 0; i < 1; ++i )
			{
				if ( bForce || ( m_nDirtyFlags & ( 1 << i ) ) )
				{
					KeyValues *pModelData = m_pRoot->FindKey( GetSessionDataName( i ), false );
					if ( pModelData )
					{
						pKV->AddSubKey( pModelData->MakeCopy() );
					}
				}
			}
			engineClient->ServerCmdKeyValues( pKV );
		}
		m_nDirtyFlags = 0;
	}
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client session manager (ClientSessionManager001)
//
//=============================================================================//

#ifndef CL_SESSIONMANAGER_H
#define CL_SESSIONMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/KeyValues.h"

#define CLIENT_SESSION_MANAGER_INTERFACE_VERSION "ClientSessionManager001"

abstract_class IClientSessionManager
{
public:
	virtual ~IClientSessionManager() {}

	virtual KeyValues *GetData( int eType ) = 0;
	virtual void MergeData( KeyValues *pKV, int eType, KeyValues::MergeKeyValuesOp_t eOp ) = 0;
};

class CClientSessionManager : public IClientSessionManager
{
public:
	CClientSessionManager();
	virtual ~CClientSessionManager();

	virtual KeyValues *GetData( int eType );
	virtual void MergeData( KeyValues *pKV, int eType, KeyValues::MergeKeyValuesOp_t eOp );

	void SendToServer( bool bForce = false );

	static CClientSessionManager *GetSingleton();

private:
	KeyValues *m_pRoot;
	int m_nDirtyFlags;
};

#endif // CL_SESSIONMANAGER_H

//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-client session data
//
//=============================================================================//

#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/memalloc.h"

class KeyValues;
struct edict_t;

class CSessionManagerHandler : public CMemZeroOnNew
{
public:
	CSessionManagerHandler();
	virtual ~CSessionManagerHandler();

	void ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues );

	static void CreateSingleton();
	static void DestorySingleton();
	static CSessionManagerHandler *GetSingleton();

private:
	KeyValues *m_pClientSession[ MAX_PLAYERS + 1 ];

	static CSessionManagerHandler *g_pSessionManagerHandler;
};

#endif // SESSIONMANAGER_H

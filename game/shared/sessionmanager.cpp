//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Per-client session data
//
//=============================================================================//

#include "cbase.h"
#include "sessionmanager.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CSessionManagerHandler *CSessionManagerHandler::g_pSessionManagerHandler = NULL;

CSessionManagerHandler::~CSessionManagerHandler()
{
	m_pClientSession[0]->deleteThis();
	m_pClientSession[0] = NULL;
}

#ifdef BMS_WIN32_SERVER
enum SessionKey
{
	SESSION_MODEL_DATA,
	SESSION_KEY_COUNT
};

static const char *SessionKeyName( SessionKey key )
{
	switch ( key )
	{
	case SESSION_MODEL_DATA: return "ModelData";
	default: return "INVALID";
	}
}
#endif

CSessionManagerHandler::CSessionManagerHandler()
{
	for ( int i = 0; i < MAX_PLAYERS + 1; i++ )
	{
		m_pClientSession[i] = new KeyValues( "ClientSession" );
#ifdef BMS_WIN32_SERVER
		for ( int j = 0; j < SESSION_KEY_COUNT; ++j )
			m_pClientSession[i]->AddSubKey( new KeyValues( SessionKeyName( (SessionKey)j ) ) );
#else
		m_pClientSession[i]->AddSubKey( new KeyValues( "ModelData" ) );
#endif
	}
}

void CSessionManagerHandler::ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues )
{
}

void CSessionManagerHandler::CreateSingleton()
{
	if ( g_pSessionManagerHandler )
		return;

	g_pSessionManagerHandler = new CSessionManagerHandler;
}

void CSessionManagerHandler::DestorySingleton()
{
	if ( g_pSessionManagerHandler )
		delete g_pSessionManagerHandler;

	g_pSessionManagerHandler = NULL;
}

CSessionManagerHandler *CSessionManagerHandler::GetSingleton()
{
	return g_pSessionManagerHandler;
}

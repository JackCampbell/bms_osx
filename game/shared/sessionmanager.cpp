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

CSessionManagerHandler::CSessionManagerHandler()
{
	for ( int i = 0; i < MAX_PLAYERS + 1; i++ )
	{
		m_pClientSession[i] = new KeyValues( "ClientSession" );
		m_pClientSession[i]->AddSubKey( new KeyValues( "ModelData" ) );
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

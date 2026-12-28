//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Spawners of the co-op director
//
//=============================================================================//

#include "cbase.h"
#include "coop/director_spawners.h"
#include "coop/director_spawn_object.h"
#include "BotAI.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CDirectorAIBotSpawner::Init( KeyValues *pKeyValues )
{
	for ( KeyValues *pSubKey = pKeyValues->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
	{
		const char *pszName = pSubKey->GetName();
		const char *pszValue = pSubKey->GetString();
		if ( !pszName || !pszValue )
			continue;

		if ( V_stricmp( pszName, "Class" ) )
			continue;

		for ( IBotAIRegister *pRegister = IBotAIRegister::GetHead(); pRegister; pRegister = pRegister->m_pNext )
		{
			if ( !V_stricmp( pszValue, pRegister->GetEntityClassName() ) )
			{
				m_iszClassName = AllocPooledString( pszValue );
				break;
			}
		}
	}

	return m_iszClassName != NULL_STRING;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
IDirectorSpawner *DirectorSpawner::ParseSpawner( KeyValues *pKeyValues )
{
	if ( pKeyValues )
	{
		const char *pszName = pKeyValues->GetName();
		if ( pszName )
		{
			if ( !V_stricmp( pszName, "AIBot" ) )
			{
				CDirectorAIBotSpawner *pSpawner = new CDirectorAIBotSpawner();
				if ( !pSpawner->Init( pKeyValues ) )
				{
					delete pSpawner;
#ifdef BMS_WIN32_SERVER
					return NULL;
#else
					pSpawner = NULL;
#endif
				}
				return pSpawner;
			}
		}
	}

	return NULL;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CDirectorAIBotSpawner::Spawn( const Vector &vecOrigin, const QAngle &angAngles, DirectorSpawnObjectList_t &spawned )
{
	if ( m_iszClassName != NULL_STRING )
	{
		CBaseEntity *pEntity = CreateEntityByName( STRING( m_iszClassName ) );
		if ( pEntity )
		{
			pEntity->SetAbsOrigin( vecOrigin );
			pEntity->SetAbsAngles( angAngles );
			pEntity->Spawn();

			spawned.AddToTail( std::make_shared< CDirectorSpawnObject >( pEntity ) );
			return true;
		}
	}

	return false;
}

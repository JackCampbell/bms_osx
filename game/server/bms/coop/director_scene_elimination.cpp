//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Elimination scene of the co-op director
//
//=============================================================================//

#include "cbase.h"
#include "coop/director.h"
#include "coop/director_scene_elimination.h"
#include "coop/director_spawners.h"
#include "coop/director_resource.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorElimnationScene::CDirectorElimnationScene()
 :	m_nTotalCount( 1 ),
	m_nMaxActive( 1 ),
	m_nSpawnedCount( 0 ),
	m_flSpawnRate( 1.0f )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorElimnationScene::~CDirectorElimnationScene()
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CDirectorElimnationScene::GetSceneID( void ) const
{
	return 1;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorElimnationScene::Init( KeyValues *pKeyValues )
{
	for ( KeyValues *pSubKey = pKeyValues->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
	{
		const char *pszName = pSubKey->GetName();
		if ( !pszName || !pszName[0] )
			continue;

		if ( !V_stricmp( pszName, "TotalCount" ) )
		{
			m_nTotalCount = pSubKey->GetInt() > 0 ? pSubKey->GetInt() : 1;
		}
		else if ( !V_stricmp( pszName, "MaxActive" ) )
		{
			m_nMaxActive = pSubKey->GetInt() > 0 ? pSubKey->GetInt() : 1;
		}
		else if ( !V_stricmp( pszName, "SpawnRate" ) )
		{
			m_flSpawnRate = pSubKey->GetFloat() < 0.0f ? 0.0f : pSubKey->GetFloat();
		}
		else
		{
			IDirectorSpawner *pSpawner = DirectorSpawner::ParseSpawner( pSubKey );
			if ( pSpawner )
			{
				m_pSpawner.reset( pSpawner );
			}
		}
	}

	int nTotalCount = m_nTotalCount;
	g_pDirectorResource->m_nSurivalRemainingBotCount = nTotalCount;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorElimnationScene::Shutdown( void )
{
	m_SpawnedObjects.RemoveAll();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CDirectorElimnationScene::Update( float flFrameTime )
{
	if ( !m_pSpawner )
		return DIRECTOR_SCENE_FAILED;

	int nAlive = 0;
	if ( m_SpawnedObjects.Count() < 1 )
	{
		if ( m_nSpawnedCount >= m_nTotalCount )
			return DIRECTOR_SCENE_COMPLETED;
	}
	else
	{
		FOR_EACH_VEC( m_SpawnedObjects, i )
		{
			if ( m_SpawnedObjects[i] && m_SpawnedObjects[i]->IsAlive() )
				nAlive++;
		}

		if ( m_nSpawnedCount >= m_nTotalCount && nAlive == 0 )
			return DIRECTOR_SCENE_COMPLETED;
	}

	if ( ( m_SpawnTimer.IsElapsed() || !m_SpawnTimer.HasStarted() ) && nAlive < m_nMaxActive )
	{
		Vector vecOrigin;
		QAngle angAngles;
		if ( g_pDirector->GenerateSpawnLocation( IDirector::SPAWN_LOCATION_PLAYER_BASES, 2048.0f, vecOrigin, angAngles, NULL, 5 ) )
		{
			DirectorSpawnObjectList_t spawned;
			if ( m_pSpawner->Spawn( vecOrigin, angAngles, spawned ) )
			{
				m_nSpawnedCount += spawned.Count();
				FOR_EACH_VEC( spawned, i )
				{
					if ( spawned[i]->IsValid() )
					{
						m_SpawnedObjects.AddToTail( spawned[i] );
					}
				}

				m_SpawnTimer.Start( m_flSpawnRate );
			}
		}
	}

	g_pDirectorResource->m_nSurivalRemainingBotCount = nAlive + ( m_nTotalCount - m_nSpawnedCount );
	return DIRECTOR_SCENE_RUNNING;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorElimnationScene::DebugDraw( float flX, float flY, int &nLine )
{
	NDebugOverlay::ScreenTextLine( flX, flY, nLine++, "Elimnation", 255, 255, 255, 150, NDEBUG_PERSIST_TILL_NEXT_SERVER );
}

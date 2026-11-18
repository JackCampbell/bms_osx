//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Survival scenario of the co-op director
//
//=============================================================================//

#include "cbase.h"
#include "coop/director_scenario_survival.h"
#include "coop/director_scene_elimination.h"
#include "coop/director_spawn_object.h"
#include "coop/director_resource.h"
#include "bm_mp_gamerules.h"
#include "nav_mesh.h"
#include "filesystem.h"
#include "KeyValues.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Until cb-weapons' bm_nav_mesh.h / bm_nav_area.h exist
class CBlackMesaNavArea : public CNavArea
{
};

class CBlackMesaNavMesh : public CNavMesh
{
public:
	void CollectPlayerBaseAreas( CUtlVector< CBlackMesaNavArea * > &areas ) const;
};

ConVar survival_wavecount( "survival_wavecount", "15", 0, "", true, 1.0f, true, 99.0f );
ConVar survival_nextwavetime( "survival_nextwavetime", "15", 0, "", true, 15.0f, true, 60.0f );
ConVar survival_sceneselectionfile( "survival_sceneselectionfile", "survival_scenes.txt", 0 );

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class T >
void CDirectorScenarioSurvival::CreateScene( KeyValues *pKeyValues )
{
	ScenePtr_t pScene( new T, []( IDirectorScene *pScene ) { pScene->Shutdown(); delete pScene; } );
	m_pScene = std::move( pScene );
	m_pScene->Init( pKeyValues );

	g_pDirectorResource->m_nActiveSceneID = m_pScene->GetSceneID();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::OnScenarioEnd( void )
{
	m_pScene.release();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::Shutdown( void )
{
	m_pScene.release();

	for ( SceneDef &scene : m_Scenes )
	{
		scene.pKeyValues->deleteThis();
		scene.pKeyValues = NULL;
	}

	m_Scenes.RemoveAll();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::DebugDraw( float flX, float flY, int &nLine )
{
	NDebugOverlay::ScreenTextLine( flX, flY, nLine++, "SURIVAL", 255, 255, 255, 150, NDEBUG_PERSIST_TILL_NEXT_SERVER );

	if ( m_pScene )
	{
		m_pScene->DebugDraw( flX, flY, ++nLine );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorScenarioSurvival::~CDirectorScenarioSurvival()
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CDirectorScenarioSurvival::CDirectorScenarioSurvival()
 :	m_nWave( 0 ),
	m_nWaveCount( 1 ),
	m_iCurrentScene( -1 )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::ShutdownScene( void )
{
	m_pScene.release();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::OnSceneStarted( void )
{
	m_NextWaveTimer.Invalidate();

	g_pDirectorResource->m_flCountdownTime = 0.0f;
	g_pDirectorResource->m_nStage = DIRECTOR_STAGE_ACTIVE;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::SpawnPlayerBase( void )
{
	CUtlVector< CBlackMesaNavArea * > areas;
	static_cast< CBlackMesaNavMesh * >( TheNavMesh )->CollectPlayerBaseAreas( areas );

	Vector vecOrigin( 0, 0, 0 );
	if ( areas.Count() )
	{
		CBlackMesaNavArea *pArea = areas[ RandomInt( 0, areas.Count() - 1 ) ];
		if ( pArea )
		{
			vecOrigin = pArea->GetCenter();
			vecOrigin.z -= 5.0f;
		}
	}

	CBaseEntity *pPlayerBase = CreateEntityByName( "entity_player_base" );
	if ( pPlayerBase )
	{
		pPlayerBase->SetAbsOrigin( vecOrigin );
		pPlayerBase->Spawn();

		m_pPlayerBase = std::make_shared< CDirectorSpawnObject >( pPlayerBase );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Collect the elimination scenes listed in survival_sceneselectionfile
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::Init( void )
{
	m_nWaveCount = survival_wavecount.GetInt();

	KeyValues *pSelection = new KeyValues( "SceneSelection" );
	if ( pSelection->LoadFromFile( g_pFullFileSystem, survival_sceneselectionfile.GetString(), "MOD" ) )
	{
		for ( KeyValues *pSubKey = pSelection->GetFirstSubKey(); pSubKey; pSubKey = pSubKey->GetNextKey() )
		{
			const char *pszScene = pSubKey->GetString();
			if ( !pszScene || !pszScene[0] )
				continue;

			char szFile[MAX_PATH];
			V_snprintf( szFile, sizeof( szFile ), "scripts/scenes/%s.txt", pszScene );
			if ( !g_pFullFileSystem->FileExists( szFile, "MOD" ) )
				continue;

			KeyValues *pScene = new KeyValues( "Scene" );
			if ( pScene->LoadFromFile( g_pFullFileSystem, szFile, "MOD" ) )
			{
				KeyValues *pSceneData = pScene->FindKey( "SceneData" );
				if ( pSceneData && !V_stricmp( pScene->GetString( "SceneId" ), "Elimination" ) )
				{
					SceneDef def;
					def.nSceneID = 1;
					def.pKeyValues = pSceneData->MakeCopy();
					m_Scenes.AddToTail( def );
					continue;
				}
			}

			pScene->deleteThis();
		}
	}

	pSelection->deleteThis();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CDirectorScenarioSurvival::LoadScene( int iScene )
{
	if ( m_Scenes.Count() <= 0 )
		return -1;

	int nSeed = m_Scenes.Count() & m_nWave;
	CUniformRandomStream random;
	random.SetSeed( nSeed );

	if ( iScene < 0 )
	{
		iScene = random.RandomInt( 0, m_Scenes.Count() - 1 );
	}

	CreateScene< CDirectorElimnationScene >( m_Scenes[iScene].pKeyValues );
	return iScene;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::OnScenarioBegin( void )
{
	SpawnPlayerBase();

	m_nWave = 0;
	g_pDirectorResource->m_nSurivalWaveIndex = 1;
	g_pDirectorResource->m_nSurivalWaveMaxCount = m_nWaveCount;

	m_iCurrentScene = LoadScene( -1 );

	g_pDirectorResource->m_nStage = DIRECTOR_STAGE_ACTIVE;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::OnSceneCompleted( bool bSuccess )
{
	float flDelay;
	if ( !bSuccess )
	{
		g_pDirectorResource->m_nStageRestartReason = DIRECTOR_RESTART_WAVE_FAILED;
		flDelay = survival_nextwavetime.GetFloat();
	}
	else
	{
		m_nWave++;
		if ( m_nWave >= m_nWaveCount )
		{
			dynamic_cast< CBM_MP_GameRules * >( g_pGameRules )->State_Transition( BM_MP_STATE_INTERMISSION );
			return;
		}

		g_pDirectorResource->m_nSurivalWaveIndex = m_nWave + 1;
		g_pDirectorResource->m_nStageRestartReason = DIRECTOR_RESTART_WAVE_CLEARED;
		m_iCurrentScene = -1;
		flDelay = survival_nextwavetime.GetFloat();
	}

	m_NextWaveTimer.Start( flDelay );

	g_pDirectorResource->m_flCountdownTime = gpGlobals->curtime + survival_nextwavetime.GetFloat();
	g_pDirectorResource->m_nStage = DIRECTOR_STAGE_COUNTDOWN;

	ShutdownScene();
	m_iCurrentScene = LoadScene( m_iCurrentScene );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::Update( float flFrameTime )
{
	if ( m_NextWaveTimer.HasStarted() )
	{
		if ( m_NextWaveTimer.IsElapsed() )
		{
			OnSceneStarted();
		}
		return;
	}

	if ( !m_pScene )
		return;

	switch ( m_pScene->Update( flFrameTime ) )
	{
	case DIRECTOR_SCENE_COMPLETED:
		OnSceneCompleted( true );
		break;

	case DIRECTOR_SCENE_FAILED:
		OnSceneCompleted( false );
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CDirectorScenarioSurvival::GetScenarioID( void ) const
{
	return 1;
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Survival scenario of the co-op director: players defend a base against waves of bots.
//			survival_scenes.txt lists scene names. Each is a file scripts/scenes/<name>.txt with
//			"SceneId" "Elimination" and "SceneData" { "TotalCount" "MaxActive" "SpawnRate"
//			"AIBot" { "Class" "<bot class name>" } }. Files that don't fit are skipped without a warning.
//
//=============================================================================//

#include "cbase.h"
#include "coop/director_scenario_survival.h"
#include "coop/director_scene_elimination.h"
#include "coop/director_spawn_object.h"
#include "coop/director_resource.h"
#include "bm_mp_gamerules.h"
#include "nav_mesh.h"
#include "bm_nav_area.h"
#include "bm_nav_mesh.h"
#include "filesystem.h"
#include "KeyValues.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar survival_wavecount( "survival_wavecount", "15", 0, "", true, 1.0f, true, 99.0f );	// read once, when the map starts
ConVar survival_nextwavetime( "survival_nextwavetime", "15", 0, "", true, 15.0f, true, 60.0f );	// seconds between waves; the first starts at once
ConVar survival_sceneselectionfile( "survival_sceneselectionfile", "survival_scenes.txt", 0 );

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class T >
void CDirectorScenarioSurvival::CreateScene( KeyValues *pKeyValues )
{
	ScenePtr_t pScene( new T, []( IDirectorScene *pScene ) { pScene->Shutdown(); delete pScene; } );
	m_pScene = std::move( pScene );
	m_pScene->Init( pKeyValues );

	g_pDirectorResource->SetActiveSceneID( m_pScene->GetSceneID() );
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
		nLine++;
		m_pScene->DebugDraw( flX, flY, nLine );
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
	g_pDirectorResource->SetStage( DIRECTOR_STAGE_ACTIVE );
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
		// Nav areas marked PLAYER_BASE. Without any, the base ends up at the map origin.
		CBlackMesaNavArea *pArea = areas[ RandomInt( 0, areas.Count() - 1 ) ];
		if ( pArea )
		{
			vecOrigin = pArea->GetCenter() - Vector( 0, 0, 5.0f );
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
			if ( !pScene->LoadFromFile( g_pFullFileSystem, szFile, "MOD" ) )
			{
				pScene->deleteThis();
				continue;
			}

			KeyValues *pSceneData = pScene->FindKey( "SceneData" );
			if ( !pSceneData )
			{
				pScene->deleteThis();
				continue;
			}

#ifdef _MSC_VER
			const char *pszSceneId = pScene->GetString( "SceneId" );
			if ( V_stricmp( pszSceneId, "Elimination" ) != 0 )
			{
				pScene->deleteThis();
				continue;
			}

			m_Scenes.AddToTail( { 1, pSceneData->MakeCopy() } );
#else
			if ( !V_stricmp( pScene->GetString( "SceneId" ), "Elimination" ) )
			{
				m_Scenes.AddToTail( { 1, pSceneData->MakeCopy() } );
			}
			else
			{
				pScene->deleteThis();
			}
#endif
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

	// The seed depends only on the wave and the number of scenes, so every game has the same order.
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
	int nWaveCount = m_nWaveCount;
	g_pDirectorResource->m_nSurivalWaveMaxCount = nWaveCount;

	m_iCurrentScene = LoadScene( -1 );

	g_pDirectorResource->SetStage( DIRECTOR_STAGE_ACTIVE );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CDirectorScenarioSurvival::OnSceneCompleted( bool bSuccess )
{
#ifdef _MSC_VER
	if ( bSuccess )
	{
		m_nWave++;
		if ( m_nWave >= m_nWaveCount )
		{
			dynamic_cast< CBM_MP_GameRules * >( g_pGameRules )->State_Transition( BM_MP_STATE_INTERMISSION );
			return;
		}

		g_pDirectorResource->SetSurvivalWaveIndex( m_nWave + 1 );
		g_pDirectorResource->SetStageRestartReason( DIRECTOR_RESTART_WAVE_CLEARED );
		m_iCurrentScene = -1;
	}
	else
	{
		g_pDirectorResource->SetStageRestartReason( DIRECTOR_RESTART_WAVE_FAILED );
	}
#else
	if ( !bSuccess )
	{
		g_pDirectorResource->SetStageRestartReason( DIRECTOR_RESTART_WAVE_FAILED );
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
		g_pDirectorResource->SetStageRestartReason( DIRECTOR_RESTART_WAVE_CLEARED );
		m_iCurrentScene = -1;
	}
#endif

	m_NextWaveTimer.Start( survival_nextwavetime.GetFloat() );

	g_pDirectorResource->m_flCountdownTime = survival_nextwavetime.GetFloat() + gpGlobals->curtime;
	g_pDirectorResource->SetStage( DIRECTOR_STAGE_COUNTDOWN );

	ShutdownScene();
	// A failed wave repeats the same scene.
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

#ifdef BMS_WIN32_SERVER
void CDirectorResource::SetSurvivalWaveIndex( int nWave )
{
	m_nSurivalWaveIndex = nWave;
}
#endif

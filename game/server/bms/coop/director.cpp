//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Co-op director. Made by the co-op game rules, which update it only while a round is running.
//			Survival is the only scenario it knows.
//
//=============================================================================//

#include "cbase.h"
#include "coop/director.h"
#include "coop/director_scenario_survival.h"
#include "NextBotManager.h"
#include "nav_mesh.h"
#include "nav_pathfind.h"
#include "bm_nav_area.h"
#include "entity_player_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar director_debug( "director_debug", "0", FCVAR_CHEAT );	// 1 = scenario and scene names on screen

IDirector *g_pDirector = nullptr;

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
template < class T >
void CBlackMesaDirector::CreateScenario( void )
{
	ScenarioPtr_t pScenario( new T, []( IDirectorScenario *pScenario ) { pScenario->Shutdown(); delete pScenario; } );
	m_pScenario = std::move( pScenario );
	m_pScenario->Init();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CBlackMesaDirector::CBlackMesaDirector()
{
	m_szUnknown04[0] = '\0';












#line 51 "/workspace/src/game/server/bms/coop/director.cpp"
	AssertFatal( g_pDirector == nullptr );
	g_pDirector = this;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CBlackMesaDirector::~CBlackMesaDirector()
{
	g_pDirector = nullptr;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::Init( void )
{
	CreateScenario< CDirectorScenarioSurvival >();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::Shutdown( void )
{
	m_pScenario.release();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::OnRoundBegin( void )
{
	TheNextBots().OnRoundRestart();
	m_pScenario->OnScenarioBegin();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::OnRoundEnd( void )
{
	m_pScenario->OnScenarioEnd();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::Update( float flFrameTime )
{
	m_pScenario->Update( flFrameTime );
}

//-----------------------------------------------------------------------------
// Purpose: Find a random spot in the nav areas within flMaxRange of the players or their bases, outside
//			the base itself and where nobody can see it
//-----------------------------------------------------------------------------
bool CBlackMesaDirector::GenerateSpawnLocation( ESpawnLocation eLocation, float flMaxRange, Vector &vecOrigin, QAngle &angAngles, CBaseEntity *pEntity, int nAttempts ) const
{
	CUtlVector< CBlackMesaNavArea * > startAreas;
	CBlackMesaNavArea::m_nNextGameVistedIndex++;

	switch ( eLocation )
	{
	case SPAWN_LOCATION_PLAYERS:
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
			if ( pPlayer && pPlayer->IsAlive() )
			if ( pPlayer->GetLastKnownArea() )
			{
				startAreas.AddToTail( static_cast< CBlackMesaNavArea * >( pPlayer->GetLastKnownArea() ) );
			}
		}
		break;

	case SPAWN_LOCATION_PLAYER_BASES:
		for ( int i = 0; i < IPlayerBaseAutoList::AutoList().Count(); i++ )
		{
			CEntityPlayerBase *pBase = static_cast< CEntityPlayerBase * >( IPlayerBaseAutoList::AutoList()[i] );
#ifdef _MSC_VER
			startAreas.AddToTail( static_cast< CBlackMesaNavArea * >( pBase->CBaseCombatCharacter::GetLastKnownArea() ) );
#else
			startAreas.AddToTail( static_cast< CBlackMesaNavArea * >( pBase->GetLastKnownArea() ) );
#endif
		}
		break;
	}

	CUtlVector< CBlackMesaNavArea * > candidateAreas;
	for ( int i = 0; i < startAreas.Count(); i++ )
	{
		CUtlVector< CNavArea * > nearbyAreas;
		CollectSurroundingAreas( &nearbyAreas, startAreas[i], flMaxRange );

		for ( int j = 0; j < nearbyAreas.Count(); j++ )
		{
			CBlackMesaNavArea *pArea = static_cast< CBlackMesaNavArea * >( nearbyAreas[j] );
			if ( pArea && !pArea->IsGameVisited() )
			{
				pArea->MarkGameVisited();
				// PLAYER_BASE (bm_nav_area.cpp)
				if ( pArea->HasGameAttributes( 1 ) )
					continue;
				if ( pArea->HasPotentiallyVisibleActors() )
					continue;
				candidateAreas.AddToTail( pArea );
			}
		}
	}

	if ( candidateAreas.Count() )
	{
		for ( int i = 0; i < nAttempts; i++ )
		{
			int nIndex = (int)( RandomFloat( 0.0f, 1.0f ) * candidateAreas.Count() );
			if ( nIndex >= candidateAreas.Count() )
				nIndex = candidateAreas.Count() - 1;

			CBlackMesaNavArea *pArea = candidateAreas[nIndex];
			if ( !pArea )
				continue;

			Vector vecSpot = pArea->FindRandomSpot();
			if ( UTIL_EntityPlacementTest( pEntity, vecSpot, vecOrigin, false, MASK_NPCSOLID, NULL, 0.03125f ) )
			{
				angAngles = QAngle( 0, RandomFloat( 0.0f, 360.0f ), 0 );
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CBlackMesaDirector::GetScenarioID( void ) const
{
	if ( m_pScenario )
		return m_pScenario->GetScenarioID();

	return 0;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlackMesaDirector::DebugDraw( void )
{
	if ( !director_debug.GetBool() )
		return;

	int nLine = 6;
	NDebugOverlay::ScreenTextLine( 0.01f, 0.0f, nLine++, "------------ Director ------------", 255, 255, 255, 150, NDEBUG_PERSIST_TILL_NEXT_SERVER );
	m_pScenario->DebugDraw( 0.01f, 0.0f, ++nLine );
}

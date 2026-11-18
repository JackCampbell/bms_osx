//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Co-op director
//
//=============================================================================//

#include "cbase.h"
#include "coop/director.h"
#include "coop/director_scenario_survival.h"
#include "NextBotManager.h"
#include "nav_mesh.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar director_debug( "director_debug", "0", FCVAR_CHEAT );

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
// Purpose: Find a random spot in the nav areas within flMaxRange of the players
//-----------------------------------------------------------------------------
bool CBlackMesaDirector::GenerateSpawnLocation( ESpawnLocation eLocation, float flMaxRange, Vector &vecOrigin, QAngle &angAngles, CBaseEntity *pEntity, int nAttempts ) const
{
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

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shrinks engine dynamic lights (dlight_t) when the frame rate drops: full radius at
//			cl_dlight_manager_max_fps and above, nothing at cl_dlight_manager_min_fps and below.
//			Lights of CNewRenderer are not affected.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "iefx.h"
#include "dlight.h"
#include "c_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_dlight_manager_max_fps( "cl_dlight_manager_max_fps", "45", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_min_fps( "cl_dlight_manager_min_fps", "30", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_debug( "cl_dlight_manager_debug", "0", FCVAR_CHEAT | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_enable( "cl_dlight_manager_enable", "1", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );

extern ConVar bm_generating_menu_images;

class CDlightManager : public CAutoGameSystemPerFrame
{
public:
	CDlightManager() : CAutoGameSystemPerFrame( "CDlightManager" ), m_flLastUpdateTime( 0.0f ), m_flFPS( 0.0f ), m_flMultiplier( 0.0f )
	{
	}

	virtual void LevelInitPreEntity();
	virtual void PreRender();
	virtual void Update( float frametime );

private:
	float m_flLastUpdateTime;
	float m_flFPS;
	float m_flMultiplier;
	float m_flGoal;
};

static CDlightManager g_DlightManager;

void CDlightManager::LevelInitPreEntity()
{
	m_flLastUpdateTime = 0.0f;
	m_flFPS = 0.0f;
	// Dynamic lights start every map with no radius and grow in as the multiplier rises.
	m_flMultiplier = 0.0f;
}

void CDlightManager::PreRender()
{
	if ( !cl_dlight_manager_enable.GetBool() || bm_generating_menu_images.GetBool() || !C_BlackMesaPlayer::GetLocalBlackMesaPlayer() )
		return;

	if ( m_flMultiplier < 1.0f )
	{
		dlight_t *pLights[MAX_DLIGHTS];
		int nLights = effects->CL_GetActiveDLights( pLights );
		for ( int i = 0; i < nLights; i++ )
		{
			// Written into the light itself and never undone. Code that keeps a dlight alive must set its
			// radius every frame or the light shrinks a little more with each frame.
			pLights[i]->radius *= m_flMultiplier;
		}
	}
}

void CDlightManager::Update( float frametime )
{
	if ( !cl_dlight_manager_enable.GetBool() || bm_generating_menu_images.GetBool() || !C_BlackMesaPlayer::GetLocalBlackMesaPlayer() )
		return;

	if ( cl_dlight_manager_min_fps.GetFloat() >= cl_dlight_manager_max_fps.GetFloat() )
	{
		// Setting min_fps to max_fps or higher switches all dynamic lights off.
		m_flMultiplier = 0.0f;
		return;
	}

	float flTime = gpGlobals->realtime;
	float flDelta = flTime - m_flLastUpdateTime;
	m_flFPS = ( flDelta <= 0.0f ) ? cl_dlight_manager_max_fps.GetFloat() : 1.0f / flDelta;
	m_flLastUpdateTime = flTime;

	float flFPS = clamp( m_flFPS, cl_dlight_manager_min_fps.GetFloat(), cl_dlight_manager_max_fps.GetFloat() );
	if ( flFPS == cl_dlight_manager_max_fps.GetFloat() )
	{
		m_flGoal = 1.0f;
	}
	else
	{
		m_flGoal = 1.0f - ( cl_dlight_manager_max_fps.GetFloat() - flFPS ) / ( cl_dlight_manager_max_fps.GetFloat() - cl_dlight_manager_min_fps.GetFloat() );
	}

	if ( m_flMultiplier != m_flGoal )
	{
		m_flMultiplier = Lerp( flDelta * 2.0f, m_flMultiplier, m_flGoal );
		if ( fabs( m_flMultiplier - m_flGoal ) < 0.01 )
		{
			m_flMultiplier = m_flGoal;
		}
	}

	if ( cl_dlight_manager_debug.GetBool() )
	{
		engine->Con_NPrintf( cl_dlight_manager_debug.GetInt(), "Multiplier: %f, Goal: %f", m_flMultiplier, m_flGoal );
	}
}

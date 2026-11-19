//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Scales dynamic light radii down when the framerate drops.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "iefx.h"
#include "dlight.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_dlight_manager_max_fps( "cl_dlight_manager_max_fps", "45", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_min_fps( "cl_dlight_manager_min_fps", "30", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_debug( "cl_dlight_manager_debug", "0", FCVAR_CHEAT | FCVAR_CLIENTDLL );
ConVar cl_dlight_manager_enable( "cl_dlight_manager_enable", "1", FCVAR_ARCHIVE | FCVAR_CLIENTDLL );

extern ConVar bm_generating_menu_images;

// Typed local player accessor of the Black Mesa player (client link slot 210).
extern C_BasePlayer *GetLocalBlackMesaPlayer();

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
	m_flMultiplier = 0.0f;
}

void CDlightManager::PreRender()
{
	if ( !cl_dlight_manager_enable.GetBool() || bm_generating_menu_images.GetBool() || !GetLocalBlackMesaPlayer() )
		return;

	if ( m_flMultiplier < 1.0f )
	{
		dlight_t *pLights[MAX_DLIGHTS];
		int nLights = effects->CL_GetActiveDLights( pLights );
		for ( int i = 0; i < nLights; i++ )
		{
			pLights[i]->radius *= m_flMultiplier;
		}
	}
}

void CDlightManager::Update( float frametime )
{
	if ( !cl_dlight_manager_enable.GetBool() )
		return;

	if ( bm_generating_menu_images.GetBool() )
		return;

	if ( !GetLocalBlackMesaPlayer() )
		return;

	if ( cl_dlight_manager_max_fps.GetFloat() > cl_dlight_manager_min_fps.GetFloat() )
	{
		float flTime = gpGlobals->realtime;
		float flDelta = flTime - m_flLastUpdateTime;
		m_flFPS = ( flDelta > 0.0f ) ? 1.0f / flDelta : cl_dlight_manager_max_fps.GetFloat();
		m_flLastUpdateTime = flTime;

		float flGoal = 1.0f;
		float flFPS = clamp( m_flFPS, cl_dlight_manager_min_fps.GetFloat(), cl_dlight_manager_max_fps.GetFloat() );
		if ( flFPS == cl_dlight_manager_max_fps.GetFloat() )
		{
			m_flGoal = 1.0f;
		}
		else
		{
			flGoal = ( cl_dlight_manager_max_fps.GetFloat() - flFPS ) / ( cl_dlight_manager_min_fps.GetFloat() - cl_dlight_manager_max_fps.GetFloat() ) + 1.0f;
			m_flGoal = flGoal;
		}

		if ( m_flMultiplier != flGoal )
		{
			float flMultiplier = Lerp( flDelta * 2.0f, m_flMultiplier, flGoal );
			if ( fabs( flMultiplier - flGoal ) < 0.01f )
			{
				m_flMultiplier = flGoal;
			}
			else
			{
				m_flMultiplier = flMultiplier;
			}
		}

		if ( cl_dlight_manager_debug.GetBool() )
		{
			engine->Con_NPrintf( cl_dlight_manager_debug.GetInt(), "Multiplier: %f, Goal: %f", m_flMultiplier, m_flGoal );
		}
	}
	else
	{
		m_flMultiplier = 0.0f;
	}
}

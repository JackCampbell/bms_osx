//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Light editor helpers drawn by the deferred renderer.
//
//=============================================================================//

#include "cbase.h"
#include "newrenderer.h"
#include "newpostprocess.h"
#include "c_newxog.h"
#include "debugoverlay_shared.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar le_config_selected_sphere_size( "le_config_selected_sphere_size", "20", 0, "Size of sphere shown around selected Light" );
ConVar xe_config_selected_sphere_size( "xe_config_selected_sphere_size", "20", 0, "Size of sphere shown around selected Xog" );

void CNewRenderer::DrawEditorSelection( const CViewSetup &view, bool bDraw, int nPass )
{
	if ( bDraw != true || nPass != 0 )
		return;

	float flRadius = le_config_selected_sphere_size.GetFloat() * 0.5f;
	for ( int i = 0; i < m_PointLights.Count(); i++ )
	{
		newLightPoint_t *pLight = m_PointLights[i];
		if ( !pLight->m_bEditorSelected )
			continue;

		NDebugOverlay::Sphere( pLight->m_vecOrigin, flRadius, pLight->m_vecColor.x * 255.0f, pLight->m_vecColor.y * 255.0f, pLight->m_vecColor.z * 255.0f, true, gpGlobals->absoluteframetime );
	}

	for ( int i = 0; i < m_SpotLights.Count(); i++ )
	{
		newLightSpot_t *pLight = m_SpotLights[i];
		if ( !pLight->m_bEditorSelected )
			continue;

		NDebugOverlay::Sphere( pLight->m_vecOrigin, flRadius, pLight->m_vecColor.x * 255.0f, pLight->m_vecColor.y * 255.0f, pLight->m_vecColor.z * 255.0f, true, gpGlobals->absoluteframetime );
		NDebugOverlay::Axis( m_SpotLights[i]->m_vecOrigin, m_SpotLights[i]->m_Face.m_angAngles, 20.0f, true, 0.0f );
	}

	flRadius = xe_config_selected_sphere_size.GetFloat() * 0.5f;
	for ( int i = 0; i < g_NewPostProcess.m_XogVolumes.Count(); i++ )
	{
		if ( !g_NewPostProcess.m_XogVolumes[i]->m_bLEditorSelected )
			continue;

		newLightPoint_t *pLight = m_PointLights[i];
		NDebugOverlay::Sphere( pLight->m_vecOrigin, flRadius, pLight->m_vecColor.x * 255.0f, pLight->m_vecColor.y * 255.0f, pLight->m_vecColor.z * 255.0f, true, gpGlobals->absoluteframetime );
	}
}

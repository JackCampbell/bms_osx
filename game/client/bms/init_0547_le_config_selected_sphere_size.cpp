//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Light editor helpers drawn by the deferred renderer: a sphere around each selected light or xog
//			volume. The two sizes are diameters in units.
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
	if ( !bDraw || nPass != 0 )
		return;

	float flRadius = le_config_selected_sphere_size.GetFloat() * 0.5f;
	for ( int i = 0; i < m_PointLights.Count(); i++ )
	{
		newLightPoint_t *pLight = m_PointLights[i];
		if ( !pLight->m_bEditorSelected )
			continue;

		Vector vecColor = pLight->m_vecColor * 255.0f;
		NDebugOverlay::Sphere( pLight->m_vecOrigin, flRadius, (int)vecColor.x, (int)vecColor.y, (int)vecColor.z, true, gpGlobals->absoluteframetime );
	}

	for ( int i = 0; i < m_SpotLights.Count(); i++ )
	{
		newLightSpot_t *pLight = m_SpotLights[i];
		if ( !pLight->m_bEditorSelected )
			continue;

		Vector vecColor = pLight->m_vecColor * 255.0f;
		NDebugOverlay::Sphere( pLight->m_vecOrigin, flRadius, (int)vecColor.x, (int)vecColor.y, (int)vecColor.z, true, gpGlobals->absoluteframetime );
		NDebugOverlay::Axis( m_SpotLights[i]->m_vecOrigin, m_SpotLights[i]->m_Face.m_angAngles, 20.0f, true, 0.0f );
	}

	flRadius = xe_config_selected_sphere_size.GetFloat() * 0.5f;
	for ( int i = 0; i < g_NewPostProcess.m_XogVolumes.Count(); i++ )
	{
		if ( !g_NewPostProcess.m_XogVolumes[i]->m_bLEditorSelected )
			continue;

		// Bug: takes color and place from point light number i instead of the xog volume. The sphere shows up at
		// an unrelated light, and with fewer lights than volumes this reads past the end of the list.
		Vector vecColor = m_PointLights[i]->m_vecColor * 255.0f;
		NDebugOverlay::Sphere( m_PointLights[i]->m_vecOrigin, flRadius, (int)vecColor.x, (int)vecColor.y, (int)vecColor.z, true, gpGlobals->absoluteframetime );
	}
}

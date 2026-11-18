//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Accessors for the code-created point lights of CNewRenderer
//			(newrenderer.h still types these fields as placeholders).
//
//=============================================================================//

#ifndef BMS_CODELIGHTS_H
#define BMS_CODELIGHTS_H
#ifdef _WIN32
#pragma once
#endif

#include "newrenderer.h"

// newLightPoint_t +0x8
inline Vector &CodeLightOrigin( newLightPoint_t *pLight )
{
	return *reinterpret_cast< Vector * >( pLight->m_nUnknown08 );
}

// newLightPoint_t +0x34
inline float &CodeLightUnknown34( newLightPoint_t *pLight )
{
	return *reinterpret_cast< float * >( &pLight->m_nUnknown34[0] );
}

// newLightShadowFace_t +0x2c
inline Vector &CodeLightFaceOrigin( newLightShadowFace_t &face )
{
	return *reinterpret_cast< Vector * >( &face.m_nParams[3] );
}

// newCodeLight_Point_t +0x77c: the renderer frees the light after this time
inline float &CodeLightDieTime( newCodeLight_Point_t *pLight )
{
	return *reinterpret_cast< float * >( &pLight->m_Unknown77c[0] );
}

// newCodeLight_Point_t +0x7bc: light style (CNewRenderer::GetLightPreset)
inline int &CodeLightStyle( newCodeLight_Point_t *pLight )
{
	return *reinterpret_cast< int * >( &pLight->m_Unknown77c[0x40] );
}

inline void CodeLightSetOrigin( newLightPoint_t *pLight, Vector vecOrigin )
{
	CodeLightOrigin( pLight ) = vecOrigin;
	for ( int i = 0; i < 6; i++ )
	{
		*reinterpret_cast< Vector * >( reinterpret_cast< byte * >( pLight ) + 0x70 + i * sizeof( newLightShadowFace_t ) ) = CodeLightOrigin( pLight );
	}
}

// Six shadow faces around the light: 10 unit near plane, light range as far plane, 90 degree FOV.
inline void CodeLightEnableShadows( newLightPoint_t *pLight )
{
	for ( int i = 0; i < 6; i++ )
	{
		pLight->m_bFaceEnabled[i] = true;
	}

	for ( int i = 0; i < 6; i++ )
	{
		newLightShadowFace_t &face = pLight->m_Faces[i];
		*reinterpret_cast< Vector * >( reinterpret_cast< byte * >( pLight ) + 0x70 + i * sizeof( newLightShadowFace_t ) ) = CodeLightOrigin( pLight );
		face.m_nShadowType = pLight->m_bFaceEnabled[i] ? pLight->m_nUnknown34[1] + 1 : 0;
		face.m_flParams[4] = 10.0f;
		face.m_flParams[5] = pLight->m_flRange;
		face.m_flParams[6] = 90.0f;
		pLight->m_bFaceEnabled[i] = face.m_nShadowType > 0;
	}
}

// CNewRenderer +0xd7f48, compared against 20 when enabling code light shadows
inline int NewRendererUnknownd7f48( void )
{
	return *reinterpret_cast< int * >( reinterpret_cast< byte * >( &g_NewRenderer ) + 0xd7f48 );
}

inline void SetCodeLightOrigin( newLightPoint_t *pLight, const Vector &vecOrigin )
{
	if ( !pLight )
		return;

	CodeLightSetOrigin( pLight, vecOrigin );
}

#endif // BMS_CODELIGHTS_H

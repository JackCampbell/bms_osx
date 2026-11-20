//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Accessors for the code-created point lights of CNewRenderer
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
	return pLight->m_vecOrigin;
}

// newLightPoint_t +0x34
inline float &CodeLightUnknown34( newLightPoint_t *pLight )
{
	return *reinterpret_cast< float * >( &pLight->m_nUnknown34[0] );
}

// newLightShadowFace_t +0x2c
inline Vector &CodeLightFaceOrigin( newLightShadowFace_t &face )
{
	return face.m_vecOrigin;
}

// newCodeLight_Point_t +0x77c: the renderer frees the light after this time
inline float &CodeLightDieTime( newCodeLight_Point_t *pLight )
{
	return pLight->m_flDieTime;
}

// newCodeLight_Point_t +0x7bc: light style (CNewRenderer::GetLightPreset)
inline int &CodeLightStyle( newCodeLight_Point_t *pLight )
{
	return pLight->m_nLightStyle;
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
		pLight->m_bFaceEnabled[i] = pLight->m_Faces[i].m_nShadowType > 0;
	}
}

// CNewRenderer +0xd7f48, compared against 20 when enabling code light shadows
inline int NewRendererUnknownd7f48( void )
{
	return *reinterpret_cast< int * >( reinterpret_cast< byte * >( &g_NewRenderer ) + 0xd7f48 );
}

inline bool &CodeSpotLightActive( newLightSpot_t *pLight )
{
	return pLight->m_bActive;
}

inline Vector &CodeSpotLightOrigin( newLightSpot_t *pLight )
{
	return pLight->m_vecOrigin;
}

inline float &CodeSpotLightRange( newLightSpot_t *pLight )
{
	return pLight->m_flRange;
}

inline Vector &CodeSpotLightColor( newLightSpot_t *pLight )
{
	return pLight->m_vecColor;
}

inline float &CodeSpotLightIntensity( newLightSpot_t *pLight )
{
	return pLight->m_flMaxDist;
}

inline Vector &CodeSpotLightDirection( newLightSpot_t *pLight )
{
	return pLight->m_vecDirection;
}

// cone angles in radians
inline float &CodeSpotLightOuterAngle( newLightSpot_t *pLight )
{
	return pLight->m_flOuterAngle;
}

inline float &CodeSpotLightInnerAngle( newLightSpot_t *pLight )
{
	return pLight->m_flInnerAngle;
}

inline float &CodeSpotLightUnknown4c( newLightSpot_t *pLight )
{
	return pLight->m_flUnknown4c;
}

inline float &CodeSpotLightUnknown34( newLightSpot_t *pLight )
{
	return *reinterpret_cast< float * >( &pLight->m_nUnknown34 );
}

// Shadow face of a spot light: 1 unit near plane, light range as far plane, 90 degree FOV.
inline void CodeSpotLightEnableShadow( newLightSpot_t *pLight )
{
	newLightShadowFace_t &face = pLight->m_Face;
	face.m_flParams[4] = 1.0f;
	face.m_vecOrigin = pLight->m_vecOrigin;
	face.m_nShadowType = pLight->m_nUnknown60 + 1;
	face.m_flParams[6] = 90.0f;
	face.m_flParams[5] = pLight->m_flRange;
}

inline int &CodeSpotLightUnknown60( newLightSpot_t *pLight )
{
	return pLight->m_nUnknown60;
}

inline QAngle &CodeSpotLightAngles( newLightSpot_t *pLight )
{
	return pLight->m_Face.m_angAngles;
}

inline Vector &CodeSpotLightFaceOrigin( newLightSpot_t *pLight )
{
	return pLight->m_Face.m_vecOrigin;
}

inline int &CodeSpotLightStyle( newCodeLight_Spot_t *pLight )
{
	return pLight->m_nLightStyle;
}

inline Vector CodeLightAnglesToForward( QAngle angles )
{
	Vector vecForward;
	AngleVectors( angles, &vecForward );
	return vecForward;
}

inline void CodeSpotLightSetOriginAngles( newLightSpot_t *pLight, Vector vecOrigin, QAngle angles )
{
	CodeSpotLightOrigin( pLight ) = vecOrigin;
	Vector vecForward = CodeLightAnglesToForward( angles );
	CodeSpotLightDirection( pLight ) = vecForward.Normalized();
	CodeSpotLightFaceOrigin( pLight ) = CodeSpotLightOrigin( pLight );
	CodeSpotLightAngles( pLight ) = angles;
}

inline void SetCodeLightOrigin( newLightPoint_t *pLight, const Vector &vecOrigin )
{
	if ( !pLight )
		return;

	CodeLightSetOrigin( pLight, vecOrigin );
}

#endif // BMS_CODELIGHTS_H

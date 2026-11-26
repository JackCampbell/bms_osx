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

#ifdef _MSC_VER
FORCEINLINE void CodeLightSetOrigin( newLightPoint_t *pLight, const Vector &vecOrigin )
#else
inline void CodeLightSetOrigin( newLightPoint_t *pLight, Vector vecOrigin )
#endif
{
	pLight->SetOrigin( vecOrigin );
}

// Six shadow faces around the light: 10 unit near plane, light range as far plane, 90 degree FOV.
FORCEINLINE void CodeLightEnableShadows( newLightPoint_t *pLight )
{
	pLight->EnableShadows();
}

// CNewRenderer +0xd7f48, compared against 20 when enabling code light shadows
inline int NewRendererUnknownd7f48( void )
{
#ifdef PLATFORM_64BITS
	return g_NewRenderer.NumFreeMediumShadowSlots();	// that field
#else
	return *reinterpret_cast< int * >( reinterpret_cast< byte * >( &g_NewRenderer ) + 0xd7f48 );
#endif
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
FORCEINLINE void CodeSpotLightEnableShadow( newLightSpot_t *pLight )
{
	pLight->EnableShadow();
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
	vecForward.NormalizeInPlace();
	return vecForward;
}

#ifdef _MSC_VER
FORCEINLINE void CodeSpotLightSetOriginAngles( newLightSpot_t *pLight, const Vector &vecOrigin, const QAngle &angles )
{
	pLight->SetOriginAngles( vecOrigin, angles );
}
#else
inline void CodeSpotLightSetOriginAngles( newLightSpot_t *pLight, Vector vecOrigin, QAngle angles )
{
	CodeSpotLightOrigin( pLight ) = vecOrigin;
	CodeSpotLightDirection( pLight ) = CodeLightAnglesToForward( angles );
	CodeSpotLightFaceOrigin( pLight ) = CodeSpotLightOrigin( pLight );
	CodeSpotLightAngles( pLight ) = angles;
}
#endif

inline void SetCodeLightOrigin( newLightPoint_t *pLight, const Vector &vecOrigin )
{
	if ( !pLight )
		return;

	CodeLightSetOrigin( pLight, vecOrigin );
}

#endif // BMS_CODELIGHTS_H

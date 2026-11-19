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

// newLightShadowFace_t +0x2c
inline Vector &CodeLightFaceOrigin( newLightShadowFace_t &face )
{
	return *reinterpret_cast< Vector * >( &face.m_nParams[3] );
}

// newCodeLight_Point_t +0x7bc
inline int &CodeLightUnknown7bc( newCodeLight_Point_t *pLight )
{
	return *reinterpret_cast< int * >( &pLight->m_Unknown77c[0x40] );
}

inline void SetCodeLightOrigin( newLightPoint_t *pLight, const Vector &vecOrigin )
{
	if ( !pLight )
		return;

	CodeLightOrigin( pLight ) = vecOrigin;
	for ( int i = 0; i < 6; i++ )
	{
		CodeLightFaceOrigin( pLight->m_Faces[i] ) = CodeLightOrigin( pLight );
	}
}

#endif // BMS_CODELIGHTS_H

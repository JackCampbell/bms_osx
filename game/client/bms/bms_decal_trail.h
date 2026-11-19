//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decal trails: strips of a material laid along the surfaces a trace sweeps over
//
//=============================================================================//

#ifndef BMS_DECAL_TRAIL_H
#define BMS_DECAL_TRAIL_H
#ifdef _WIN32
#pragma once
#endif

#include "ehandle.h"

class C_EnvDecalTrailSystem;
class CGameTrace;
typedef CGameTrace trace_t;

struct DecalTrailParams_t
{
	const char	*m_pszDecal;
	const char	*m_pszMaterial;
	float		m_flLife;
	float		m_flWidth;
	float		m_flTexTile;
	bool		m_bFade;
	bool		m_bShrink;
	Vector		m_vecColor;
};

class CDecalTrail
{
public:
	CDecalTrail();

	// Reads $dtrail_life/width/textile/fade/shrink/color from the material.
	bool Init( const char *pszMaterial, const char *pszDecal );

	// The next trace starts a new trail.
	void Break();

	void AddTrace( trace_t &tr );

private:
	C_EnvDecalTrailSystem *CreateTrail( trace_t &tr );
	void ImpactDecal( trace_t &tr );
	void UpdateTrail( trace_t &tr );

	DecalTrailParams_t						m_Params;
	CHandle<C_EnvDecalTrailSystem>			m_hTrail;
	bool									m_bValid;
	bool									m_bBreak;
};

// Draws every live decal trail (world view).
void DrawDecalTrails();

#endif // BMS_DECAL_TRAIL_H

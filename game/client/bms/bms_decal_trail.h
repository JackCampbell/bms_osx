//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decal trails: strips of a material laid along the surfaces a trace sweeps over. The gluon beam
//			burns two of them. Call AddTrace every frame while firing and Break when firing stops.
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
	// Decal dropped at the start of the trail and now and then along it; NULL = none.
	const char	*m_pszDecal;
	const char	*m_pszMaterial;
	float		m_flLife;								// $dtrail_life, seconds, default 0.75
	float		m_flWidth;								// $dtrail_width, units, default 16
	float		m_flTexTile;							// $dtrail_textile, texture repeats per unit, default 0.01
	bool		m_bFade;								// $dtrail_fade, default 1
	bool		m_bShrink;								// $dtrail_shrink, gets narrower with age, default 1
	Vector		m_vecColor;								// $dtrail_color, default 1 1 1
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

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decal trails: strips of a material laid along the surfaces a trace sweeps over
//
//=============================================================================//

#include "cbase.h"
#include "bms_decal_trail.h"
#include "decals.h"
#include "engine/IStaticPropMgr.h"
#include "materialsystem/imesh.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vplane.h"
#include "worldsize.h"
#include "vstdlib/random.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void FormatViewModelAttachment( Vector &vOrigin, bool bInverse );

struct TrailPoint_t
{
	float	m_flTexCoord;
	float	m_flDieTime;
	float	m_flDist;
	Vector	m_vecNormal;
	Vector	m_vecPos;
	Vector	m_vecSide;
	Vector	m_vecUp;
};

class C_EnvDecalTrailSystem;
static CUtlVector<C_EnvDecalTrailSystem *> s_DecalTrails;

class C_EnvDecalTrailSystem : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_EnvDecalTrailSystem, C_BaseEntity );

	C_EnvDecalTrailSystem()
	{
		s_DecalTrails.AddToTail( this );
	}

	~C_EnvDecalTrailSystem()
	{
		m_Material.Shutdown();
		s_DecalTrails.FindAndRemove( this );
	}

	virtual void ClientThink()
	{
		while ( m_Points.Count() > 0 && m_Points[0].m_flDieTime <= gpGlobals->curtime )
		{
			m_Points.Remove( 0 );
		}

		if ( m_Points.Count() <= 0 )
		{
			ClientEntityList().AddToDeleteList( this );
		}
	}

	virtual bool ShouldDraw() { return false; }

	void AddPoint( const trace_t &tr )
	{
		TrailPoint_t pt;
		pt.m_flDist = tr.plane.dist;
		pt.m_vecNormal = tr.plane.normal;
		// 2 units off the surface, then moved so that it lines up with the beam drawn in the view model's FOV.
		pt.m_vecPos = tr.endpos + pt.m_vecNormal * 2.0f;
		FormatViewModelAttachment( pt.m_vecPos, false );

		if ( m_Points.Count() > 0 )
		{
			int iLast = m_Points.Count() - 1;
			if ( m_Points.IsValidIndex( iLast ) )
			{
				VectorAdd( m_Points[iLast].m_vecPos, pt.m_vecPos, pt.m_vecPos );
				pt.m_vecPos *= 0.5f;
				Vector vecDelta = m_Points[iLast].m_vecPos - pt.m_vecPos;
				CrossProduct( vecDelta, -pt.m_vecNormal, pt.m_vecSide );
				VectorNormalize( pt.m_vecSide );
				CrossProduct( -m_Points[iLast].m_vecNormal, pt.m_vecSide, pt.m_vecUp );
				VectorNormalize( pt.m_vecUp );
				m_flTexCoord += VectorNormalize( vecDelta ) * m_Params.m_flTexTile;

				m_Points[iLast].m_vecSide += pt.m_vecSide;
				m_Points[iLast].m_vecSide *= 0.5f;
				VectorNormalize( m_Points[iLast].m_vecSide );
			}
		}

		pt.m_flDieTime = gpGlobals->curtime + m_Params.m_flLife;
		pt.m_flTexCoord = m_flTexCoord;
		m_Points.AddToTail( pt );
	}

	void DrawTrail();
	bool GetLastPoint( VPlane &plane, Vector &vecPos );

	float						m_flTexCoord;
	DecalTrailParams_t			m_Params;
	CMaterialReference			m_Material;
	CUtlVector<TrailPoint_t>	m_Points;
};

CDecalTrail::CDecalTrail()
{
	m_bValid = false;
	m_bBreak = true;
}

bool CDecalTrail::Init( const char *pszMaterial, const char *pszDecal )
{
	m_bValid = false;

	IMaterial *pMaterial = materials->FindMaterial( pszMaterial, TEXTURE_GROUP_CLIENT_EFFECTS, true, NULL );
	if ( pMaterial && !pMaterial->IsErrorMaterial() )
	{
		m_bValid = true;
		m_Params.m_pszMaterial = pszMaterial;
		m_Params.m_pszDecal = pszDecal;

		bool bFound;
		IMaterialVar *pVar = pMaterial->FindVar( "$dtrail_life", &bFound, false );
		m_Params.m_flLife = ( bFound && pVar ) ? pVar->GetFloatValue() : 0.75;

		pVar = pMaterial->FindVar( "$dtrail_width", &bFound, false );
		m_Params.m_flWidth = ( bFound && pVar ) ? pVar->GetFloatValue() : 16.0f;

		pVar = pMaterial->FindVar( "$dtrail_textile", &bFound, false );
		m_Params.m_flTexTile = ( bFound && pVar ) ? pVar->GetFloatValue() : 0.01f;

		pVar = pMaterial->FindVar( "$dtrail_fade", &bFound, false );
		m_Params.m_bFade = ( ( bFound && pVar ) ? pVar->GetIntValue() : 1 ) != 0;

		pVar = pMaterial->FindVar( "$dtrail_shrink", &bFound, false );
		m_Params.m_bShrink = ( ( bFound && pVar ) ? pVar->GetIntValue() : 1 ) != 0;

		pVar = pMaterial->FindVar( "$dtrail_color", &bFound, false );
		if ( bFound && pVar )
		{
			pVar->GetVecValue( m_Params.m_vecColor.Base(), 3 );
		}
		else
		{
			m_Params.m_vecColor.Init( 1.0f, 1.0f, 1.0f );
		}
		return true;
	}

	return false;
}

void CDecalTrail::Break()
{
	m_bBreak = true;
}

void CDecalTrail::ImpactDecal( trace_t &tr )
{
	if ( tr.fraction == 1.0f || !m_Params.m_pszDecal )
		return;

	int nDecal = decalsystem->GetDecalIndexForName( m_Params.m_pszDecal );
	if ( nDecal == -1 )
		return;

	if ( tr.hitbox != 0 )
	{
		staticpropmgr->AddDecalToStaticProp( tr.startpos, tr.endpos, tr.hitbox - 1, nDecal, false, tr );
	}
	else if ( tr.m_pEnt )
	{
		tr.m_pEnt->AddDecal( tr.startpos, tr.endpos, tr.endpos, tr.hitbox, nDecal, false, tr );
	}
}

void DrawDecalTrails()
{
	for ( int i = 0; i < s_DecalTrails.Count(); i++ )
	{
		s_DecalTrails[i]->DrawTrail();
	}
}

// Trails stick only to the map and to entities that never move, and not to the sky.
static bool IsStaticSurface( const trace_t &tr )
{
	if ( !( tr.surface.flags & SURF_SKY ) && ( tr.DidHitWorld() || ( tr.m_pEnt && tr.m_pEnt->GetMoveType() == MOVETYPE_NONE ) ) )
		return true;

	return false;
}

bool C_EnvDecalTrailSystem::GetLastPoint( VPlane &plane, Vector &vecPos )
{
	if ( m_Points.Count() > 0 )
	{
		plane.Init( m_Points.Tail().m_vecNormal, m_Points.Tail().m_flDist );
		vecPos = m_Points.Tail().m_vecPos;
		return true;
	}

	return false;
}

static inline C_EnvDecalTrailSystem *CreateDecalTrail( trace_t &tr, const DecalTrailParams_t &params )
{
	C_EnvDecalTrailSystem *pTrail = new C_EnvDecalTrailSystem;
	if ( pTrail )
	{
		if ( !pTrail->InitializeAsClientEntity( NULL, RENDER_GROUP_TRANSLUCENT_ENTITY ) )
		{
			ClientEntityList().AddToDeleteList( pTrail );
			return NULL;
		}

		pTrail->m_Params = params;
		pTrail->m_Material.Init( params.m_pszMaterial, TEXTURE_GROUP_CLIENT_EFFECTS );
		pTrail->SetAbsOrigin( tr.endpos );
		pTrail->SetBlocksLOS( false );
		pTrail->CollisionProp()->SetSolid( SOLID_NONE );
		pTrail->Spawn();
		pTrail->SetNextClientThink( CLIENT_THINK_ALWAYS );
		pTrail->AddPoint( tr );

		if ( params.m_pszDecal )
		{
			UTIL_DecalTrace( &tr, params.m_pszDecal );
		}
	}

	return pTrail;
}

void CDecalTrail::AddTrace( trace_t &tr )
{
	if ( !m_bValid )
		return;

	if ( !IsStaticSurface( tr ) || m_bBreak )
	{
		m_hTrail = NULL;
		m_bBreak = false;
		return;
	}

	C_EnvDecalTrailSystem *pTrail = m_hTrail;
	if ( !pTrail )
	{
		m_hTrail = CreateDecalTrail( tr, m_Params );
		return;
	}

	VPlane plane;
	Vector vecLastPos;
	if ( !pTrail->GetLastPoint( plane, vecLastPos ) )
	{
		m_hTrail = CreateDecalTrail( tr, m_Params );
		return;
	}

	Vector vecDir = tr.endpos - vecLastPos;
	float flDist = vecDir.NormalizeInPlace();
	// Less than 4 units: wait. More than 128: start a new trail. In between, a point every 2 units, found by
	// tracing from the start of the beam, so the strip follows corners.
	if ( flDist < 4.0f )
		return;

	if ( flDist > 128.0f )
	{
		m_hTrail = CreateDecalTrail( tr, m_Params );
		return;
	}

	C_EnvDecalTrailSystem *pCurrent = pTrail;
	CTraceFilterWorldAndPropsOnly filter;
	float flSteps = ceilf( flDist );
	for ( float t = 2.0f; t < flSteps; t += 2.0f )
	{
		Vector vecTraceDir = ( vecLastPos + vecDir * t ) - tr.startpos;
		VectorNormalize( vecTraceDir );

		trace_t trSurface;
		UTIL_TraceLine( tr.startpos, tr.startpos + vecTraceDir * MAX_TRACE_LENGTH, MASK_SOLID_BRUSHONLY, &filter, &trSurface );

		if ( IsStaticSurface( trSurface ) == true )
		{
			bool bBehind = plane.DistTo( trSurface.startpos ) < -0.01f;
			if ( pCurrent && !bBehind )
			{
				pCurrent->AddPoint( trSurface );
			}
			else
			{
				pCurrent = CreateDecalTrail( trSurface, m_Params );
				if ( pCurrent )
				{
					Vector vecUnused;
					pCurrent->GetLastPoint( plane, vecUnused );
				}
			}
		}
		else
		{
			pCurrent = NULL;
		}
	}

	m_hTrail = pCurrent;

	// One in five.
	if ( RandomInt( 0, 4 ) == 0 )
	{
		ImpactDecal( tr );
	}
}

void C_EnvDecalTrailSystem::DrawTrail()
{
	int nCount = m_Points.Count();
	if ( nCount < 2 )
		return;

	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_Material );

	CMeshBuilder meshBuilder;
	meshBuilder.Begin( pMesh, MATERIAL_TRIANGLE_STRIP, ( nCount - 1 ) * 2 );

	for ( int i = 1; i < nCount; i++ )
	{
		const TrailPoint_t &pt = m_Points[i];

		float flTexCoord = pt.m_flTexCoord;
		float flFrac = std::min( 1.0f, std::max( 0.0f, ( pt.m_flDieTime - gpGlobals->curtime ) / m_Params.m_flLife ) );
		float flAlpha = m_Params.m_bFade ? flFrac : 1.0f;
		float flWidth = m_Params.m_flWidth * 0.5f;
		if ( m_Params.m_bShrink )
		{
			flWidth *= flFrac;
		}

		Vector vecLeft, vecRight;
		VectorMA( pt.m_vecPos, flWidth, pt.m_vecSide, vecLeft );
		VectorMA( pt.m_vecPos, -flWidth, pt.m_vecSide, vecRight );

		meshBuilder.Position3fv( vecLeft.Base() );
		meshBuilder.Color4f( m_Params.m_vecColor.x, m_Params.m_vecColor.y, m_Params.m_vecColor.z, flAlpha );
		meshBuilder.TexCoord2f( 0, 0.0f, flTexCoord );
		meshBuilder.TexCoord2f( 1, 0.0f, flTexCoord );
		meshBuilder.TangentS3fv( pt.m_vecSide.Base() );
		meshBuilder.TangentT3fv( pt.m_vecUp.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Position3fv( vecRight.Base() );
		meshBuilder.Color4f( m_Params.m_vecColor.x, m_Params.m_vecColor.y, m_Params.m_vecColor.z, flAlpha );
		meshBuilder.TexCoord2f( 0, 1.0f, flTexCoord );
		meshBuilder.TexCoord2f( 1, 1.0f, flTexCoord );
		meshBuilder.TangentS3fv( pt.m_vecSide.Base() );
		meshBuilder.TangentT3fv( pt.m_vecUp.Base() );
		meshBuilder.AdvanceVertex();
	}

	meshBuilder.End( false, true );
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa bullet impact effects: per-material impact particles, ricochet tracers off
//			metal, gunshot water splashes and the LAV cannon's scorch decal.
//
//=============================================================================//

#include "cbase.h"
#include "fx_impact.h"
#include "fx.h"
#include "c_impact_effects.h"
#include "c_te_effect_dispatch.h"
#include "particles_new.h"
#include "decals.h"
#include "engine/IStaticPropMgr.h"
#include "fx_water.h"
#include "mathlib/vector4d.h"
#include "tier2/resourceprecacher.h"
#include "tier0/vprof.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Black Mesa's impact data carries the effect magnitude (fx_impact.cpp)
C_BaseEntity *ParseImpactData( const CEffectData &data, Vector *vecOrigin, Vector *vecStart, Vector *vecShotDir, short &nSurfaceProp, int &iMaterial, float &flMagnitude, int &iDamageType, int &iHitbox );
bool Impact( Vector &vecOrigin, Vector &vecStart, int iMaterial, float flMagnitude, int iDamageType, int iHitbox, C_BaseEntity *pEntity, trace_t &tr, int nFlags, int maxLODToDecal );

void SetImpactControlPoint( CNewParticleEffect *pEffect, int nPoint, const Vector &vecImpactPoint, const Vector &vecForward, C_BaseEntity *pEntity );
void FX_GetImpactSplashLighting( const Vector &position, Vector *color, float *luminosity );

// Impact particle per surface material (CHAR_TEX_*)
static const char *s_pszImpactEffect[26] =
{
	NULL,						// A
	NULL,						// B
	"impact_concrete",			// CHAR_TEX_CONCRETE
	"impact_dirt",				// CHAR_TEX_DIRT
	NULL,						// E
	NULL,						// F
	"impact_metal",				// CHAR_TEX_GRATE
	NULL,						// H
	NULL,						// I
	NULL,						// J
	NULL,						// K
	"impact_plastic",			// CHAR_TEX_PLASTIC
	"impact_metal",				// CHAR_TEX_METAL
	NULL,						// N
	"impact_dirt",				// CHAR_TEX_FOLIAGE
	"impact_metal",				// CHAR_TEX_COMPUTER
	NULL,						// Q
	NULL,						// R
	"impact_water",				// CHAR_TEX_SLOSH
	"impact_tile",				// CHAR_TEX_TILE
	NULL,						// U
	"impact_metal",				// CHAR_TEX_VENT
	"impact_wood",				// CHAR_TEX_WOOD
	NULL,						// X
	"impact_glass",				// CHAR_TEX_GLASS
	"warp_shield_impact",		// CHAR_TEX_WARPSHIELD
};

static int s_nImpactEffectIndex[ ARRAYSIZE( s_pszImpactEffect ) ];

PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheImpacts )
	for ( int i = 0; i < ARRAYSIZE( s_pszImpactEffect ); i++ )
	{
		if ( s_pszImpactEffect[i] )
		{
			PRECACHE_INDEX( PARTICLE_SYSTEM, s_pszImpactEffect[i], s_nImpactEffectIndex[i] );
		}
	}
	PRECACHE( GAMESOUND, "Water.BulletSplash" )
PRECACHE_REGISTER_END()

void GunshotSplashCallback( const CEffectData &data )
{
	trace_t tr;
	UTIL_TraceLine( data.m_vOrigin + data.m_vNormal, data.m_vOrigin - data.m_vNormal, MASK_SHOT | MASK_WATER, NULL, COLLISION_GROUP_NONE, &tr );
	if ( tr.fraction >= 1.0f && !tr.allsolid && !tr.startsolid )
		return;

	const char *pszEffect = ( data.m_fFlags & FX_WATER_IN_SLIME ) ? "impact_water_slime" : "impact_water";
	CSmartPtr<CNewParticleEffect> pEffect = CNewParticleEffect::Create( tr.m_pEnt, pszEffect );
	if ( pEffect->IsValid() )
	{
		Vector vecTint;
		float flLuminosity;
		Vector vecColor = engine->GetLightForPoint( data.m_vOrigin, true );
		UTIL_GetNormalizedColorTintAndLuminosity( vecColor, &vecTint, &flLuminosity );
		float flBlend = RandomFloat( 0.5f, 0.6f );
		vecColor = vecTint * flBlend + Vector( 1.0f - flBlend, 1.0f - flBlend, 1.0f - flBlend );
		flLuminosity = clamp( flLuminosity * 4.0f, 0.25f, 0.25f );

		SetImpactControlPoint( pEffect.GetObject(), 0, data.m_vOrigin, tr.plane.normal, tr.m_pEnt );
		SetImpactControlPoint( pEffect.GetObject(), 3, Vector( data.m_flScale, flLuminosity, data.m_flScale / 6.0f ), tr.plane.normal, tr.m_pEnt );
		if ( pEffect->m_pDef->ReadsControlPoint( 4 ) )
			pEffect->SetControlPoint( 4, vecColor );

		CLocalPlayerFilter filter;
		C_BaseEntity::EmitSound( filter, 0, "Water.BulletSplash", &data.m_vOrigin );
	}
}

// Impact particles and metal ricochets; false when the surface takes no effects
void ImpactCallback( const CEffectData &data )
{
	VPROF_BUDGET( "ImpactCallback", VPROF_BUDGETGROUP_PARTICLE_RENDERING );

	trace_t tr;
	Vector vecOrigin, vecStart, vecShotDir;
	int iMaterial, iDamageType, iHitbox;
	float flMagnitude;
	short nSurfaceProp;
	C_BaseEntity *pEntity = ParseImpactData( data, &vecOrigin, &vecStart, &vecShotDir, nSurfaceProp, iMaterial, flMagnitude, iDamageType, iHitbox );

	if ( !pEntity )
	{
		// This happens for impacts that occur on an object that's then destroyed.
		// Clear out the fraction so it uses the server's data
		tr.fraction = 1.0;
		PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
		return;
	}

	if ( Impact( vecOrigin, vecStart, iMaterial, flMagnitude, iDamageType, iHitbox, pEntity, tr, 0, ADDDECAL_TO_ALL_LODS ) )
	{
		if ( tr.surface.flags & ( SURF_SKY | SURF_NODRAW | SURF_HINT | SURF_SKIP ) )
			return;

		Vector vecReflect;
		float flDot = DotProduct( vecShotDir, tr.plane.normal );
		VectorMA( vecShotDir, -2.0f * flDot, tr.plane.normal, vecReflect );
		vecReflect += RandomVector( -0.1f, 0.1f );
		VectorNormalize( vecReflect );

		Vector vecShotBackward;
		VectorMultiply( vecShotDir, -1.0f, vecShotBackward );
		Vector vecImpactPoint;
		vecImpactPoint = ( tr.fraction != 1.0f ) ? tr.endpos : vecOrigin;

		int nRicochetChance;
		switch ( iMaterial )
		{
		case CHAR_TEX_GRATE:
		case CHAR_TEX_METAL:
		case CHAR_TEX_COMPUTER:
		case CHAR_TEX_VENT:
			nRicochetChance = 4;
			break;
		default:
			nRicochetChance = 0;
			break;
		}

		if ( random->RandomInt( 1, 10 ) <= nRicochetChance )
		{
			trace_t trRicochet;
			UTIL_TraceLine( vecImpactPoint, vecImpactPoint + vecReflect * 8192.0f, MASK_SHOT, pEntity, COLLISION_GROUP_NONE, &trRicochet );
			UTIL_Tracer( trRicochet.startpos, trRicochet.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true, NULL, 0 );
		}

		if ( iMaterial < 'A' || iMaterial > 'Z' )
		{
			DevMsg( "Invalid surface property.  Double-check surfaceproperties_manifest.txt\n" );
			return;
		}

		int nIndex = iMaterial - 'A';
		if ( s_pszImpactEffect[nIndex] )
		{
			CSmartPtr<CNewParticleEffect> pEffect = CNewParticleEffect::CreatePrecached( NULL, s_nImpactEffectIndex[nIndex] );
			if ( pEffect->IsValid() )
			{
				SetImpactControlPoint( pEffect.GetObject(), 0, vecImpactPoint, tr.plane.normal, tr.m_pEnt );
				SetImpactControlPoint( pEffect.GetObject(), 1, vecImpactPoint, vecReflect, tr.m_pEnt );
				SetImpactControlPoint( pEffect.GetObject(), 2, vecImpactPoint, vecShotBackward, tr.m_pEnt );
				if ( pEffect->m_pDef->ReadsControlPoint( 4 ) )
				{
					Vector vecColor;
					GetColorForSurface( &tr, &vecColor );
					pEffect->SetControlPoint( 4, vecColor );
				}
			}
		}

	}

	PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
}

DECLARE_CLIENT_EFFECT( "Impact", ImpactCallback );

void SetImpactControlPoint( CNewParticleEffect *pEffect, int nPoint, const Vector &vecImpactPoint, const Vector &vecForward, C_BaseEntity *pEntity )
{
	Vector vecImpactY, vecImpactZ;
	VectorVectors( vecForward, vecImpactY, vecImpactZ );
	vecImpactY *= -1.0f;

	pEffect->SetControlPoint( nPoint, vecImpactPoint );
	pEffect->SetControlPointOrientation( nPoint, vecForward, vecImpactY, vecImpactZ );
	pEffect->SetControlPointEntity( nPoint, pEntity );
}

void ImpactCallback( const CEffectData &data, trace_t &tr, int nFlags )
{
	VPROF_BUDGET( "ImpactCallback", VPROF_BUDGETGROUP_PARTICLE_RENDERING );

	Vector vecOrigin, vecStart, vecShotDir;
	int iMaterial, iDamageType, iHitbox;
	float flMagnitude;
	short nSurfaceProp;
	C_BaseEntity *pEntity = ParseImpactData( data, &vecOrigin, &vecStart, &vecShotDir, nSurfaceProp, iMaterial, flMagnitude, iDamageType, iHitbox );

	if ( !pEntity )
	{
		tr.fraction = 1.0;
		PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
		return;
	}

	if ( Impact( vecOrigin, vecStart, iMaterial, flMagnitude, iDamageType, iHitbox, pEntity, tr, nFlags, ADDDECAL_TO_ALL_LODS ) )
	{
		if ( tr.surface.flags & ( SURF_SKY | SURF_NODRAW | SURF_HINT | SURF_SKIP ) )
			return;

		Vector vecReflect;
		float flDot = DotProduct( vecShotDir, tr.plane.normal );
		VectorMA( vecShotDir, -2.0f * flDot, tr.plane.normal, vecReflect );
		vecReflect += RandomVector( -0.1f, 0.1f );
		VectorNormalize( vecReflect );

		Vector vecShotBackward;
		VectorMultiply( vecShotDir, -1.0f, vecShotBackward );
		Vector vecImpactPoint;
		vecImpactPoint = ( tr.fraction != 1.0f ) ? tr.endpos : vecOrigin;

		int nRicochetChance;
		switch ( iMaterial )
		{
		case CHAR_TEX_GRATE:
		case CHAR_TEX_METAL:
		case CHAR_TEX_COMPUTER:
		case CHAR_TEX_VENT:
			nRicochetChance = 4;
			break;
		default:
			nRicochetChance = 0;
			break;
		}

		if ( random->RandomInt( 1, 10 ) <= nRicochetChance )
		{
			trace_t trRicochet;
			UTIL_TraceLine( vecImpactPoint, vecImpactPoint + vecReflect * 8192.0f, MASK_SHOT, pEntity, COLLISION_GROUP_NONE, &trRicochet );
			UTIL_Tracer( trRicochet.startpos, trRicochet.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true, NULL, 0 );
		}

		if ( iMaterial < 'A' || iMaterial > 'Z' )
		{
			DevMsg( "Invalid surface property.  Double-check surfaceproperties_manifest.txt\n" );
			return;
		}

		int nIndex = iMaterial - 'A';
		if ( s_pszImpactEffect[nIndex] )
		{
			CSmartPtr<CNewParticleEffect> pEffect = CNewParticleEffect::CreatePrecached( NULL, s_nImpactEffectIndex[nIndex] );
			if ( pEffect->IsValid() )
			{
				SetImpactControlPoint( pEffect.GetObject(), 0, vecImpactPoint, tr.plane.normal, tr.m_pEnt );
				SetImpactControlPoint( pEffect.GetObject(), 1, vecImpactPoint, vecReflect, tr.m_pEnt );
				SetImpactControlPoint( pEffect.GetObject(), 2, vecImpactPoint, vecShotBackward, tr.m_pEnt );
				if ( pEffect->m_pDef->ReadsControlPoint( 4 ) )
				{
					Vector vecColor;
					GetColorForSurface( &tr, &vecColor );
					pEffect->SetControlPoint( 4, vecColor );
				}
			}
		}

	}

	PlayImpactSound( pEntity, tr, vecOrigin, nSurfaceProp );
}

void ImpactLavCallback( const CEffectData &data )
{
	trace_t tr;
	ImpactCallback( data, tr, IMPACT_NODECAL );
	if ( tr.fraction >= 1.0f && !tr.allsolid && !tr.startsolid )
		return;

	Vector vecOrigin, vecStart, vecShotDir;
	int iMaterial, iDamageType, iHitbox;
	float flMagnitude;
	short nSurfaceProp;
	C_BaseEntity *pEntity = ParseImpactData( data, &vecOrigin, &vecStart, &vecShotDir, nSurfaceProp, iMaterial, flMagnitude, iDamageType, iHitbox );
	if ( !pEntity )
		return;

	vecShotDir = vecOrigin - vecStart;
	float flLength = VectorNormalize( vecShotDir );
	Vector vecTraceEnd;
	VectorMA( vecStart, flLength + 8.0f, vecShotDir, vecTraceEnd );

	int nDecal = decalsystem->GetDecalIndexForName( decalsystem->TranslateDecalForGameMaterial( "LavScorch", iMaterial ) );
	if ( nDecal == -1 )
		return;

	if ( pEntity->entindex() == 0 && iHitbox != 0 )
	{
		staticpropmgr->AddDecalToStaticProp( vecStart, vecTraceEnd, iHitbox - 1, nDecal, true, tr );
	}
	else
	{
		pEntity->AddDecal( vecStart, vecTraceEnd, vecOrigin, iHitbox, nDecal, true, tr, ADDDECAL_TO_ALL_LODS );
	}
}

DECLARE_CLIENT_EFFECT( "ImpactLav", ImpactLavCallback );
DECLARE_CLIENT_EFFECT( "gunshotsplash", GunshotSplashCallback );

void FX_GetImpactSplashLighting( const Vector &position, Vector *color, float *luminosity )
{
	Vector vecTint;
	UTIL_GetNormalizedColorTintAndLuminosity( engine->GetLightForPoint( position, true ), &vecTint, luminosity );

	float flBlend = RandomFloat( 0.5f, 0.6f );
	*color = vecTint * flBlend + Vector( 1.0f - flBlend, 1.0f - flBlend, 1.0f - flBlend );
	*luminosity = clamp( *luminosity * 4.0f, 0.25f, 0.25f );
}

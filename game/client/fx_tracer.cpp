//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//
#include "cbase.h"
#include "fx.h"
#include "c_te_effect_dispatch.h"
#include "basecombatweapon_shared.h"
#include "baseviewmodel_shared.h"
#include "particles_new.h"
#include "c_bms_player.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar r_drawtracers( "r_drawtracers", "1", FCVAR_CHEAT );
static ConVar r_drawtracers_firstperson( "r_drawtracers_firstperson", "1", 0 );

#define	TRACER_SPEED			5000 
#define TRACER_START_OFFSET		24

void FormatViewModelAttachment( Vector &vOrigin, bool bInverse );

//-----------------------------------------------------------------------------
// Purpose: The entity a tracer should start from: the view model when the
//			weapon is held by the player we are looking through.
//-----------------------------------------------------------------------------
C_BaseEntity *GetTracerEntity( const CEffectData &data )
{
	C_BaseEntity *pEnt = data.GetEntity();
	C_BasePlayer *pPlayer = GetLocalOrObservedPlayer();
	if ( pEnt )
	{
		C_BaseCombatWeapon *pWpn = pEnt->MyCombatWeaponPointer();
		if ( pWpn )
		{
			if ( pWpn->IsCarriedByLocalPlayer() )
			{
				C_BaseEntity *pOwner = pWpn->GetOwner();
				if ( !pOwner || !pOwner->IsPlayer() )
					return pEnt;

				pPlayer = static_cast< C_BasePlayer * >( pOwner );
			}
			else if ( pWpn->GetOwner() != pPlayer || !pPlayer )
			{
				return pEnt;
			}

			C_BaseViewModel *pViewModel = pPlayer->GetViewModel( 0, true );
			if ( pViewModel )
				return pViewModel;
		}
	}

	return pEnt;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Vector GetTracerOrigin( const CEffectData &data )
{
	Vector vecStart = data.m_vStart;
	QAngle vecAngles;

	// Attachment?
	if ( data.m_fFlags & TRACER_FLAG_USEATTACHMENT )
	{
		C_BaseEntity *pEnt = data.GetEntity();
		if ( pEnt )
		{
			int iAttachment = data.m_nAttachmentIndex;
			if ( !pEnt->GetAttachment( iAttachment, vecStart, vecAngles ) )
			{
				DevMsg( "GetTracerOrigin: Couldn't find attachment %d on model %s\n", iAttachment, 
					modelinfo->GetModelName( pEnt->GetModel() ) );
				return vecStart;
			}
		}
	}

	Vector vecDir;
	VectorSubtract( data.m_vOrigin, data.m_vStart, vecDir );
	vecDir.NormalizeInPlace();
	VectorMA( vecStart, TRACER_START_OFFSET, vecDir, vecStart );

	return vecStart;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void TracerCallback( const CEffectData &data )
{
	C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
	if ( !player )
		return;

	if ( !r_drawtracers.GetBool() )
		return;

	if ( !r_drawtracers_firstperson.GetBool() )
	{
		C_BaseEntity *pEnt = data.GetEntity();
		C_BaseAnimating *pAnimating = pEnt ? pEnt->GetBaseAnimating() : NULL;
		if ( pAnimating && pAnimating->IsViewModel() )
			return;
	}

	// Grab the data
	Vector vecStart = GetTracerOrigin( data );
	float flVelocity = data.m_flScale;
	bool bWhiz = (data.m_fFlags & TRACER_FLAG_WHIZ);
	int iEntIndex = data.entindex();

	if ( IsPlayerIndex( iEntIndex ) && C_BasePlayer::IsLocalPlayer( C_BaseEntity::Instance( iEntIndex ) ) )
	{
		Vector	foo = data.m_vStart;
		QAngle	vangles;
		Vector	vforward, vright, vup;

		engine->GetViewAngles( vangles );
		AngleVectors( vangles, &vforward, &vright, &vup );

		VectorMA( data.m_vStart, 4, vright, foo );
		foo[2] -= 0.5f;

		FX_PlayerTracer( foo, (Vector&)data.m_vOrigin );
		return;
	}
	
	// Use default velocity if none specified
	if ( !flVelocity )
	{
		flVelocity = TRACER_SPEED;
	}

	// Do tracer effect
	FX_Tracer( (Vector&)vecStart, (Vector&)data.m_vOrigin, flVelocity, bWhiz );
}

DECLARE_CLIENT_EFFECT( "Tracer", TracerCallback );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void ParticleTracerCallback( const CEffectData &data )
{
	C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
	if ( !player )
		return;

	if ( !r_drawtracers.GetBool() )
		return;

	if ( !r_drawtracers_firstperson.GetBool() )
	{
		C_BaseEntity *pEnt = data.GetEntity();
		C_BaseAnimating *pAnimating = pEnt ? pEnt->GetBaseAnimating() : NULL;
		if ( pAnimating && pAnimating->IsViewModel() )
			return;
	}

	Vector vecStart;
	Vector vecEnd;

	C_BaseEntity *pEntity = data.GetEntity();
	if ( pEntity )
	{
		C_BaseAnimating *pAnimating = pEntity->GetBaseAnimating();
		C_BaseViewModel *pViewModel = NULL;
		C_BaseCombatWeapon *pWpn;
		if ( pAnimating && pAnimating->IsViewModel() )
		{
			pViewModel = static_cast< C_BaseViewModel * >( pAnimating );
			pWpn = pEntity->MyCombatWeaponPointer();
			vecStart = GetTracerOrigin( data );
			vecEnd = data.m_vOrigin;
			FormatViewModelAttachment( vecStart, true );
		}
		else
		{
			pWpn = pEntity->MyCombatWeaponPointer();
			if ( !pWpn )
				goto notviewmodel;

			vecStart = GetTracerOrigin( data );
			vecEnd = data.m_vOrigin;
		}

		DispatchParticleEffect( data.m_nHitBox, vecStart, vecEnd, vec3_angle );

		// Don't make whiz sounds for our own shots
		if ( pWpn && C_BasePlayer::IsLocalPlayer( pWpn->GetOwner() ) )
			return;

		if ( pViewModel && C_BasePlayer::IsLocalPlayer( pViewModel->GetOwner() ) )
			return;
	}
	else
	{
notviewmodel:
		vecStart = GetTracerOrigin( data );
		vecEnd = data.m_vOrigin;

		// Adjust view model tracers
		if ( data.entindex() && C_BasePlayer::IsLocalPlayer( pEntity ) )
		{
			QAngle	vangles;
			Vector	vforward, vright, vup;

			engine->GetViewAngles( vangles );
			AngleVectors( vangles, &vforward, &vright, &vup );

			VectorMA( data.m_vStart, 4, vright, vecStart );
			vecStart[2] -= 0.5f;
		}

		// Create the particle effect
		QAngle vecAngles;
		Vector vecToEnd = vecEnd - vecStart;
		VectorNormalize(vecToEnd);
		VectorAngles( vecToEnd, vecAngles );
		DispatchParticleEffect( data.m_nHitBox, vecStart, vecEnd, vecAngles );
	}

	if ( data.m_fFlags & TRACER_FLAG_WHIZ )
	{
		vecStart = data.m_vStart;
		FX_TracerSound( vecStart, vecEnd, TRACER_TYPE_DEFAULT );	
	}
}

DECLARE_CLIENT_EFFECT( "ParticleTracer", ParticleTracerCallback );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void TracerSoundCallback( const CEffectData &data )
{
	// Grab the data
	Vector vecStart = GetTracerOrigin( data );
	
	// Do tracer effect
	FX_TracerSound( vecStart, (Vector&)data.m_vOrigin, data.m_fFlags );
}

DECLARE_CLIENT_EFFECT( "TracerSound", TracerSoundCallback );

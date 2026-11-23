//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Implements the Sticky Bolt code. This constraints ragdolls to the world
//			after being hit by a crossbow bolt. If something here is acting funny
//			let me know - Adrian.
//
// $Workfile:     $
// $Date:         $
//
//-----------------------------------------------------------------------------
// $Log: $
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "c_basetempentity.h"
#include "fx.h"
#include "decals.h"
#include "iefx.h"
#include "engine/IEngineSound.h"
#include "materialsystem/imaterialvar.h"
#include "IEffects.h"
#include "engine/IEngineTrace.h"
#include "vphysics/constraints.h"
#include "engine/ivmodelinfo.h"
#include "tempent.h"
#include "c_te_legacytempents.h"
#include "engine/ivdebugoverlay.h"
#include "c_te_effect_dispatch.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern IPhysicsSurfaceProps *physprops;
IPhysicsObject *GetWorldPhysObject( void );

extern ITempEnts* tempents;

ConVar sk_detenator_bolt_client_lifetime( "sk_detenator_bolt_client_lifetime", "30", 0 );

#define CROSSBOW_BOLT_MODEL		"models/weapons/crossbow_bolt.mdl"

//-----------------------------------------------------------------------------
// Purpose: A bolt stuck in a moving entity; follows the bone it hit.
//-----------------------------------------------------------------------------
class C_Grenade_Bolt : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_Grenade_Bolt, C_BaseAnimating );

	virtual void	ClientThink( void );
	virtual void	NotifyBoneAttached( C_BaseAnimating* attachTarget );

private:
	float			m_flAttachTime;
};

void C_Grenade_Bolt::ClientThink( void )
{
	if ( m_pAttachedTo )
	{
		if ( sk_detenator_bolt_client_lifetime.GetFloat() < gpGlobals->curtime - m_flAttachTime )
		{
			ClientEntityList().AddToDeleteList( this );
			return;
		}

		if ( m_pAttachedTo->IsEffectActive( EF_NODRAW ) && !IsEffectActive( EF_NODRAW ) )
		{
			AddEffects( EF_NODRAW );
			UpdateVisibility();
		}
		else if ( !m_pAttachedTo->IsEffectActive( EF_NODRAW ) && IsEffectActive( EF_NODRAW ) && m_pAttachedTo != C_BasePlayer::GetLocalPlayer() )
		{
			RemoveEffects( EF_NODRAW );
			UpdateVisibility();
		}
	}

	if ( IsDormant() && !IsEffectActive( EF_NODRAW ) )
	{
		AddEffects( EF_NODRAW );
		UpdateVisibility();
	}
}

void C_Grenade_Bolt::NotifyBoneAttached( C_BaseAnimating* attachTarget )
{
	BaseClass::NotifyBoneAttached( attachTarget );

	m_flAttachTime = gpGlobals->curtime;
	SetNextClientThink( CLIENT_THINK_ALWAYS );
}

class CRagdollBoltEnumerator : public IPartitionEnumerator
{
public:
	//Forced constructor   
	CRagdollBoltEnumerator( Ray_t& shot, Vector vOrigin )
	{
		m_rayShot = shot;
		m_vWorld = vOrigin;
	}

	//Actual work code
	IterationRetval_t EnumElement( IHandleEntity *pHandleEntity )
	{
		C_BaseEntity *pEnt = ClientEntityList().GetBaseEntityFromHandle( pHandleEntity->GetRefEHandle() );
		if ( pEnt == NULL )
			return ITERATION_CONTINUE;

		C_BaseAnimating *pModel = static_cast< C_BaseAnimating * >( pEnt );

		if ( pModel == NULL )
			return ITERATION_CONTINUE;

		trace_t tr;
		enginetrace->ClipRayToEntity( m_rayShot, MASK_SHOT, pModel, &tr );

		IPhysicsObject	*pPhysicsObject = NULL;
		
		//Find the real object we hit.
		if( tr.physicsbone >= 0 )
		{
			if ( pModel->m_pRagdoll )
			{
				CRagdoll *pCRagdoll = dynamic_cast < CRagdoll * > ( pModel->m_pRagdoll );

				if ( pCRagdoll )
				{
					ragdoll_t *pRagdollT = pCRagdoll->GetRagdoll();

					if ( tr.physicsbone < pRagdollT->listCount )
					{
						pPhysicsObject = pRagdollT->list[tr.physicsbone].pObject;
					}
				}
			}
		}

		if ( pPhysicsObject == NULL )
			return ITERATION_CONTINUE;

		if ( tr.fraction < 1.0 )
		{
			IPhysicsObject *pReference = GetWorldPhysObject();

			if ( pReference == NULL || pPhysicsObject == NULL )
				 return ITERATION_CONTINUE;
			
			float flMass = pPhysicsObject->GetMass();
			pPhysicsObject->SetMass( flMass * 2 );

			constraint_ballsocketparams_t ballsocket;
			ballsocket.Defaults();
		
			pReference->WorldToLocal( &ballsocket.constraintPosition[0], m_vWorld );
			pPhysicsObject->WorldToLocal( &ballsocket.constraintPosition[1], tr.endpos );
	
			physenv->CreateBallsocketConstraint( pReference, pPhysicsObject, NULL, ballsocket );

			//Play a sound
			CPASAttenuationFilter filter( pEnt );

			EmitSound_t ep;
			ep.m_nChannel = CHAN_VOICE;
			ep.m_pSoundName =  "Weapon_Crossbow.BoltSkewer";
			ep.m_flVolume = 1.0f;
			ep.m_SoundLevel = SNDLVL_NORM;
			ep.m_pOrigin = &pEnt->GetAbsOrigin();

			C_BaseEntity::EmitSound( filter, SOUND_FROM_WORLD, ep );
	
			return ITERATION_STOP;
		}

		return ITERATION_CONTINUE;
	}

private:
	Ray_t	m_rayShot;
	Vector  m_vWorld;
};

void CreateCrossbowBolt( const Vector &vecOrigin, const Vector &vecDirection )
{
	model_t *pModel = (model_t *)engine->LoadModel( CROSSBOW_BOLT_MODEL );

	QAngle vAngles;

	VectorAngles( vecDirection, vAngles );

	float flLifetime = sk_detenator_bolt_client_lifetime.GetFloat();
	tempents->SpawnTempModel( pModel, vecOrigin - ( vecDirection * 1.0f ), vAngles, Vector(0, 0, 0 ), flLifetime, FTENT_NONE );
}

void StickRagdollNow( const Vector &vecOrigin, const Vector &vecDirection )
{
	Ray_t	shotRay;
	trace_t tr;
	
	UTIL_TraceLine( vecOrigin, vecOrigin + vecDirection * 16, MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );

	if ( tr.surface.flags & SURF_SKY )
		return;

	Vector vecEnd = vecOrigin - vecDirection * 128;

	shotRay.Init( vecOrigin, vecEnd );

	CRagdollBoltEnumerator	ragdollEnum( shotRay, vecOrigin );
	partition->EnumerateElementsAlongRay( PARTITION_CLIENT_RESPONSIVE_EDICTS, shotRay, false, &ragdollEnum );
	
	CreateCrossbowBolt( vecOrigin, vecDirection );
}

//-----------------------------------------------------------------------------
// Purpose: A bolt hit a moving entity; stick a client-side bolt to the bone it hit.
// Input  : &data - 
//-----------------------------------------------------------------------------
void BoltDynamicImpactCallback( const CEffectData &data )
{
	if ( sk_detenator_bolt_client_lifetime.GetFloat() <= 0 )
		return;

	int iHitBox = data.m_nHitBox;
	C_BaseEntity *pEnt = ClientEntityList().GetBaseEntity( data.m_nMaterial );
	if ( pEnt && pEnt->GetBaseAnimating() )
	{
		C_Grenade_Bolt *pBolt = new C_Grenade_Bolt;
		if ( pBolt )
		{
			if ( !pBolt->InitializeAsClientEntity( CROSSBOW_BOLT_MODEL, RENDER_GROUP_OPAQUE_ENTITY ) )
			{
				ClientEntityList().AddToDeleteList( pBolt );
				return;
			}

			pBolt->AddEffects( EF_NODRAW );
			pBolt->AttachEntityToBone( pEnt->GetBaseAnimating(), iHitBox, data.m_vOrigin, data.m_vAngles );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : &data - 
//-----------------------------------------------------------------------------
void BoltStaticImpactCallback( const CEffectData &data )
{
	if ( sk_detenator_bolt_client_lifetime.GetFloat() <= 0 )
		return;

	StickRagdollNow( data.m_vOrigin, data.m_vNormal );
}

DECLARE_CLIENT_EFFECT( "BoltStaticImpact", BoltStaticImpactCallback );
DECLARE_CLIENT_EFFECT( "BoltDynamicImpact", BoltDynamicImpactCallback );

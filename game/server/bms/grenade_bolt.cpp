//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Crossbow bolt that really flies: used in multiplayer without the scope, and in single player only
//			when sk_crossbow_tracer_enabled is 0 (otherwise see bms_tracerbullet.cpp).
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "bms_basegrenade.h"
#include "hl2_shareddefs.h"
#include "explode.h"
#include "decals.h"
#include "te.h"
#include "te_effect_dispatch.h"
#include "ipredictionsystem.h"
#include "IEffects.h"
#include "effect_dispatch_data.h"
#include "collisionutils.h"
#include "soundent.h"
#include "bone_setup.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern short g_sModelIndexWExplosion;

// Shipped: gravity 40 units/s2, speed 2000, 115 damage, explosion 50 within 128 units (skill.cfg).
// 0 gravity does not make it fly straight: 0 means "not set" and gives full sv_gravity.
ConVar sk_detenator_bolt_gravity( "sk_detenator_bolt_gravity", "40", FCVAR_NOTIFY );
ConVar sk_detenator_bolt_airspeed( "sk_detenator_bolt_airspeed", "5000", FCVAR_NOTIFY );
// Cosine between flight and wall normal. -0.5 = bounces when it hits within 30 degrees of the surface.
ConVar sk_detenator_bolt_dot_bounce( "sk_detenator_bolt_dot_bounce", "-0.5", FCVAR_NOTIFY );
ConVar sk_detenator_bolt_plr_dmg( "sk_detenator_bolt_plr_dmg", "100", FCVAR_NOTIFY );
// Replaces the explosion damage, for everyone in the radius, when the bolt hits something that takes damage
ConVar sk_detenator_bolt_plr_xplode_direct_hit_dmg( "sk_detenator_bolt_plr_xplode_direct_hit_dmg", "75", FCVAR_NOTIFY );
ConVar sk_detenator_bolt_plr_xplode_dmg( "sk_detenator_bolt_plr_xplode_dmg", "10", FCVAR_NOTIFY );
ConVar sk_detenator_bolt_plr_xplode_radius( "sk_detenator_bolt_plr_xplode_radius", "30", FCVAR_NOTIFY );

#define BOLT_MODEL	"models/weapons/crossbow_bolt.mdl"
#define BOLT_TRAIL	"sprites/bolttrail.vmt"

class CGrenade_Bolt : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Bolt, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	CGrenade_Bolt() { m_bExplodingBolt = false; }

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual bool	IsInWorld( bool bCheckVelocity = true ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );

	void			BoltTouch( CBaseEntity *pOther );
	void			InputSetToExplodeg( inputdata_t &inputdata );

private:
	void			RemoveBolt( void );
	void			StickToEntity( CBaseEntity *pOther );

	bool			m_bExplodingBolt;
};

BEGIN_DATADESC( CGrenade_Bolt )
	DEFINE_FIELD( m_bExplodingBolt, FIELD_BOOLEAN ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetToExplode", InputSetToExplodeg ),
	DEFINE_FUNCTION( BoltTouch ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( grenade_bolt, CGrenade_Bolt );

void CGrenade_Bolt::SelectModel( void )
{
	SetModel( BOLT_MODEL );
}

// Input SetToExplode: explodes on touch and no longer bounces or sticks
void CGrenade_Bolt::InputSetToExplodeg( inputdata_t &inputdata )
{
	m_bExplodingBolt = true;
	SetDamage( sk_detenator_bolt_plr_xplode_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_bolt_plr_xplode_radius.GetFloat();
	m_nDamageType = DMG_BLAST;
}

inline void CGrenade_Bolt::DispatchExplodeDecal( trace_t *pTrace )
{
	UTIL_DecalTrace( pTrace, "Bullet" );
}

inline bool CGrenade_Bolt::IsInWorld( bool bCheckVelocity ) const
{
	return BaseClass::IsInWorld( false );
}

inline void CGrenade_Bolt::Spawn( void )
{
	Precache();

	SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_CUSTOM );
	AddEffects( EF_NOSHADOW );
	SetGravity( UTIL_ScaleForGravity( sk_detenator_bolt_gravity.GetFloat() ) );
	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
	UTIL_SetSize( this, -Vector( 1, 1, 1 ), Vector( 1, 1, 1 ) );

	m_takedamage = DAMAGE_NO;

	AddFlag( FL_GRENADE );
}

inline void CGrenade_Bolt::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	if ( !m_bExplodingBolt )
		return;

	int flDamage = sk_detenator_bolt_plr_xplode_dmg.GetFloat();
	int flRadius = sk_detenator_bolt_plr_xplode_radius.GetFloat();

	CPASFilter filter( WorldSpaceCenter() );
	filter.SetIgnorePredictionCull( true );
	const Vector &vecCenter = WorldSpaceCenter();
	int nModelIndex = ( enginetrace->GetPointContents( vecCenter, MASK_WATER ) & MASK_WATER ) ? g_sModelIndexWExplosion : g_sModelIndexFireball;
	te->Explosion( filter, 0.0f, &WorldSpaceCenter(), nModelIndex, 0, 25, TE_EXPLFLAG_NONE, flRadius, flDamage, NULL, CHAR_TEX_CONCRETE );

	trace_t tr;
	Ray_t ray;
	ray.Init( vecOrigin, vecOrigin + ( 16.0f * vecNormal ) );
	CTraceFilterSimple traceFilter( this, COLLISION_GROUP_NONE );
	enginetrace->TraceRay( ray, MASK_SHOT, &traceFilter, &tr );

	if ( tr.fraction < 1.0 || tr.allsolid || tr.startsolid )
	{
		UTIL_DecalTrace( &tr, "SmallScorch" );
	}
}

#ifndef _MSC_VER
inline
#endif
void CGrenade_Bolt::RemoveBolt( void )
{
	SetModelName( NULL_STRING );
	AddSolidFlags( FSOLID_NOT_SOLID );
	m_takedamage = DAMAGE_NO;
	m_iHealth = 0;
	SetTouch( NULL );
	SetSolid( SOLID_NONE );
	AddEffects( EF_NODRAW );
	SetAbsVelocity( vec3_origin );
	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

inline void CGrenade_Bolt::BoltTouch( CBaseEntity *pOther )
{
	if ( pOther == GetThrower() )
		return;

	if ( !pOther->IsSolid() )
		return;

	if ( pOther->IsSolidFlagSet( FSOLID_VOLUME_CONTENTS | FSOLID_TRIGGER ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
		return;

	const trace_t *pTrace = &GetTouchTrace();
	if ( pTrace->surface.flags & SURF_SKY )
	{
		RemoveBolt();
		return;
	}

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );

	Vector vecDir = GetAbsVelocity();
	float flSpeed = VectorNormalize( vecDir );

	if ( pOther->m_takedamage == DAMAGE_NO )
	{
		if ( pOther->IsWorld() || pOther->GetMoveType() == MOVETYPE_NONE )
		{
			if ( pOther->BloodColor() == DONT_BLEED )
			{
				g_pEffects->Sparks( GetAbsOrigin() );
			}

			UTIL_ImpactTrace( &tr, 0, DMG_BULLET );

			float flDot = DotProduct( tr.plane.normal, vecDir );
			if ( flDot > sk_detenator_bolt_dot_bounce.GetFloat() && flSpeed > 100 && !m_bExplodingBolt )
			{
				Vector vReflection = tr.plane.normal * ( -2.0f * flDot ) + vecDir;

				QAngle reflectAngles;
				VectorAngles( vReflection, reflectAngles );
				SetAbsAngles( reflectAngles );

				SetAbsOrigin( GetAbsOrigin() + tr.plane.normal * 4.0f );
				SetAbsVelocity( vReflection * flSpeed * 0.75f );
				// After a bounce: 75% of the speed and full gravity
				SetGravity( 1.0f );

				EmitSound( "Weapon_Crossbow.BoltHitWorld" );
				return;
			}
			else if ( !m_bExplodingBolt )
			{
				CEffectData data;
				data.m_vOrigin = tr.endpos;
				data.m_vNormal = vecDir;
				DispatchEffect( "BoltStaticImpact", data );

				RemoveBolt();
				return;
			}
		}
	}

	if ( m_bExplodingBolt )
	{
		if ( pOther->m_takedamage != DAMAGE_NO )
		{
			SetDamage( sk_detenator_bolt_plr_xplode_direct_hit_dmg.GetFloat() );
		}

		Explode( &tr );
		return;
	}

	if ( pOther->m_takedamage != DAMAGE_NO )
	{
		EmitSound( "Weapon_Crossbow.BoltHitBody" );

		if ( pOther->BloodColor() != DONT_BLEED )
		{
			SpawnBlood( GetAbsOrigin(), vecDir, pOther->BloodColor(), GetDamage() );
			UTIL_BloodDecalTrace( &tr, pOther->BloodColor() );
		}
		else
		{
			const Vector &vecOrigin = GetAbsOrigin();
			if ( enginetrace->GetPointContents( vecOrigin, MASK_WATER ) != MASK_WATER )
			{
				g_pEffects->Sparks( GetAbsOrigin() );
			}
		}

		CTakeDamageInfo info( this, GetThrower(), sk_detenator_bolt_plr_dmg.GetFloat(), DMG_SLASH );
		CalculateMeleeDamageForce( &info, GetAbsVelocity(), GetAbsOrigin(), 0.25f );
		pOther->TakeDamage( info );
	}

	if ( pOther->GetBaseAnimating() && ( pOther->m_takedamage == DAMAGE_NO || pOther->IsAlive() ) )
	{
		StickToEntity( pOther );
	}

	RemoveBolt();
}

#ifndef _MSC_VER
inline
#endif
void CGrenade_Bolt::StickToEntity( CBaseEntity *pOther )
{
	CBaseAnimating *pAnimOther = pOther->GetBaseAnimating();
	if ( !pAnimOther )
		return;

	CStudioHdr *pStudioHdr = pAnimOther->GetModelPtr();
	if ( !pStudioHdr || !pStudioHdr->IsValid() )
		return;

	if ( pStudioHdr->numbones() <= 0 )
		return;

	mstudiohitboxset_t *set = pStudioHdr->pHitboxSet( m_nHitboxSet );
	if ( !set )
		return;

	CBoneCache *pCache = pAnimOther->GetBoneCache();
	if ( !pCache )
		return;

	// Trace forward to see if we struck a hitbox.
	CTraceFilterCollisionGrenades filter( this, GetOwnerEntity() );
	trace_t trHit;
	Vector vecStart = GetAbsOrigin();
	UTIL_TraceLine( vecStart, GetAbsOrigin() + GetAbsVelocity() * gpGlobals->frametime, CONTENTS_HITBOX|CONTENTS_MONSTER|CONTENTS_SOLID, &filter, &trHit );

	mstudiobbox_t *pBox = NULL;
	if ( trHit.m_pEnt )
	{
		pBox = set->pHitbox( trHit.hitbox );

		if ( !pBox )
			return;
	}
	else
	{
		// Locate the hitbox closest to our point of impact on the collision box.
		Vector position, start, forward;
		QAngle angles;
		float closest_dist = 99999;

		AngleVectors( GetAbsAngles(), &forward );
		start = GetAbsOrigin() + forward * 16;
		for ( int i = 0; i < set->numhitboxes; i++ )
		{
			mstudiobbox_t *pbox = set->pHitbox( i );

			pAnimOther->GetBonePosition( pbox->bone, position, angles );

			Ray_t ray;
			ray.Init( start, position );
			trace_t trBox;
			IntersectRayWithBox( ray, position + pbox->bbmin, position + pbox->bbmax, 0.0f, &trBox );
			float dist = trBox.endpos.DistTo( start );

			if ( dist < closest_dist )
			{
				closest_dist = dist;
				pBox = pbox;
			}
		}

		if ( !pBox )
			return;
	}

	int iBone = pBox->bone;

	matrix3x4_t *pBones[MAXSTUDIOBONES];
	memset( pBones, 0, sizeof( pBones ) );
	pCache->ReadCachedBonePointers( pBones, pStudioHdr->numbones() );

	if ( pBones[iBone] )
	{
		Vector vecMins, vecMaxs;
		TransformAABB( *pBones[iBone], pBox->bbmin * 0.5f, pBox->bbmax * 0.5f, vecMins, vecMaxs );

		Vector vecClosest;
		CalcClosestPointOnAABB( vecMins, vecMaxs, GetAbsOrigin(), vecClosest );
		SetAbsOrigin( vecClosest );

		// Find a bone to stick to.
		matrix3x4_t boltWorldSpace;
		MatrixCopy( EntityToWorldTransform(), boltWorldSpace );

		matrix3x4_t boneToWorld;
		pAnimOther->GetBoneTransform( iBone, boneToWorld );

		Vector attachedBonePos;
		QAngle attachedBoneAngles;
		pAnimOther->GetBonePosition( iBone, attachedBonePos, attachedBoneAngles );

		// Transform my current position/orientation into the hit bone's space.
		matrix3x4_t worldToBone, localMatrix;
		MatrixInvert( boneToWorld, worldToBone );
		ConcatTransforms( worldToBone, boltWorldSpace, localMatrix );

		Vector bonePosition;
		QAngle boneAngles;
		MatrixAngles( localMatrix, boneAngles, bonePosition );

		CEffectData data;
		data.m_vOrigin = bonePosition;
		data.m_vAngles = boneAngles;
		data.m_nHitBox = iBone;
		data.m_nMaterial = pOther->entindex();
		DispatchEffect( "BoltDynamicImpact", data );
	}
}

inline void CGrenade_Bolt::Precache( void )
{
	PrecacheModel( BOLT_TRAIL );
	PrecacheModel( BOLT_MODEL );

	BaseClass::Precache();
}

inline void CGrenade_Bolt::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetTouch( &CGrenade_Bolt::BoltTouch );

	CDisablePredictionFiltering disabler;
	CBroadcastRecipientFilter filter;
	te->BeamFollow( filter, 0.0f, entindex(), modelinfo->GetModelIndex( BOLT_TRAIL ), 0, 0.5f, 1.0f, 0.1f, 0.05f, 255, 255, 255, 20 );
}

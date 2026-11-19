//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Homing ball the controller throws at its target
//
//=============================================================================//

#include "cbase.h"
#include "baseanimating.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define PSYCHOKINESIS_PROJECTILE_MODEL		"models/effects/combineball.mdl"
#define PSYCHOKINESIS_PROJECTILE_PARTICLE	"controller_obj_lift"
#define PSYCHOKINESIS_THINK_INTERVAL		0.0625f

class CPsychokinesisProjectile : public CBaseAnimating
{
public:
	DECLARE_CLASS( CPsychokinesisProjectile, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void OnRestore();

	void HomingThink();
	void SetTargetEntity( CBaseEntity *pTarget );

private:
	void InitAssociatedEffects();
	void PrepareToVanish();

	float m_flSpawnTime;
	EHANDLE m_hTargetEntity;
};

BEGIN_DATADESC( CPsychokinesisProjectile )
	DEFINE_FUNCTION( HomingThink ),
	DEFINE_FIELD( m_hTargetEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flSpawnTime, FIELD_TIME ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( misc_psychokinesis_projectile, CPsychokinesisProjectile );

void CPsychokinesisProjectile::Spawn()
{
	float flCurTime = gpGlobals->curtime;

	Precache();
	SetModel( STRING( GetModelName() ) );
	SetSolid( SOLID_NONE );
	SetSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_FLY );
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	Vector vecMins( -16, -16, -16 );
	Vector vecMaxs( 16, 16, 16 );
	CollisionProp()->SetSurroundingBoundsType( USE_SPECIFIED_BOUNDS, &vecMins, &vecMaxs );

	InitAssociatedEffects();

	m_flSpawnTime = flCurTime;
	SetThink( &CPsychokinesisProjectile::HomingThink );
	SetNextThink( flCurTime + PSYCHOKINESIS_THINK_INTERVAL );
}

void CPsychokinesisProjectile::HomingThink()
{
	float flCurTime = gpGlobals->curtime;
	SetNextThink( flCurTime + PSYCHOKINESIS_THINK_INTERVAL );

	CBaseEntity *pTarget = m_hTargetEntity;
	if ( !pTarget || pTarget->IsMarkedForDeletion() )
	{
		PrepareToVanish();
		return;
	}

	Vector vecDir = pTarget->GetAbsOrigin() - GetAbsOrigin();
	float flDist = VectorNormalize( vecDir );

	float flTime = flCurTime + 1.0f - m_flSpawnTime;
	float flSpeed = flTime * flTime * 1024.0f;
	if ( flDist < 128.0f )
	{
		flSpeed = flDist * 8.0f;
	}

	flSpeed = MIN( flSpeed, 8192.0f );
	SetAbsVelocity( vecDir * flSpeed );

	if ( flDist < 64.0f )
	{
		PrepareToVanish();
	}
}

void CPsychokinesisProjectile::InitAssociatedEffects()
{
	DispatchParticleEffect( PSYCHOKINESIS_PROJECTILE_PARTICLE, PATTACH_ABSORIGIN_FOLLOW, this );
}

void CPsychokinesisProjectile::PrepareToVanish()
{
	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );
	Remove();
}

void CPsychokinesisProjectile::SetTargetEntity( CBaseEntity *pTarget )
{
	m_hTargetEntity = pTarget;
}

void CPsychokinesisProjectile::Precache()
{
	BaseClass::Precache();

	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( MAKE_STRING( PSYCHOKINESIS_PROJECTILE_MODEL ) );
	}

	PrecacheModel( STRING( GetModelName() ) );
	PrecacheParticleSystem( PSYCHOKINESIS_PROJECTILE_PARTICLE );
}

void CPsychokinesisProjectile::OnRestore()
{
	BaseClass::OnRestore();

	if ( m_pfnThink == (BASEPTR)&CPsychokinesisProjectile::HomingThink )
	{
		InitAssociatedEffects();
	}
}

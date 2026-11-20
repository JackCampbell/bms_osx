//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Electro cluster projectiles: a parent ball that splits on impact
//			into intermediates, which split again into chunks
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_electrocluster_parent_collision_radius( "sk_electrocluster_parent_collision_radius", "16.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_explosion_damage( "sk_electrocluster_parent_explosion_damage", "20.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_explosion_radius( "sk_electrocluster_parent_explosion_radius", "64.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_collision_radius( "sk_electrocluster_intermediate_collision_radius", "12.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_explosion_damage( "sk_electrocluster_intermediate_explosion_damage", "16.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_explosion_radius( "sk_electrocluster_intermediate_explosion_radius", "32.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_collision_radius( "sk_electrocluster_chunk_collision_radius", "8.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_explosion_damage( "sk_electrocluster_chunk_explosion_damage", "8.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_explosion_radius( "sk_electrocluster_chunk_explosion_radius", "32.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_cluster_size( "sk_electrocluster_parent_cluster_size", "6.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_cluster_size( "sk_electrocluster_intermediate_cluster_size", "6.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_projectile_speed_power( "sk_electrocluster_parent_projectile_speed_power", "4.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_projectile_speed_scale( "sk_electrocluster_parent_projectile_speed_scale", "128.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_projectile_speed_limit( "sk_electrocluster_parent_projectile_speed_limit", "4096.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_projectile_force_impulse( "sk_electrocluster_intermediate_projectile_force_impulse", "512.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_projectile_force_impulse( "sk_electrocluster_chunk_projectile_force_impulse", "512.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_cluster_impact_randomization( "sk_electrocluster_parent_projectile_impact_randomization", "0.5", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_cluster_impact_reflected_direction_factor( "sk_electrocluster_parent_cluster_impact_reflected_direction_factor", "0.375", FCVAR_NOTIFY );
ConVar sk_electrocluster_parent_cluster_impact_homing_direction_post_factor( "sk_electrocluster_parent_cluster_impact_homing_direction_post_factor", "0.375", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_cluster_impact_randomization( "sk_electrocluster_intermediate_projectile_impact_randomization", "0.325", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_cluster_impact_reflected_direction_factor( "sk_electrocluster_intermediate_cluster_impact_reflected_direction_factor", "0.375", FCVAR_NOTIFY );
ConVar sk_electrocluster_intermediate_cluster_impact_homing_direction_post_factor( "sk_electrocluster_intermediate_cluster_impact_homing_direction_post_factor", "0.375", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_projectile_lifetime_minimum( "sk_electrocluster_chunk_projectile_lifetime_minimum", "10.0", FCVAR_NOTIFY );
ConVar sk_electrocluster_chunk_projectile_lifetime_randomization( "sk_electrocluster_chunk_projectile_lifetime_randomization", "5.0", FCVAR_NOTIFY );

#define ELECTROCLUSTER_MODEL	"models/effects/combineball.mdl"

enum ElectroClusterProjectileType_t
{
	ELECTROCLUSTER_PARENT = 0,
	ELECTROCLUSTER_INTERMEDIATE,
	ELECTROCLUSTER_CHUNK,
};

class CGrenade_ElectroClusterProjectile : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_ElectroClusterProjectile, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual bool	PassesDamageFilter( const CTakeDamageInfo &info );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );

	void			ElectroClusterProjectileThink( void );
	void			ElectroClusterProjectileTouch( CBaseEntity *pOther );
	void			InitAssociatedEffects( void );
	void			InputSetProjectileForceImpulseScale( inputdata_t &inputdata );

private:
	Vector			m_vecCreationPosition;
	Vector			m_vecTargetDirection;
	float			m_flCreationTime;
	float			m_flTimeToDetonateAt;
	float			m_flCollisionRadius;
	float			m_flExplosionDamage;
	float			m_flExplosionRadius;
	int				m_iClusterSize;
	float			m_flProjectileSpeedPower;
	float			m_flProjectileSpeedScale;
	float			m_flProjectileSpeedLimit;
	float			m_flClusterImpactRandomization;
	float			m_flClusterImpactReflectedDirectionFactor;
	float			m_flClusterImpactHomingDirectionPostFactor;
	float			m_flProjectileForceImpulse;
	float			m_flProjectileForceImpulseScale;
	float			m_flProjectileLifetimeMinimum;
	float			m_flProjectileLifetimeRandomization;
	int				m_iElectroClusterProjectileType;
};

LINK_ENTITY_TO_CLASS( projectile_electrocluster_parent, CGrenade_ElectroClusterProjectile );
LINK_ENTITY_TO_CLASS( projectile_electrocluster_intermediate, CGrenade_ElectroClusterProjectile );
LINK_ENTITY_TO_CLASS( projectile_electrocluster_chunk, CGrenade_ElectroClusterProjectile );

BEGIN_DATADESC( CGrenade_ElectroClusterProjectile )
	DEFINE_FUNCTION( ElectroClusterProjectileThink ),
	DEFINE_FUNCTION( ElectroClusterProjectileTouch ),
	DEFINE_FIELD( m_vecCreationPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecTargetDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_flCreationTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTimeToDetonateAt, FIELD_TIME ),
	DEFINE_FIELD( m_flCollisionRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_flExplosionDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flExplosionRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_iClusterSize, FIELD_INTEGER ),
	DEFINE_FIELD( m_flProjectileSpeedPower, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileSpeedScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileSpeedLimit, FIELD_FLOAT ),
	DEFINE_FIELD( m_flClusterImpactRandomization, FIELD_FLOAT ),
	DEFINE_FIELD( m_flClusterImpactReflectedDirectionFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_flClusterImpactHomingDirectionPostFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileForceImpulse, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileForceImpulseScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileLifetimeMinimum, FIELD_FLOAT ),
	DEFINE_FIELD( m_flProjectileLifetimeRandomization, FIELD_FLOAT ),
	DEFINE_FIELD( m_iElectroClusterProjectileType, FIELD_INTEGER ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetProjectileForceImpulseScale", InputSetProjectileForceImpulseScale ),
END_DATADESC()

bool CGrenade_ElectroClusterProjectile::PassesDamageFilter( const CTakeDamageInfo &info )
{
	return ( info.GetDamageType() & DMG_CRUSH ) != 0;
}

void CGrenade_ElectroClusterProjectile::InputSetProjectileForceImpulseScale( inputdata_t &inputdata )
{
	m_flProjectileForceImpulseScale = inputdata.value.Float();
}

void CGrenade_ElectroClusterProjectile::DispatchExplodeDecal( trace_t *pTrace )
{
	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		UTIL_DecalTrace( pTrace, "RedGlowFade" );
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		UTIL_DecalTrace( pTrace, "RedGlowFade" );
		break;

	case ELECTROCLUSTER_CHUNK:
		UTIL_DecalTrace( pTrace, "RedGlowFade" );
		break;
	}
}

void CGrenade_ElectroClusterProjectile::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	QAngle angAngles;
	VectorAngles( vecNormal, angAngles );

	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		DispatchParticleEffect( "env_mine_explode", GetAbsOrigin(), angAngles );
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		DispatchParticleEffect( "npc_assassin_land", GetAbsOrigin(), angAngles );
		break;

	case ELECTROCLUSTER_CHUNK:
		DispatchParticleEffect( "npc_assassin_land", GetAbsOrigin(), angAngles );
		break;
	}
}

void CGrenade_ElectroClusterProjectile::ElectroClusterProjectileThink( void )
{
	float flCurTime = gpGlobals->curtime;

	if ( flCurTime > m_flTimeToDetonateAt )
	{
		Detonate();
		return;
	}

	if ( m_iElectroClusterProjectileType == ELECTROCLUSTER_PARENT )
	{
		float flSpeed = powf( flCurTime - m_flCreationTime, m_flProjectileSpeedPower ) * m_flProjectileSpeedScale;
		flSpeed = clamp( flSpeed, 16.0f, m_flProjectileSpeedLimit );
		SetAbsVelocity( m_vecTargetDirection * flSpeed );
	}

	SetNextThink( flCurTime + 0.0625f );
}

void CGrenade_ElectroClusterProjectile::SelectModel( void )
{
	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		SetModel( ELECTROCLUSTER_MODEL );
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		SetModel( ELECTROCLUSTER_MODEL );
		break;

	case ELECTROCLUSTER_CHUNK:
		SetModel( ELECTROCLUSTER_MODEL );
		break;
	}
}

void CGrenade_ElectroClusterProjectile::DispatchExplodeSound( void )
{
	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		EmitSound( "weapon_tau.Single" );
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		EmitSound( "weapon_tau.Single" );
		break;

	case ELECTROCLUSTER_CHUNK:
		EmitSound( "weapon_tau.Single" );
		break;
	}
}

void CGrenade_ElectroClusterProjectile::ElectroClusterProjectileTouch( CBaseEntity *pOther )
{
	CBaseCombatCharacter *pThrower = GetThrower();

	if ( !pOther )
		return;

	if ( !pOther->IsSolid() )
		return;

	if ( pOther == pThrower )
		return;

	if ( pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
		return;

	if ( pThrower && FClassnameIs( pOther, pThrower->GetClassname() ) )
		return;

	const trace_t *pTrace = &CBaseEntity::GetTouchTrace();
	if ( !pTrace->contents )
		return;

	if ( pTrace->surface.flags & SURF_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	if ( m_iElectroClusterProjectileType == ELECTROCLUSTER_CHUNK )
	{
		if ( CollisionProp()->GetSolidFlags() & FSOLID_NOT_SOLID )
		{
			RemoveSolidFlags( FSOLID_NOT_SOLID );
			SetAbsVelocity( GetAbsVelocity() * 2.0f );
		}

		CBaseCombatCharacter *pBCC = dynamic_cast< CBaseCombatCharacter * >( pOther );
		if ( !pBCC || !pBCC->IsAlive() )
			return;
	}

	Vector vecVelocity = GetAbsVelocity();

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );
	Explode( &tr );

	if ( m_iElectroClusterProjectileType == ELECTROCLUSTER_CHUNK )
		return;

	float flOffset = m_flCollisionRadius * 0.5f;
	Vector vecNormal = pTrace->plane.normal;
	Vector vecSpawnOrigin = GetAbsOrigin() + vecNormal * flOffset;

	VectorNormalize( vecVelocity );
	Vector vecReflect = vecVelocity - 2.0f * DotProduct( vecVelocity, vecNormal ) * vecNormal;
	Vector vecDir;
	VectorLerp( vecNormal, vecReflect, m_flClusterImpactReflectedDirectionFactor, vecDir );
	VectorNormalize( vecDir );

	if ( pThrower )
	{
		CBaseEntity *pEnemy = pThrower->GetEnemy();
		if ( pEnemy )
		{
			Vector vecToEnemy = ( pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset() ) - GetAbsOrigin();
			VectorNormalize( vecToEnemy );
			VectorLerp( vecDir, vecToEnemy, m_flClusterImpactHomingDirectionPostFactor, vecDir );
			VectorNormalize( vecDir );
		}
	}

	for ( int i = 0; i < m_iClusterSize; i++ )
	{
		AngularImpulse angImpulse = RandomAngularImpulse( -720.0f, 720.0f );

		Vector vecRandom;
		vecRandom.Random( -m_flClusterImpactRandomization, m_flClusterImpactRandomization );
		Vector vecClusterDir = vecDir + vecRandom;
		VectorNormalize( vecClusterDir );

		QAngle angClusterAngles;
		VectorAngles( vecClusterDir, angClusterAngles );

		BMDetenatorID iID = ( m_iElectroClusterProjectileType == ELECTROCLUSTER_PARENT ) ? DETENATOR_ELECTROCLUSTER_INTERMEDIATE : DETENATOR_ELECTROCLUSTER_CHUNK;
		CBlackMesaBaseDetonator *pCluster = CBlackMesaBaseDetonator::Create( iID, vecSpawnOrigin, angClusterAngles, vecClusterDir, angImpulse, pThrower );
		pCluster->SetAbsVelocity( pCluster->GetAbsVelocity() * m_flProjectileForceImpulseScale );

		variant_t value;
		value.SetFloat( m_flProjectileForceImpulseScale );
		pCluster->AcceptInput( "SetProjectileForceImpulseScale", pCluster, pCluster, value, 0 );
	}
}

void CGrenade_ElectroClusterProjectile::InitAssociatedEffects( void )
{
	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		DispatchParticleEffect( "grenade_energy_trail_large", PATTACH_ABSORIGIN_FOLLOW, this );
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		DispatchParticleEffect( "grenade_energy_trail", PATTACH_ABSORIGIN_FOLLOW, this );
		break;

	case ELECTROCLUSTER_CHUNK:
		DispatchParticleEffect( "grenade_energy_trail", PATTACH_ABSORIGIN_FOLLOW, this );
		break;
	}
}

void CGrenade_ElectroClusterProjectile::Spawn( void )
{
	if ( FClassnameIs( this, "projectile_electrocluster_parent" ) )
		m_iElectroClusterProjectileType = ELECTROCLUSTER_PARENT;
	else if ( FClassnameIs( this, "projectile_electrocluster_intermediate" ) )
		m_iElectroClusterProjectileType = ELECTROCLUSTER_INTERMEDIATE;
	else
		m_iElectroClusterProjectileType = ELECTROCLUSTER_CHUNK;

	switch ( m_iElectroClusterProjectileType )
	{
	case ELECTROCLUSTER_PARENT:
		m_flCollisionRadius = sk_electrocluster_parent_collision_radius.GetFloat();
		m_flExplosionDamage = sk_electrocluster_parent_explosion_damage.GetFloat();
		m_flExplosionRadius = sk_electrocluster_parent_explosion_radius.GetFloat();
		m_iClusterSize = sk_electrocluster_parent_cluster_size.GetInt();
		m_flClusterImpactRandomization = sk_electrocluster_parent_cluster_impact_randomization.GetFloat();
		m_flClusterImpactReflectedDirectionFactor = sk_electrocluster_parent_cluster_impact_reflected_direction_factor.GetFloat();
		m_flClusterImpactHomingDirectionPostFactor = sk_electrocluster_parent_cluster_impact_homing_direction_post_factor.GetFloat();
		m_flProjectileSpeedPower = sk_electrocluster_parent_projectile_speed_power.GetFloat();
		m_flProjectileSpeedScale = sk_electrocluster_parent_projectile_speed_scale.GetFloat();
		m_flProjectileSpeedLimit = sk_electrocluster_parent_projectile_speed_limit.GetFloat();
		m_flProjectileForceImpulse = 0.0f;
		m_flProjectileForceImpulseScale = 1.0f;
		m_flProjectileLifetimeMinimum = 30.0f;
		m_flProjectileLifetimeRandomization = 0.0f;
		break;

	case ELECTROCLUSTER_INTERMEDIATE:
		m_flCollisionRadius = sk_electrocluster_intermediate_collision_radius.GetFloat();
		m_flExplosionDamage = sk_electrocluster_intermediate_explosion_damage.GetFloat();
		m_flExplosionRadius = sk_electrocluster_intermediate_explosion_radius.GetFloat();
		m_iClusterSize = sk_electrocluster_intermediate_cluster_size.GetInt();
		m_flClusterImpactRandomization = sk_electrocluster_intermediate_cluster_impact_randomization.GetFloat();
		m_flClusterImpactReflectedDirectionFactor = sk_electrocluster_intermediate_cluster_impact_reflected_direction_factor.GetFloat();
		m_flClusterImpactHomingDirectionPostFactor = sk_electrocluster_intermediate_cluster_impact_homing_direction_post_factor.GetFloat();
		m_flProjectileForceImpulse = sk_electrocluster_intermediate_projectile_force_impulse.GetFloat();
		m_flProjectileForceImpulseScale = 1.0f;
		m_flProjectileLifetimeMinimum = 30.0f;
		m_flProjectileLifetimeRandomization = 0.0f;
		break;

	case ELECTROCLUSTER_CHUNK:
		m_flCollisionRadius = sk_electrocluster_chunk_collision_radius.GetFloat();
		m_flExplosionDamage = sk_electrocluster_chunk_explosion_damage.GetFloat();
		m_flExplosionRadius = sk_electrocluster_chunk_explosion_radius.GetFloat();
		m_flProjectileForceImpulse = sk_electrocluster_chunk_projectile_force_impulse.GetFloat();
		m_flProjectileForceImpulseScale = 1.0f;
		m_flProjectileLifetimeMinimum = sk_electrocluster_chunk_projectile_lifetime_minimum.GetFloat();
		m_flProjectileLifetimeRandomization = sk_electrocluster_chunk_projectile_lifetime_randomization.GetFloat();
		break;
	}

	BaseClass::Spawn();
}

void CGrenade_ElectroClusterProjectile::Precache( void )
{
	PrecacheModel( ELECTROCLUSTER_MODEL );

	PrecacheParticleSystem( "grenade_energy_trail_large" );
	PrecacheParticleSystem( "env_mine_explode" );
	PrecacheParticleSystem( "grenade_energy_trail" );
	PrecacheParticleSystem( "npc_assassin_land" );
	PrecacheParticleSystem( "grenade_energy_trail" );
	PrecacheParticleSystem( "npc_assassin_land" );

	PrecacheScriptSound( "weapon_tau.IdleFidget" );
	PrecacheScriptSound( "weapon_tau.Single" );
	PrecacheScriptSound( "weapon_tau.IdleFidget" );
	PrecacheScriptSound( "weapon_tau.Single" );
	PrecacheScriptSound( "weapon_tau.IdleFidget" );
	PrecacheScriptSound( "weapon_tau.Single" );

	BaseClass::Precache();
}

void CGrenade_ElectroClusterProjectile::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );

	float flCurTime = gpGlobals->curtime;

	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	SetRenderMode( kRenderEnvironmental );
	m_nDamageType = DMG_SHOCK;
	SetSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );
	SetSize( Vector( -m_flCollisionRadius ), Vector( m_flCollisionRadius ) );
	SetDamage( m_flExplosionDamage );
	m_flAIWarnRadius = 0.0f;
	m_flAIWarnTime = 0.0f;
	m_flDamageRadius = m_flExplosionRadius;

	InitAssociatedEffects();

	SetThink( &CGrenade_ElectroClusterProjectile::ElectroClusterProjectileThink );
	SetTouch( &CGrenade_ElectroClusterProjectile::ElectroClusterProjectileTouch );

	m_flCreationTime = flCurTime;
	m_flTimeToDetonateAt = flCurTime + m_flProjectileLifetimeMinimum + RandomFloat( 0.0f, 1.0f ) * m_flProjectileLifetimeRandomization;
	m_vecCreationPosition = GetAbsOrigin();
	m_vecTargetDirection = vecVelocity.Normalized();

	m_takedamage = DAMAGE_YES;
	m_iHealth = 1;
	m_iMaxHealth = 1;

	SetAbsVelocity( m_vecTargetDirection * m_flProjectileForceImpulse * m_flProjectileForceImpulseScale );
	SetNextThink( flCurTime + 0.0625f );
}

void CGrenade_ElectroClusterProjectile::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_pfnThink == static_cast< BASEPTR >( &CGrenade_ElectroClusterProjectile::ElectroClusterProjectileThink ) )
	{
		InitAssociatedEffects();
	}
}

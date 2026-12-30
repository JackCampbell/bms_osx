//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Unused: no NPC fires one (npc_alien_controller has the code for it, but never gets there).
//			Thunderball: a slow energy ball that zaps lightning at nearby
//			targets until it fully discharges and explodes
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"
#include "particle_parse.h"
#include "beam_shared.h"
#include "te.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// None of these are in skill.cfg
ConVar sk_thunderball_collision_radius( "sk_thunderball_collision_radius", "64.0", FCVAR_NOTIFY );
// Speed per unit of distance to the first wall ahead: fast at first, slower and slower as it gets there
ConVar sk_thunderball_delta_speed_multiplier( "sk_thunderball_delta_speed_multiplier", "2.5", FCVAR_NOTIFY );
ConVar sk_thunderball_explosion_damage( "sk_thunderball_explosion_damage", "25.0", FCVAR_NOTIFY );
ConVar sk_thunderball_explosion_radius( "sk_thunderball_explosion_radius", "128.0", FCVAR_NOTIFY );
// First pause between zaps = fully_discharge_time / this (1 s). It shrinks to 0.0625 s as time runs out.
ConVar sk_thunderball_discharge_intervals( "sk_thunderball_discharge_intervals", "15.0", FCVAR_NOTIFY );
ConVar sk_thunderball_lighting_damage( "sk_thunderball_lighting_damage", "3.0", FCVAR_NOTIFY );
ConVar sk_thunderball_lighting_radius( "sk_thunderball_lighting_radius", "384.0", FCVAR_NOTIFY );
// Trap: it works the other way round. 0.65 = aims at the enemy only 35% of the time, else in a random direction.
ConVar sk_thunderball_lighting_enemy_priority_chance( "sk_thunderball_lighting_enemy_priority_chance", "0.65", FCVAR_NOTIFY );
ConVar sk_thunderball_fully_discharge_time( "sk_thunderball_fully_discharge_time", "15.0", FCVAR_NOTIFY );

#define THUNDERBALL_MODEL	"models/effects/combineball.mdl"
#define THUNDERBALL_BEAM	"sprites/rollermine_shock.vmt"

class CGrenade_Thunderball : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Thunderball, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );

	void			ThunderStormThink( void );
	void			ThunderStormTouch( CBaseEntity *pOther );
	void			Discharge( void );
	void			InitAssociatedEffects( void );

private:
	Vector			m_vecCreationPosition;
	Vector			m_vecTargetPosition;
	float			m_flCreationTime;
	float			m_flFullyDischargeTime;
	float			m_flNextDischargeTime;
};

LINK_ENTITY_TO_CLASS( projectile_thunderball, CGrenade_Thunderball );

BEGIN_DATADESC( CGrenade_Thunderball )
	DEFINE_FUNCTION( ThunderStormThink ),
	DEFINE_FUNCTION( ThunderStormTouch ),
	DEFINE_FIELD( m_vecCreationPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecTargetPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_flCreationTime, FIELD_TIME ),
	DEFINE_FIELD( m_flFullyDischargeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextDischargeTime, FIELD_TIME ),
END_DATADESC()

void CGrenade_Thunderball::SelectModel( void )
{
	SetModel( THUNDERBALL_MODEL );
}

void CGrenade_Thunderball::DispatchExplodeSound( void )
{
	EmitSound( "weapon_tau.Single" );
}

void CGrenade_Thunderball::DispatchExplodeDecal( trace_t *pTrace )
{
	UTIL_DecalTrace( pTrace, "RedGlowFade" );
}

void CGrenade_Thunderball::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	QAngle angAngles;
	VectorAngles( vecNormal, angAngles );
	DispatchParticleEffect( "grenade_abrams_shell_explode", GetAbsOrigin(), angAngles );
}

void CGrenade_Thunderball::ThunderStormTouch( CBaseEntity *pOther )
{
	if ( pOther == GetThrower() )
		return;

	if ( !pOther->IsSolid() || pOther->IsSolidFlagSet( FSOLID_TRIGGER ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
		return;

	const trace_t *pTrace = &CBaseEntity::GetTouchTrace();
	if ( pTrace->surface.flags & SURF_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );
	Explode( &tr );
}

void CGrenade_Thunderball::Discharge( void )
{
	CBaseEntity *pOwner = GetOwnerEntity();
	float flRadius = sk_thunderball_lighting_radius.GetFloat();

	trace_t tr;
	Vector vecDir;
	bool bFoundTarget = false;

	if ( sk_thunderball_lighting_enemy_priority_chance.GetFloat() <= RandomFloat( 0.0f, 1.0f ) )
	{
		if ( pOwner && pOwner->GetEnemy() )
		{
			CBaseEntity *pEnemy = pOwner->GetEnemy();
			vecDir = ( pEnemy->GetAbsOrigin() + pEnemy->GetViewOffset() ) - GetAbsOrigin();
			float flDist = vecDir.NormalizeInPlace();
			if ( flDist <= flRadius )
			{
				UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * flRadius, MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
				bFoundTarget = ( tr.m_pEnt == pEnemy );
			}
		}

		if ( !bFoundTarget )
		{
			if ( UTIL_GetLocalPlayer() )
			{
				CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
				vecDir = ( pPlayer->GetAbsOrigin() + pPlayer->GetViewOffset() ) - GetAbsOrigin();
				float flDist = vecDir.NormalizeInPlace();
				if ( flDist <= flRadius )
				{
					UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * flRadius, MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
					bFoundTarget = ( tr.m_pEnt == pPlayer );
				}
			}
		}
	}

	if ( !bFoundTarget )
	{
		RandomVectorInUnitSphere( &vecDir );
		vecDir.NormalizeInPlace();
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecDir * flRadius, MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
	}

	CBeam *pBeam = CBeam::BeamCreate( THUNDERBALL_BEAM, 4.0f );
	pBeam->SetAbsStartPos( GetAbsOrigin() );
	pBeam->SetAbsEndPos( tr.endpos );
	pBeam->SetNoise( 4.0f );
	pBeam->SetThink( &CBaseEntity::SUB_Remove );
	pBeam->SetNextThink( gpGlobals->curtime + 0.25f );
	pBeam->SetWidth( 2.0f );
	pBeam->SetEndWidth( 8.0f );
	pBeam->SetBrightness( 255 );
	pBeam->SetColor( 255, 255, 255 );
	pBeam->RelinkBeam();

	CPVSFilter filter( tr.endpos );
	te->GaussExplosion( filter, 0.0f, tr.endpos, vecDir, 0 );

	DispatchParticleEffect( "gloun_zap", tr.endpos, GetAbsAngles(), this );
	EmitSound( "weapon_tau.UnderCharge" );

	CBaseEntity *pEnt = tr.m_pEnt;
	if ( pEnt )
	{
		float flDamage = sk_thunderball_lighting_damage.GetFloat();

		ClearMultiDamage();
		// Trap: swapped. The ball counts as the attacker and its owner as the inflictor.
		CTakeDamageInfo info( GetOwnerEntity(), this, flDamage, DMG_ENERGYBEAM );
		info.SetDamagePosition( tr.endpos );
		info.SetDamageForce( vecDir * sqrt( flDamage ) );

		if ( pEnt->VPhysicsGetObject() )
		{
			pEnt->VPhysicsGetObject()->ApplyForceCenter( info.GetDamageForce() * ( flDamage * 12000.0f ) );
		}

		pEnt->DispatchTraceAttack( info, vecDir, &tr );
		ApplyMultiDamage();
	}
}

void CGrenade_Thunderball::ThunderStormThink( void )
{
	float flCurTime = gpGlobals->curtime;
	float flFrac = ( m_flFullyDischargeTime - flCurTime ) / ( m_flFullyDischargeTime - m_flCreationTime );

	Vector vecDelta = m_vecTargetPosition - GetAbsOrigin();
	SetAbsVelocity( vecDelta * sk_thunderball_delta_speed_multiplier.GetFloat() );

	if ( flCurTime >= m_flNextDischargeTime )
	{
		Discharge();

		float flInterval = flFrac * ( m_flFullyDischargeTime - m_flCreationTime ) / sk_thunderball_discharge_intervals.GetFloat();
		m_flNextDischargeTime = flCurTime + MAX( flInterval, 0.0625f );
	}

	if ( flCurTime >= m_flFullyDischargeTime )
	{
		float flRadius = sk_thunderball_collision_radius.GetFloat();

		trace_t tr;
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + Vector( 0, 0, -flRadius * 4.0f ), Vector( -flRadius ), Vector( flRadius ), MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
		Explode( &tr );
		return;
	}

	SetNextThink( flCurTime + 0.0625f );
}

void CGrenade_Thunderball::InitAssociatedEffects( void )
{
	DispatchParticleEffect( "grenade_energy_trail_large", PATTACH_ABSORIGIN_FOLLOW, this );
	EmitSound( "weapon_tau.IdleFidget" );
}

void CGrenade_Thunderball::Precache( void )
{
	PrecacheModel( THUNDERBALL_MODEL );
	PrecacheModel( THUNDERBALL_BEAM );
	PrecacheParticleSystem( "grenade_energy_trail_large" );
	PrecacheParticleSystem( "grenade_abrams_shell_explode" );
	PrecacheParticleSystem( "gloun_zap" );
	PrecacheScriptSound( "weapon_tau.IdleFidget" );
	PrecacheScriptSound( "weapon_tau.UnderCharge" );
	PrecacheScriptSound( "weapon_tau.Single" );

	BaseClass::Precache();
}

void CGrenade_Thunderball::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	SetRenderMode( kRenderEnvironmental );
	m_nDamageType = DMG_SHOCK;
	SetDamage( sk_thunderball_explosion_damage.GetFloat() );
	m_flDamageRadius = sk_thunderball_explosion_radius.GetFloat();

	float flRadius = sk_thunderball_collision_radius.GetFloat();
	SetSize( Vector( -flRadius ), Vector( flRadius ) );
	SetAbsVelocity( vec3_origin );

	SetThink( &CGrenade_Thunderball::ThunderStormThink );
	SetTouch( &CGrenade_Thunderball::ThunderStormTouch );

	InitAssociatedEffects();

	float flCurTime = gpGlobals->curtime;
	m_flCreationTime = flCurTime;
	m_flFullyDischargeTime = m_flCreationTime + sk_thunderball_fully_discharge_time.GetFloat();
	m_flNextDischargeTime = m_flCreationTime + sk_thunderball_fully_discharge_time.GetFloat() / sk_thunderball_discharge_intervals.GetFloat();
	m_vecCreationPosition = GetAbsOrigin();

	Vector vecEnd = m_vecCreationPosition + vecVelocity.Normalized() * 65536.0f;

	trace_t tr;
#ifdef _MSC_VER
	UTIL_TraceHull( m_vecCreationPosition, vecEnd, Vector( flRadius * -1.125f ), Vector( flRadius * 1.125f ), MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
#else
	UTIL_TraceHull( m_vecCreationPosition, vecEnd, Vector( -flRadius ) * 1.125f, Vector( flRadius ) * 1.125f, MASK_SOLID | MASK_WATER, this, COLLISION_GROUP_PROJECTILE, &tr );
#endif

	m_vecTargetPosition = tr.endpos - ( tr.endpos - m_vecCreationPosition ).Normalized() * flRadius * 1.125f;

	SetNextThink( flCurTime + 0.0625f );
}

void CGrenade_Thunderball::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_pfnThink == static_cast< BASEPTR >( &CGrenade_Thunderball::ThunderStormThink ) )
	{
		InitAssociatedEffects();
	}
}

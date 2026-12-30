//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: RPG rocket. Hops out of the tube, ignites after 0.3 s, then steers to the laser dot
//			(env_laser_dot.cpp). It can be shot down. weapon_rpg.cpp has the launcher.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "env_laser_dot.h"
#include "particle_parse.h"
#include "ipredictionsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Shipped (skill.cfg): 1 health, player 175 damage within 300 units, NPC 30 within 75.
// Speed 192 at launch, plus 960 per second, up to 1344 units/s.
ConVar sk_detenator_rpg_health( "sk_detenator_rpg_health", "1", FCVAR_NOTIFY );
// Shipped: -1, so it also turns around for a dot behind it. 0 = only dots in front.
ConVar sk_detenator_rpg_track_min_dot( "sk_detenator_rpg_track_min_dot", "0", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_track_max_distance( "sk_detenator_rpg_track_max_distance", "4048", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_track_acceleration( "sk_detenator_rpg_track_acceleration", "400", FCVAR_NOTIFY );
// How hard it turns, 0 to 1 (shipped: 0.375). Not air drag.
ConVar sk_detenator_rpg_track_drag( "sk_detenator_rpg_track_drag", "0.8", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_max_speed( "sk_detenator_rpg_max_speed", "2000", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_intial_speed( "sk_detenator_rpg_intial_speed", "250", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_plr_dmg( "sk_detenator_rpg_plr_dmg", "100", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_plr_dmg_radius( "sk_detenator_rpg_plr_dmg_radius", "250", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_npc_dmg( "sk_detenator_rpg_npc_dmg", "30", FCVAR_NOTIFY );
ConVar sk_detenator_rpg_npc_dmg_radius( "sk_detenator_rpg_npc_dmg_radius", "75", FCVAR_NOTIFY );
// Stops steering this close to the dot. Shipped: 0, so it steers to the end.
ConVar sk_detenator_rpg_commit_radius( "sk_detenator_rpg_commit_radius", "240", FCVAR_NOTIFY );
// Explodes this close to the dot, even in mid air
ConVar sk_detenator_rpg_suicide_radius( "sk_detenator_rpg_suicide_radius", "32", FCVAR_NOTIFY );

#define RPG_MODEL	"models/weapons/w_rpg_projectile.mdl"

class CGrenade_RPG : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_RPG, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	OnRestore( void );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual bool	UseInitialTarget( void );
	virtual CBaseEntity *FindPotentialTarget( void ) const;

	void			IgniteThink( void );
};

LINK_ENTITY_TO_CLASS( grenade_rpg, CGrenade_RPG );

BEGIN_DATADESC( CGrenade_RPG )
	DEFINE_FUNCTION( IgniteThink ),
END_DATADESC()

void CGrenade_RPG::SelectModel( void )
{
	SetModel( RPG_MODEL );
}

bool CGrenade_RPG::UseInitialTarget( void )
{
	return true;
}

CBaseEntity *CGrenade_RPG::FindPotentialTarget( void ) const
{
	float flBestDist = sk_detenator_rpg_track_max_distance.GetFloat();
	CBaseEntity *pBestTarget = NULL;

	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );

	CTraceFilterSkipTwoEntities filter( this, GetOwnerEntity(), COLLISION_GROUP_NONE );

	for ( int i = 0; i < iRocketTargetAutoList::AutoList().Count(); i++ )
	{
		CEnvLaserDot *pDot = static_cast< CEnvLaserDot * >( iRocketTargetAutoList::AutoList()[i] );
		if ( !pDot || !pDot->edict() )
			continue;

		// Multiplayer: only the shooter's own dot. In single player any dot will do, a TOW launcher's too.
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() && pDot->GetOwnerEntity() != GetOwnerEntity() )
			continue;

		Vector vecTarget = pDot->BodyTarget( GetAbsOrigin() );

		trace_t tr;
		UTIL_TraceLine( GetAbsOrigin(), vecTarget, CONTENTS_SOLID|CONTENTS_MOVEABLE|CONTENTS_MONSTER|CONTENTS_DEBRIS|CONTENTS_HITBOX, this, COLLISION_GROUP_NONE, &tr );

		if ( !tr.m_pEnt || !tr.m_pEnt->MyCombatCharacterPointer() )
		{
			if ( tr.fraction < 0.9375f )
				continue;
		}

		Vector vecToTarget = vecTarget - GetAbsOrigin();
		float flDist = VectorNormalize( vecToTarget );
		float flDot = DotProduct( vecToTarget, vecForward );

		if ( flDot <= sk_detenator_rpg_track_min_dot.GetFloat() )
			continue;

		// Dots straight ahead count as close, whatever their distance. track_max_distance limits this weighted value.
		float flWeightedDist = flDist * ( 1.0f - ( flDot + 1.0f ) * 0.5f );
		if ( flWeightedDist <= flBestDist )
		{
			flBestDist = flWeightedDist;
			pBestTarget = pDot;
		}
	}

	return pBestTarget;
}

void CGrenade_RPG::IgniteThink( void )
{
	SetMoveType( MOVETYPE_FLY );
	EmitSound( "grenade_rpg.TrailLoop" );
	UTIL_SetSize( this, vec3_origin, vec3_origin );

	Vector vecTarget;
	CalculateTrackTargetPosition( vecTarget );

	Vector vecDir = ( vecTarget - GetAbsOrigin() ).Normalized();
	SetAbsVelocity( vecDir * GetAbsVelocity().Length() );

	CDisablePredictionFiltering disabler;
	DispatchParticleEffect( "grenade_rpg_trail", PATTACH_POINT_FOLLOW, this, LookupAttachment( "rocket" ), false );

	SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	SetNextThink( gpGlobals->curtime );
}

void CGrenade_RPG::Precache( void )
{
	PrecacheScriptSound( "grenade_rpg.TrailLoop" );
	PrecacheParticleSystem( "grenade_rpg_trail" );
	PrecacheModel( RPG_MODEL );

	BaseClass::Precache();
}

void CGrenade_RPG::Spawn( void )
{
	BaseClass::Spawn();

	SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );
	UTIL_SetSize( this, -Vector( 4, 4, 4 ), Vector( 4, 4, 4 ) );
}

void CGrenade_RPG::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	if ( pThrower && pThrower->IsPlayer() )
	{
		SetDamage( sk_detenator_rpg_plr_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_rpg_plr_dmg_radius.GetFloat();
	}
	else
	{
		SetDamage( sk_detenator_rpg_npc_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_rpg_npc_dmg_radius.GetFloat();
	}

	m_flTrackAcceleration = sk_detenator_rpg_track_acceleration.GetFloat();
	m_flTrackDrag = sk_detenator_rpg_track_drag.GetFloat();
	m_flTrackMaxSpeed = sk_detenator_rpg_max_speed.GetFloat();
	m_flTrackMinDistance = sk_detenator_rpg_commit_radius.GetFloat();
	m_flTrackLeadDistance = sk_detenator_rpg_suicide_radius.GetFloat();
	m_nDamageType = DMG_BLAST;

	Vector vecForward;
	AngleVectors( pThrower->GetAbsAngles(), &vecForward );
	// The hop: 300 forward and 128 up, falling with full gravity until it ignites
	SetAbsVelocity( vecForward * 300.0f + Vector( 0, 0, 128 ) );

	SetThink( &CGrenade_RPG::IgniteThink );
	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );
	SetNextThink( gpGlobals->curtime + 0.3f );

	int iHealth = clamp( sk_detenator_rpg_health.GetInt(), 0, 100 );
	if ( iHealth > 0 )
	{
		m_takedamage = DAMAGE_YES;
		m_iHealth = iHealth;
	}
}

void CGrenade_RPG::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_pfnThink == static_cast< BASEPTR >( &CBlackMesaBaseDetonator::DetonateTrackThink ) )
	{
		SetThink( &CGrenade_RPG::IgniteThink );
	}
}

void CGrenade_RPG::UpdateOnRemove( void )
{
	StopSound( "grenade_rpg.TrailLoop" );

	BaseClass::UpdateOnRemove();
}

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hornets of the hive hand and the alien grunts. Three ways to fly: seeking a target, straight with some
//			wobble (input DisableSeeking), or as a swarm that spirals forward (the SetSwarming... inputs).
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"
#include "particle_parse.h"
#include "soundent.h"
#include "autoaimsystem.h"
#include "gamerules.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar skill;

// Shipped (skill.cfg): lives 5 s, 10 damage within 30 units from the player, 9 within 25 from NPCs
ConVar sk_detenator_hornet_fuse_time( "sk_detenator_hornet_fuse_time", "5", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_health( "sk_detenator_hornet_health", "1", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_track_max_distance( "sk_detenator_hornet_track_max_distance", "512", FCVAR_NOTIFY );
// Does not speed it up (see CalculateHornetVelocity()): higher only means sharper turns
ConVar sk_detenator_hornet_track_acceleration( "sk_detenator_hornet_track_acceleration", "300", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_track_drag( "sk_detenator_hornet_track_drag", "0.4", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_track_lock_dot( "sk_detenator_hornet_track_lock_dot", "0.2", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_track_lock_distance( "sk_detenator_hornet_track_lock_distance", "20", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_max_speed( "sk_detenator_hornet_max_speed", "800", FCVAR_NOTIFY );
// Hardly matters: the first think already sets the maximum speed
ConVar sk_detenator_hornet_intial_speed( "sk_detenator_hornet_intial_speed", "200", FCVAR_NOTIFY );
// Wobble without a target: up to this many degrees per axis, every drunk_frequency seconds (shipped: 0.2)
ConVar sk_detenator_hornet_drunk_degrees( "sk_detenator_hornet_drunk_degrees", "3", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_drunk_frequency( "sk_detenator_hornet_drunk_frequency", "0.05", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_autoaim_scale( "sk_detenator_hornet_autoaim_scale", "10", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_plr_dmg( "sk_detenator_hornet_plr_dmg", "10", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_plr_dmg_radius( "sk_detenator_hornet_plr_dmg_radius", "30", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_npc_dmg( "sk_detenator_hornet_npc_dmg", "4", FCVAR_NOTIFY );
ConVar sk_detenator_hornet_npc_dmg_radius( "sk_detenator_hornet_npc_dmg_radius", "25", FCVAR_NOTIFY );
ConVar sk_hornet_swarm_alive_period_trigonometrical_scale( "sk_hornet_swarm_alive_period_trigonometrical_scale", "2.0", 0 );
// Swarm speeds in units/s, not in skill.cfg. The max_speed above does not limit a swarm.
ConVar sk_hornet_swarm_forward_speed( "sk_hornet_swarm_forward_speed", "1280.0f", 0 );
ConVar sk_hornet_swarm_side_speed( "sk_hornet_swarm_side_speed", "96.0", 0 );
ConVar sk_hornet_swarm_forward_speed_dragging_factor( "sk_hornet_swarm_forward_speed_dragging_factor", "0.125", 0 );

#define HORNET_MODEL	"models/weapons/w_hornet.mdl"

class CGrenade_Hornet : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Hornet, CBlackMesaBaseProjectile );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CGrenade_Hornet() :
		m_flCreationTime( 0.0f ),
		m_flSwarmingStartingAngle( 0.0f ),
		m_flSwarmingNoiseFactor( 0.0f ),
		m_flSwarmingRadiusScale( 1.0f ),
		m_bIsSwarming( false ),
		m_hHomingTarget( NULL ),
		m_vDrunkAngles( 0.0f, 0.0f, 0.0f ),
		m_flNextDrunkTime( 0.0f ),
		m_bShouldSeekTarget( true )
	{
	}

	virtual void	Precache( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );
	virtual CBaseEntity *FindPotentialTarget( void ) const;
	virtual void	CalculateTrackTargetPosition( Vector &vecTarget );
	virtual bool	ShouldMakeDangerSound( void ) const;
	virtual int		GetDangerSoundFlags( void ) const;

	void			HornetSeekThink( void );
	void			HornetTouch( CBaseEntity *pOther );
	bool			IsThrownByPlayer( void ) const;

	void			InputDisableSeeking( inputdata_t &inputdata );
	void			InputSetSwarmingWithStartingAngle( inputdata_t &inputdata );
	void			InputSetSwarmingWithNoiseFactor( inputdata_t &inputdata );
	void			InputSetSwarmingWithRadiusScale( inputdata_t &inputdata );

private:
	void			CalculateHornetVelocity( const Vector &vecDir, float flDist, Vector &vecVelocity )
	{
		int nTickScale = IsSimulatingOnAlternateTicks() ? 2 : 1;
		float flDrag = m_flTrackDrag;

		float flDot = -1.0f;
		if ( m_hHomingTarget.Get() )
		{
			Vector vecCurDir = GetAbsVelocity();
			VectorNormalize( vecCurDir );
			flDot = DotProduct( vecCurDir, vecDir );
		}

		if ( flDot >= sk_detenator_hornet_track_lock_dot.GetFloat() && flDist <= sk_detenator_hornet_track_lock_distance.GetFloat() )
		{
			vecVelocity = vecDir * m_flTrackAcceleration * nTickScale;
		}
		else
		{
			vecVelocity = ( 1.0f - flDrag ) * GetAbsVelocity();
			vecVelocity += vecDir * m_flTrackAcceleration * nTickScale * flDrag;
		}

		float flSpeed = vecVelocity.Length();
		float flMaxSpeed = ( GetWaterLevel() == 3 ) ? 300.0f : m_flTrackMaxSpeed;
		// Always flies at exactly the maximum speed, 300 under water
		if ( flSpeed > 0.0f && ( flSpeed > flMaxSpeed || flSpeed < flMaxSpeed ) )
		{
			vecVelocity *= flMaxSpeed / flSpeed;
		}
	}

	float			m_flCreationTime;
	float			m_flSwarmingStartingAngle;
	float			m_flSwarmingNoiseFactor;
	float			m_flSwarmingRadiusScale;
	Vector			m_vecInitialDirectionForward;
	Vector			m_vecInitialDirectionRight;
	Vector			m_vecInitialDirectionUp;
	bool			m_bIsSwarming;
	EHANDLE			m_hHomingTarget;
	QAngle			m_vDrunkAngles;
	float			m_flNextDrunkTime;
	bool			m_bShouldSeekTarget;
	CNetworkVar( bool, m_bRedHornet );
};

BEGIN_DATADESC( CGrenade_Hornet )
	DEFINE_FIELD( m_hHomingTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bShouldSeekTarget, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vDrunkAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_bRedHornet, FIELD_BOOLEAN ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableSeeking", InputDisableSeeking ),
	DEFINE_FUNCTION( HornetSeekThink ),
	DEFINE_FUNCTION( HornetTouch ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetSwarmingWithStartingAngle", InputSetSwarmingWithStartingAngle ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetSwarmingWithNoiseFactor", InputSetSwarmingWithNoiseFactor ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetSwarmingWithRadiusScale", InputSetSwarmingWithRadiusScale ),
	DEFINE_FIELD( m_flCreationTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSwarmingStartingAngle, FIELD_FLOAT ),
	DEFINE_FIELD( m_flSwarmingNoiseFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_flSwarmingRadiusScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecInitialDirectionForward, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecInitialDirectionRight, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecInitialDirectionUp, FIELD_VECTOR ),
	DEFINE_FIELD( m_bIsSwarming, FIELD_BOOLEAN ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CGrenade_Hornet, DT_Grenade_Hornet )
	SendPropExclude( "DT_BlackMesaBaseProjectile", "m_angRotation" ),
	SendPropExclude( "DT_BlackMesaBaseProjectile", "m_angAbsRotation" ),
	SendPropExclude( "DT_AnimTimeMustBeFirst", "m_flAnimTime" ),
	SendPropBool( SENDINFO( m_bRedHornet ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( grenade_hornet, CGrenade_Hornet );

void CGrenade_Hornet::SelectModel( void )
{
	SetModel( HORNET_MODEL );
}

void CGrenade_Hornet::InputDisableSeeking( inputdata_t &inputdata )
{
	m_bShouldSeekTarget = false;
}

inline bool CGrenade_Hornet::ShouldMakeDangerSound( void ) const
{
	// Only about half of the bursting hornets make a sound that scares NPCs
	return RandomFloat( 0.0f, 1.0f ) < 0.5625f;
}

inline void CGrenade_Hornet::InputSetSwarmingWithRadiusScale( inputdata_t &inputdata )
{
	m_flSwarmingRadiusScale = inputdata.value.Float();
	m_bIsSwarming = true;

#ifdef _MSC_VER
	m_flAIWarnRadius *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
	m_flAIWarnTime *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
#else
	float flWarnRadius = m_flAIWarnRadius;
	m_flAIWarnRadius = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnRadius : 0.0f;
	float flWarnTime = m_flAIWarnTime;
	m_flAIWarnTime = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnTime : 0.0f;
#endif
}

inline void CGrenade_Hornet::InputSetSwarmingWithNoiseFactor( inputdata_t &inputdata )
{
	m_flSwarmingNoiseFactor = inputdata.value.Float();
	m_bIsSwarming = true;

#ifdef _MSC_VER
	m_flAIWarnRadius *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
	m_flAIWarnTime *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
#else
	float flWarnRadius = m_flAIWarnRadius;
	m_flAIWarnRadius = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnRadius : 0.0f;
	float flWarnTime = m_flAIWarnTime;
	m_flAIWarnTime = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnTime : 0.0f;
#endif
}

inline void CGrenade_Hornet::InputSetSwarmingWithStartingAngle( inputdata_t &inputdata )
{
	m_flSwarmingStartingAngle = inputdata.value.Float();
	m_bIsSwarming = true;

#ifdef _MSC_VER
	m_flAIWarnRadius *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
	m_flAIWarnTime *= ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? 1.0f : 0.0f;
#else
	float flWarnRadius = m_flAIWarnRadius;
	m_flAIWarnRadius = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnRadius : 0.0f;
	float flWarnTime = m_flAIWarnTime;
	m_flAIWarnTime = ( RandomFloat( 0.0f, 1.0f ) <= 0.375f ) ? flWarnTime : 0.0f;
#endif
}

inline void CGrenade_Hornet::DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal )
{
	QAngle angAngles;
	VectorAngles( vecNormal, angAngles );
	DispatchParticleEffect( "grenade_hornet_detonate", GetAbsOrigin(), angAngles );
}

inline void CGrenade_Hornet::DispatchExplodeDecal( trace_t *pTrace )
{
	UTIL_DecalTrace( pTrace, "YellowBlood" );
}

inline void CGrenade_Hornet::DispatchExplodeSound( void )
{
	EmitSound( "weapon_hivehand.Burst" );
}

inline void CGrenade_Hornet::CalculateTrackTargetPosition( Vector &vecTarget )
{
	if ( m_bShouldSeekTarget && !m_hHomingTarget.Get() )
	{
		m_hHomingTarget = FindPotentialTarget();
	}

	if ( m_bShouldSeekTarget && m_hHomingTarget.Get() )
	{
		vecTarget = m_hHomingTarget->BodyTarget( GetAbsOrigin(), true );
		return;
	}

	if ( GetAbsVelocity().IsValid() )
	{
		vecTarget = GetAbsOrigin() + GetAbsVelocity() * 2.0f;
		VectorAngles( GetAbsVelocity(), m_vDrunkAngles );
	}
	else
	{
		Vector vecForward;
		AngleVectors( GetAbsAngles(), &vecForward );
		vecTarget = GetAbsOrigin() + vecForward * 128.0f;
		VectorAngles( vecForward, m_vDrunkAngles );
	}
}

inline void CGrenade_Hornet::HornetSeekThink( void )
{
	if ( !IsInWorld() )
	{
		Remove();
		return;
	}

	if ( m_flDetonateTimer >= 0.0f && m_flDetonateTimer - gpGlobals->curtime <= 0.0f )
	{
		Detonate();
		return;
	}

	float flCurTime = gpGlobals->curtime;

	if ( m_bIsSwarming )
	{
		float flScale = sk_hornet_swarm_alive_period_trigonometrical_scale.GetFloat();
		float flPhase = ( flCurTime - m_flCreationTime ) * M_PI_F * flScale;
		float flDragFactor = sk_hornet_swarm_forward_speed_dragging_factor.GetFloat();
		float flBaseForwardSpeed = sk_hornet_swarm_forward_speed.GetFloat();
		float flForwardSpeed = ( cos( flPhase + m_flSwarmingStartingAngle ) * flDragFactor + 1.0f ) * flBaseForwardSpeed;
		float flSideSpeed = sk_hornet_swarm_side_speed.GetFloat() * m_flSwarmingRadiusScale;

		Vector vecForwardVel = m_vecInitialDirectionForward * flForwardSpeed;
		float flAngle = flPhase + m_flSwarmingStartingAngle;
		float flSin = sinf( flAngle );
		float flCos = cosf( flAngle );
		Vector vecSwirl = vecForwardVel + m_vecInitialDirectionUp * flSin * flSideSpeed + m_vecInitialDirectionRight * flCos * flSideSpeed;

		float flNoiseSin = sin( cos( flAngle ) * M_PI_F );
		float flNoiseCos = cos( sin( flAngle ) * M_PI_F ) + 0.3125f;
		Vector vecNoise = vecForwardVel * 0.75f + m_vecInitialDirectionRight * flNoiseSin * flSideSpeed * 2.0f + m_vecInitialDirectionUp * flNoiseCos * flSideSpeed * 2.0f;

		Vector vecVelocity;
		VectorLerp( vecSwirl, vecNoise, ( m_flSwarmingNoiseFactor < 0.0f ) ? 0.0f : ( ( m_flSwarmingNoiseFactor > 1.0f ) ? 1.0f : m_flSwarmingNoiseFactor ), vecVelocity );
		SetAbsVelocity( vecVelocity );
		SetNextThink( flCurTime + 0.03125f );

		if ( GetWaterLevel() == 3 )
		{
			UTIL_BubbleTrail( GetAbsOrigin() - GetAbsVelocity() * 0.125f, GetAbsOrigin(), 4 );
		}
	}
	else
	{
		if ( m_bShouldSeekTarget )
		{
			if ( m_hHomingTarget == NULL )
			{
				if ( flCurTime >= m_flNextDrunkTime )
				{
					m_hHomingTarget = FindPotentialTarget();
				}
			}
		}

		if ( m_hHomingTarget.Get() )
		{
			Vector vecTarget;
			Vector vecVelocity;
			CalculateTrackTargetPosition( vecTarget );

			Vector vecDir = vecTarget - GetAbsOrigin();
			float flDist = VectorNormalize( vecDir );
			CalculateHornetVelocity( vecDir, flDist, vecVelocity );

			QAngle angVelocity;
			VectorAngles( vecVelocity, angVelocity );
			SetAbsAngles( angVelocity );
			SetAbsVelocity( vecVelocity );
		}
		else
		{
			if ( flCurTime >= m_flNextDrunkTime )
			{
				float flDegrees = sk_detenator_hornet_drunk_degrees.GetFloat();
				m_vDrunkAngles.x = fmodf( m_vDrunkAngles.x + RandomFloat( -flDegrees, flDegrees ), 360.0f );
				m_vDrunkAngles.y = fmodf( m_vDrunkAngles.y + RandomFloat( -flDegrees, flDegrees ), 360.0f );
				m_vDrunkAngles.z = fmodf( m_vDrunkAngles.z + RandomFloat( -flDegrees, flDegrees ), 360.0f );
				m_flNextDrunkTime = flCurTime + sk_detenator_hornet_drunk_frequency.GetFloat();
			}

			float flDeltaTime = flCurTime - GetLastThink();
			QAngle angAngles = GetAbsAngles();
			float flTurnRate = flDeltaTime * 360.0f;
			angAngles.x = ApproachAngle( m_vDrunkAngles.x, angAngles.x, flTurnRate );
			angAngles.y = ApproachAngle( m_vDrunkAngles.y, angAngles.y, flTurnRate );
			angAngles.z = ApproachAngle( m_vDrunkAngles.z, angAngles.z, flTurnRate );

			Vector vecForward;
			Vector vecVelocity;
			AngleVectors( angAngles, &vecForward );
			CalculateHornetVelocity( vecForward, 0.0f, vecVelocity );

			QAngle angVelocity;
			VectorAngles( vecVelocity, angVelocity );
			SetAbsAngles( angVelocity );
			SetAbsVelocity( vecVelocity );
		}

		if ( GetWaterLevel() == 3 )
		{
			UTIL_BubbleTrail( GetAbsOrigin() - GetAbsVelocity() * 0.1f, GetAbsOrigin(), 4 );
		}

		SetNextThink( flCurTime + 0.0625f );
	}
}

inline void CGrenade_Hornet::HornetTouch( CBaseEntity *pOther )
{
	if ( pOther == GetThrower() )
		return;

	if ( !pOther->IsSolid() )
		return;
	if ( pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE )
		return;

	const trace_t *pTrace = &CBaseEntity::GetTouchTrace();
	if ( pTrace->surface.flags & SURF_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	// Trap: this explodes, and the code below then explodes it a second time. A hornet from an NPC deals its blast
	// twice, unless it hit something its thrower does not hate while seeking.
	if ( !IsThrownByPlayer() )
	{
		Detonate();
	}

	if ( m_bShouldSeekTarget )
	{
		if ( GetThrower() )
		{
			if ( !pOther->IsPlayer() )
			{
				Disposition_t nRelation = GetThrower()->IRelationType( pOther );
				// Seeking hornets bounce off anything the thrower does not hate, walls included
				if ( nRelation == D_FR || nRelation == D_NU || nRelation == D_LI )
				{
					Vector vecVelocity = GetAbsVelocity();
					float flSpeed = VectorNormalize( vecVelocity );

					Vector vecNormal = pTrace->plane.normal;
					float flDot = DotProduct( vecVelocity, vecNormal );
					float flScale = random->RandomFloat( -0.2f, 1.0f ) + 1.0f;
					float flBounce = -flDot * flScale;
					Vector vecDir;
					VectorMA( vecVelocity, flBounce, vecNormal, vecDir );

					VectorAdd( RandomVector( -0.2f, 0.2f ), vecDir, vecDir );
					VectorNormalize( vecDir );

					SetAbsOrigin( GetAbsOrigin() + vecNormal * 4.0f );
					SetAbsVelocity( vecDir * flSpeed );
					VectorAngles( vecDir, m_vDrunkAngles );
					SetAbsAngles( m_vDrunkAngles );
					return;
				}
			}
		}
	}

	trace_t tr;
	memcpy( &tr, pTrace, sizeof( trace_t ) );
	Explode( &tr );
}

bool CGrenade_Hornet::IsThrownByPlayer( void ) const
{
	CBaseCombatCharacter *pThrower = GetThrower();
	if ( !pThrower )
		return false;

	return pThrower->IsPlayer();
}

inline CBaseEntity *CGrenade_Hornet::FindPotentialTarget( void ) const
{
	CBaseCombatCharacter *pThrower = GetThrower();
	if ( pThrower && pThrower->IsNPC() && pThrower->GetEnemy() && pThrower->FInViewCone( pThrower->GetEnemy() ) && pThrower->FVisible( pThrower->GetEnemy(), MASK_BLOCKLOS ) )
	{
		return pThrower->GetEnemy();
	}

	CUtlVector< EHANDLE > candidates;
	if ( AutoAimSystem()->GetAutoAimCandidates( candidates ) )
	if ( candidates.Count() )
	{
		CBaseEntity *pBestTarget = NULL;
		float flBestScore = -1.0f;
		CTraceFilterSkipTwoEntities filter( this, pThrower, COLLISION_GROUP_NONE );

		Vector vecForward;
		GetVectors( &vecForward, NULL, NULL );

		for ( int i = 0; i < candidates.Count(); i++ )
		{
			CBaseEntity *pCandidate = candidates[i];
			if ( pCandidate == this || pCandidate == pThrower )
				continue;

			if ( g_pGameRules->IsMultiplayer() )
			if ( GetOwnerEntity() && GetOwnerEntity()->MyCombatCharacterPointer() )
			{
				if ( pCandidate->IsPlayer() )
				{
					if ( g_pGameRules->IsTeamplay() && GetOwnerEntity()->GetTeamNumber() == pCandidate->GetTeamNumber() )
						continue;
				}
				else if ( GetOwnerEntity()->MyCombatCharacterPointer()->IRelationType( pCandidate ) != D_HT )
				{
					continue;
				}
			}

			// Never seeks these. The checks below also rule out assassins on normal and hard, and targets on the other
			// side of the water surface.
			switch ( pCandidate->Classify() )
			{
			case CLASS_BARNACLE:
			case CLASS_MACHINE:
			case CLASS_INSECT:
			case CLASS_SNARK:
				continue;
			}

			if ( skill.GetInt() > 1 && FClassnameIs( pCandidate, "npc_human_assassin" ) )
				continue;

			if ( GetWaterLevel() != 3 && pCandidate->GetWaterLevel() == 3 )
				continue;

			if ( GetWaterLevel() == 3 && pCandidate->GetWaterLevel() == 0 )
				continue;

			const Vector &vecOrigin = GetAbsOrigin();
			Vector vecTarget = pCandidate->BodyTarget( vecOrigin, true );
			Vector vecToTarget = vecTarget - GetAbsOrigin();
			float flDist = VectorNormalize( vecToTarget );
			if ( flDist > sk_detenator_hornet_track_max_distance.GetFloat() || DotProduct( vecToTarget, vecForward ) < 0.0f )
				continue;

			Vector vecNearest = UTIL_PointOnLineNearestPoint( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, vecTarget );
			Vector vecDelta = vecTarget - vecNearest;
			float flRadius = pCandidate->GetAutoAimRadius();
			float flDistSqr = vecDelta.LengthSqr();
			float flMaxDistSqr = Square( flRadius * sk_detenator_hornet_autoaim_scale.GetFloat() );
			float flScore = 0.0f;
			if ( flDistSqr <= flMaxDistSqr )
			{
				flScore = 1.0f - flDistSqr / flMaxDistSqr;
			}

			if ( flScore <= flBestScore )
				continue;

			trace_t tr;
			UTIL_TraceLine( vecOrigin, vecTarget, MASK_SHOT, &filter, &tr );
			if ( tr.fraction < 1.0f && tr.m_pEnt != pCandidate )
				continue;

			flBestScore = flScore;
			pBestTarget = pCandidate;
		}

		return pBestTarget;
	}

	return NULL;
}

inline void CGrenade_Hornet::Precache( void )
{
	PrecacheModel( "sprites/hornettrail.vmt" );
	PrecacheParticleSystem( "grenade_hornet_trail" );
	PrecacheParticleSystem( "grenade_hornet_trail_secondary" );
	PrecacheParticleSystem( "grenade_hornet_detonate" );
	PrecacheScriptSound( "weapon_hivehand.Burst" );
	PrecacheScriptSound( "weapon_hivehand.Buzz" );
	PrecacheModel( HORNET_MODEL );

	BaseClass::Precache();
}

inline void CGrenade_Hornet::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_bRedHornet = ( random->RandomInt( 0, 1 ) == 1 );

	if ( pThrower && pThrower->IsPlayer() )
	{
		SetDamage( sk_detenator_hornet_plr_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_hornet_plr_dmg_radius.GetFloat();
	}
	else
	{
		SetDamage( sk_detenator_hornet_npc_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_hornet_npc_dmg_radius.GetFloat();
	}

	SetDetonateTimer( sk_detenator_hornet_fuse_time.GetFloat() );
	m_flTrackAcceleration = sk_detenator_hornet_track_acceleration.GetFloat();
	m_flTrackDrag = sk_detenator_hornet_track_drag.GetFloat();
	m_flTrackMaxSpeed = sk_detenator_hornet_max_speed.GetFloat();
	m_nDamageType = DMG_NEVERGIB;
	m_flShakeAmplitude = 2.0f;
	m_flShakeRadius = 128.0f;

	SetThink( &CGrenade_Hornet::HornetSeekThink );
	SetTouch( &CGrenade_Hornet::HornetTouch );

	int iHealth = clamp( sk_detenator_hornet_health.GetInt(), 0, 100 );
	if ( iHealth > 0 )
	{
		m_takedamage = DAMAGE_YES;
		m_iHealth = iHealth;
	}

	VectorAngles( GetAbsVelocity(), m_vDrunkAngles );
	SetAbsAngles( m_vDrunkAngles );

	m_flAIWarnRadius = 384.0f;
	m_flAIWarnTime = RandomFloat( 0.125f, 0.375f );
	m_flCreationTime = gpGlobals->curtime;

	m_vecInitialDirectionForward = vecVelocity.Normalized();
	QAngle angDirection;
	VectorAngles( m_vecInitialDirectionForward, angDirection );
	AngleVectors( angDirection, &m_vecInitialDirectionForward, &m_vecInitialDirectionRight, &m_vecInitialDirectionUp );
}

inline int CGrenade_Hornet::GetDangerSoundFlags( void ) const
{
	return BaseClass::GetDangerSoundFlags() | SOUND_CONTEXT_EXCLUDE_COMBINE;
}

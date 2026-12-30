//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_xen_grunt, the grunt of the Xen chapters. 165 health, hornets at 96-6144 units, claw within 64,
//			jump claw 64-192. It can jump, dodge sideways when aimed at and fire swarms of hornets.
//
// What it does next is decided by a behaviour tree script, not by SelectSchedule: the map keys
// "mainbehaviortreename" and "assaultbehaviortreename" (ai_behaviortreehost.h) name the script files. This file
// supplies the conditions, tasks and attacks those scripts use.
//
// skill.cfg only sets the two viewpunch cvars, so all other defaults here are the real values.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "soundent.h"
#include "npcevent.h"
#include "ai_squad.h"
#include "ai_localnavigator.h"
#include "ai_moveprobe.h"
#include "ai_blended_movement.h"
#include "ai_baseactor.h"
#include "ai_behaviortreehost.h"
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_xen_grunt_health( "sk_xen_grunt_health", "165.0", 0 );
// The shot count counts attack animations, not hornets. Intervals and rests are in seconds.
ConVar sk_xen_grunt_burst_interval_min( "sk_xen_grunt_burst_interval_min", "0.125", 0 );
ConVar sk_xen_grunt_burst_interval_max( "sk_xen_grunt_burst_interval_max", "0.175", 0 );
ConVar sk_xen_grunt_burst_shot_count_min( "sk_xen_grunt_burst_shot_count_min", "8", 0 );
ConVar sk_xen_grunt_burst_shot_count_max( "sk_xen_grunt_burst_shot_count_max", "12", 0 );
ConVar sk_xen_grunt_shot_rest_interval_min( "sk_xen_grunt_shot_rest_interval_min", "0.5", 0 );
ConVar sk_xen_grunt_shot_rest_interval_max( "sk_xen_grunt_shot_rest_interval_max", "0.75", 0 );
// Limits for jumps along jump links, in units. After a jump it waits 3.5 to 7 s before the next one.
ConVar sk_xen_grunt_jump_rise_maximum( "sk_xen_grunt_jump_rise_maximum", "192.0", 0 );
ConVar sk_xen_grunt_jump_distance_maximum( "sk_xen_grunt_jump_distance_maximum", "512.0", 0 );
ConVar sk_xen_grunt_jump_drop_maximum( "sk_xen_grunt_jump_drop_maximum", "384.0", 0 );
ConVar sk_xen_grunt_jump_horizontal_speed_maximum( "sk_xen_grunt_jump_horizontal_speed_maximum", "384.0", 0 );
ConVar sk_xen_grunt_jump_gravity( "sk_xen_grunt_jump_gravity", "1.0", 0 );
ConVar sk_xen_grunt_jump_cooldown_minimum( "sk_xen_grunt_jump_cooldown_minimum", "3.5", 0 );
ConVar sk_xen_grunt_jump_cooldown_maximum( "sk_xen_grunt_jump_cooldown_maximum", "7.0", 0 );
ConVar sk_xen_grunt_range1_distance_minimum( "sk_xen_grunt_range1_distance_minimum", "96.0", 0 );
ConVar sk_xen_grunt_range1_distance_maximum( "sk_xen_grunt_range1_distance_maximum", "6144.0", 0 );
// The cone_angle cvars are cosines, not angles: 0.866 is 30 degrees to either side, 0.793 is 37.5.
ConVar sk_xen_grunt_range1_cone_angle( "sk_xen_grunt_range1_cone_angle", "0.86602540378443864676372317075294", 0 );
ConVar sk_xen_grunt_melee1_distance_minimum( "sk_xen_grunt_melee1_distance_minimum", "0.0", 0 );
ConVar sk_xen_grunt_melee1_distance_maximum( "sk_xen_grunt_melee1_distance_maximum", "64.0", 0 );
ConVar sk_xen_grunt_melee1_cone_angle( "sk_xen_grunt_melee1_cone_angle", "0.86602540378443864676372317075294", 0 );
ConVar sk_xen_grunt_melee2_distance_minimum( "sk_xen_grunt_melee2_distance_minimum", "64.0", 0 );
ConVar sk_xen_grunt_melee2_distance_maximum( "sk_xen_grunt_melee2_distance_maximum", "192.0", 0 );
ConVar sk_xen_grunt_melee2_cone_angle( "sk_xen_grunt_melee2_cone_angle", "0.7933533402912351645797769615013", 0 );
ConVar sk_xen_grunt_melee_delta_z_maximum( "sk_xen_grunt_melee_delta_z_maximum", "64.0", 0 );
ConVar sk_xen_grunt_melee_damage( "sk_xen_grunt_melee_damage", "25.0", 0 );
ConVar sk_xen_grunt_melee_trace_distance( "sk_xen_grunt_melee_trace_distance", "32.0", 0 );
ConVar sk_xen_grunt_melee_force( "sk_xen_grunt_melee_force", "512.0", 0 );
ConVar sk_xen_grunt_melee_viewpunch_low( "sk_xen_grunt_melee_viewpunch_low", "0", 0 );
ConVar sk_xen_grunt_melee_viewpunch_high( "sk_xen_grunt_melee_viewpunch_high", "0", 0 );
// Swarm mode: 4 hornets per shot in a circle of 12 units, twice as many shots per burst, twice as long rests.
ConVar sk_xen_grunt_hornet_swarm_projectiles_amount( "sk_xen_grunt_hornet_swarm_projectiles_amount", "4", 0 );
ConVar sk_xen_grunt_hornet_swarm_projectiles_offset_radius( "sk_xen_grunt_hornet_swarm_projectiles_offset_radius", "12.0", 0 );
ConVar sk_xen_grunt_hornet_swarm_burst_interval_scale( "sk_xen_grunt_hornet_swarm_burst_interval_scale", "1.0", 0 );
ConVar sk_xen_grunt_hornet_swarm_burst_shot_count_scale( "sk_xen_grunt_hornet_swarm_burst_shot_count_scale", "2.0", 0 );
ConVar sk_xen_grunt_hornet_swarm_shot_rest_interval_scale( "sk_xen_grunt_hornet_swarm_shot_rest_interval_scale", "2.0", 0 );
ConVar sk_xen_grunt_hornet_swarm_radius_scale( "sk_xen_grunt_hornet_swarm_radius_scale", "1.5", 0 );
// Dodge check every 1.75 to 5.25 s, see UpdateEnemyGunDirectionAvoidance. Chance is 0 to 1.
ConVar sk_xen_grunt_dodge_chance( "sk_xen_grunt_dodge_chance", "1.0", 0 );
ConVar sk_xen_grunt_dodge_span_abosolute_minimum( "sk_xen_grunt_dodge_span_abosolute_minimum", "0.5625", 0 );
ConVar sk_xen_grunt_dodge_span_randomization_minimum( "sk_xen_grunt_dodge_span_randomization_minimum", "1.75", 0 );
ConVar sk_xen_grunt_dodge_span_randomization_maximum( "sk_xen_grunt_dodge_span_randomization_maximum", "5.25", 0 );
ConVar sk_xen_grunt_dodge_ledge_distance_check( "sk_xen_grunt_dodge_ledge_distance_check", "160.0", 0 );

int ACT_DODGE_LEFT;
int ACT_DODGE_RIGHT;

extern int AE_AGRUNT_RANGE_ATTACK1;
extern int AE_AGRUNT_MELEE_ATTACK_LOW;
extern int AE_AGRUNT_MELEE_ATTACK_HIGH;

extern bool BreakOrDropPlayerHeldItem( CBaseEntity *pBreaker, CBaseEntity *pHeld, CTakeDamageInfo *pInfo, float flDamage );

enum
{
	// Switch swarm mode for all following shots. Only behaviour tree scripts use these tasks.
	TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_DISABLE = LAST_SHARED_TASK + 22,
	TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_ENABLE,
};

enum
{
	// For the behaviour tree: at most one of the two dodge conditions is set.
	COND_XEN_GRUNT_WANT_DODGE_LEFT = LAST_SHARED_CONDITION,
	COND_XEN_GRUNT_WANT_DODGE_RIGHT,
	COND_XEN_GRUNT_HEALTH_MEDIUM,						// 35% to 66% health
	COND_XEN_GRUNT_HEALTH_LOW,							// Below 35% health
};

class CNPC_XenGrunt;

//-----------------------------------------------------------------------------
class CAI_XenGruntMotor : public CAI_BlendedMotor
{
	DECLARE_CLASS( CAI_XenGruntMotor, CAI_BlendedMotor );
	DECLARE_DATADESC();
public:
	CAI_XenGruntMotor( CNPC_XenGrunt *pOuter );

	virtual void			MoveJumpStart( const Vector &velocity );
	virtual int				MoveJumpExecute();
	virtual AIMoveResult_t	MoveJumpStop();

	CNPC_XenGrunt			*GetOuter();
};

//-----------------------------------------------------------------------------
class CAI_XenGruntBase : public CAI_BaseActor
{
	DECLARE_CLASS( CAI_XenGruntBase, CAI_BaseActor );
	DECLARE_DATADESC();
};

typedef CAI_BehaviorTreeHost<CAI_XenGruntBase> CNPC_XenGrunt_BehaviorTreeHost;

//-----------------------------------------------------------------------------
class CNPC_XenGrunt : public CNPC_XenGrunt_BehaviorTreeHost
{
	DECLARE_CLASS( CNPC_XenGrunt, CNPC_XenGrunt_BehaviorTreeHost );
	DECLARE_DATADESC();
public:
	CNPC_XenGrunt()
		: m_bIsSwarmingEnabled( false ),
		  m_flNextObstacleCheckTime( 0 ),
		  m_flNextJumpAvailableTime( 0 ),
		  m_flLastTakeDamageTime( 0 ),
		  m_flTakeDamageAccumulationDuration( 0.109375f ),
		  m_flAccumulatedDamage( 0 ),
		  m_flNextDodgeAvailableTime( 0 ),
		  m_flNextDodgeCheckTime( 0 )
	{
	}

	virtual void		Spawn();
	virtual void		Precache();
	virtual Class_T		Classify();
	virtual int			OnTakeDamage( const CTakeDamageInfo &info );
	virtual bool		CanStandOn( CBaseEntity *pSurface ) const;
	virtual void		StartTouch( CBaseEntity *pOther );
	virtual void		HandleAnimEvent( animevent_t *pEvent );
	virtual CAI_Motor	*CreateMotor();
	virtual void		GatherConditions();
	virtual void		StartTask( const Task_t *pTask );
	virtual void		RunTask( const Task_t *pTask );
	virtual void		CheckFlinches();
	virtual void		ClearCondition( int iCondition );
	virtual int			GetSoundInterests();
	virtual void		DeathSound( const CTakeDamageInfo &info );
	virtual void		AlertSound();
	virtual void		IdleSound();
	virtual void		PainSound( const CTakeDamageInfo &info );
	virtual float		MaxYawSpeed();
	virtual bool		IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const;
	virtual float		GetMaxJumpSpeed() const;
	virtual float		GetJumpGravity() const;
	virtual bool		OverrideMove( float flInterval );
	virtual bool		OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval );
	virtual bool		ValidEyeTarget( const Vector &lookTargetPos );
	virtual void		OnUpdateShotRegulator();
	virtual int			RangeAttack1Conditions( float flDot, float flDist );
	virtual int			MeleeAttack1Conditions( float flDot, float flDist );
	virtual int			MeleeAttack2Conditions( float flDot, float flDist );
	virtual float		InnateRange1MinRange();
	virtual float		InnateRange1MaxRange();
	virtual bool		IsHeavyDamage( const CTakeDamageInfo &info );
	virtual bool		ValidHeadTarget( const Vector &lookTargetPos );

	void				AddJumpCooldown( bool bForce );
	bool				IsInJumpCooldown() const;

private:
	void				ShootHornet( bool bSwarm );
	void				MeleeAttack( bool bLow );
	void				LocalNavigatorCheckForObstacles( float flInterval );
	void				GatherAvoidanceConditions( const Vector &vecPos );
	void				UpdateEnemyGunDirectionAvoidance();

	DEFINE_CUSTOM_AI;

	bool				m_bIsSwarmingEnabled;
	float				m_flNextObstacleCheckTime;
	float				m_flNextJumpAvailableTime;
	float				m_flLastTakeDamageTime;
	float				m_flTakeDamageAccumulationDuration;
	float				m_flAccumulatedDamage;
	float				m_flNextDodgeAvailableTime;
	float				m_flNextDodgeCheckTime;
};

//-----------------------------------------------------------------------------
inline CNPC_XenGrunt *CAI_XenGruntMotor::GetOuter()
{
	return static_cast<CNPC_XenGrunt *>( BaseClass::GetOuter() );
}

//-----------------------------------------------------------------------------
Class_T CNPC_XenGrunt::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

//-----------------------------------------------------------------------------
int CNPC_XenGrunt::MeleeAttack1Conditions( float flDot, float flDist )
{
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
		return COND_NONE;

	float flMaxDeltaZ = sk_xen_grunt_melee_delta_z_maximum.GetFloat();
	if ( abs( EyePosition().z - pEnemy->EyePosition().z ) > flMaxDeltaZ )
		return COND_NONE;

	float flMinDist = sk_xen_grunt_melee1_distance_minimum.GetFloat();
	float flMaxDist = sk_xen_grunt_melee1_distance_maximum.GetFloat();
	float flConeAngle = sk_xen_grunt_melee1_cone_angle.GetFloat();
	if ( flMinDist > flDist )
		return COND_NONE;
	if ( flDist > flMaxDist )
		return COND_NONE;
	if ( flConeAngle > flDot )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

//-----------------------------------------------------------------------------
int CNPC_XenGrunt::MeleeAttack2Conditions( float flDot, float flDist )
{
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
		return COND_NONE;

	float flMaxDeltaZ = sk_xen_grunt_melee_delta_z_maximum.GetFloat();
	if ( abs( EyePosition().z - pEnemy->EyePosition().z ) > flMaxDeltaZ )
		return COND_NONE;

	float flMinDist = sk_xen_grunt_melee2_distance_minimum.GetFloat();
	float flMaxDist = sk_xen_grunt_melee2_distance_maximum.GetFloat();
	float flConeAngle = sk_xen_grunt_melee2_cone_angle.GetFloat();
	if ( flMinDist > flDist )
		return COND_NONE;
	if ( flDist > flMaxDist )
		return COND_NONE;
	if ( flConeAngle > flDot )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK2;
}

//-----------------------------------------------------------------------------
float CNPC_XenGrunt::InnateRange1MinRange()
{
	return sk_xen_grunt_range1_distance_minimum.GetFloat();
}

//-----------------------------------------------------------------------------
float CNPC_XenGrunt::InnateRange1MaxRange()
{
	return sk_xen_grunt_range1_distance_maximum.GetFloat();
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::ValidEyeTarget( const Vector &lookTargetPos )
{
	return ValidHeadTarget( lookTargetPos );
}

//-----------------------------------------------------------------------------
float CNPC_XenGrunt::MaxYawSpeed()
{
	// Swarm mode turns four times slower, so the player can run around it
	float flScale = m_bIsSwarmingEnabled ? 0.125f : 0.5f;
	float flYawSpeed;

	switch ( GetActivity() )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		flYawSpeed = 45.0f;
		break;

	case ACT_RUN:
		flYawSpeed = 15.0f;
		break;

	case ACT_RUN_HURT:
		flYawSpeed = 15.0f;
		break;

	case ACT_MELEE_ATTACK1:
	case ACT_MELEE_ATTACK2:
		flYawSpeed = 15.0f;
		break;

	case ACT_WALK:
		flYawSpeed = 20.0f;
		break;

	case ACT_WALK_CROUCH:
		flYawSpeed = 20.0f;
		break;

	case ACT_WALK_AIM:
		flYawSpeed = 25.0f;
		break;

	case ACT_RUN_AIM:
		flYawSpeed = 25.0f;
		break;

	case ACT_RANGE_ATTACK1:
	case ACT_RANGE_ATTACK2:
		flYawSpeed = 25.0f;
		break;

	default:
		flYawSpeed = 35.0f;
		break;
	}

	return flYawSpeed * flScale;
}

//-----------------------------------------------------------------------------
float CNPC_XenGrunt::GetMaxJumpSpeed() const
{
	return sk_xen_grunt_jump_horizontal_speed_maximum.GetFloat();
}

//-----------------------------------------------------------------------------
float CNPC_XenGrunt::GetJumpGravity() const
{
	return sk_xen_grunt_jump_gravity.GetFloat();
}

//-----------------------------------------------------------------------------
// No flinch gestures.
void CNPC_XenGrunt::CheckFlinches()
{
}

//-----------------------------------------------------------------------------
int CNPC_XenGrunt::GetSoundInterests()
{
	return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_BULLET_IMPACT | SOUND_CARCASS | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY;
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::IsHeavyDamage( const CTakeDamageInfo &info )
{
	// About 65 damage with 165 health, taken between two AI thinks
	return m_flAccumulatedDamage > sk_xen_grunt_health.GetFloat() * 0.3955078125f;
}

//-----------------------------------------------------------------------------
int CNPC_XenGrunt::OnTakeDamage( const CTakeDamageInfo &info )
{
	float flCurTime = gpGlobals->curtime;
	// Never true, as the last damage can't be in the future. ClearCondition resets the sum anyway: the base class
	// clears COND_HEAVY_DAMAGE after every AI think, so only damage taken between two thinks (about 0.1 s) adds up.
	if ( m_flTakeDamageAccumulationDuration + flCurTime < m_flLastTakeDamageTime )
	{
		m_flAccumulatedDamage = 0;
	}

	if ( HasCondition( COND_HEAVY_DAMAGE ) )
	{
		m_flAccumulatedDamage = 0;
	}

	float flScale = 1.0f;
	if ( info.GetDamageType() & ( DMG_SHOCK | DMG_SONIC | DMG_ENERGYBEAM ) )
		flScale = 0.703125f;
	m_flLastTakeDamageTime = flCurTime;
	m_flAccumulatedDamage += flScale * info.GetDamage();

	return BaseClass::OnTakeDamage( info );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::ClearCondition( int iCondition )
{
	if ( iCondition == COND_HEAVY_DAMAGE )
	{
		m_flAccumulatedDamage = 0;
	}

	BaseClass::ClearCondition( iCondition );
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::CanStandOn( CBaseEntity *pSurface ) const
{
	if ( dynamic_cast<CBaseCombatCharacter *>( pSurface ) )
		return false;

	return BaseClass::CanStandOn( pSurface );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::Precache()
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( "models/xenians/agrunt.mdl" ) );
	}

	UTIL_PrecacheOther( "grenade_hornet" );

	PrecacheScriptSound( "npc_sounds_alien_grunt.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Die" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.ShoveHit" );
	PrecacheScriptSound( "weapon_hivehand.Single_NPC" );

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();

	CAI_ShotRegulator *pRegulator = GetShotRegulator();

	float flIntervalScale = sk_xen_grunt_hornet_swarm_burst_interval_scale.GetFloat();
	float flShotCountScale = sk_xen_grunt_hornet_swarm_burst_shot_count_scale.GetFloat();
	float flRestIntervalScale = sk_xen_grunt_hornet_swarm_shot_rest_interval_scale.GetFloat();

	float flIntervalMin = sk_xen_grunt_burst_interval_min.GetFloat() * ( m_bIsSwarmingEnabled ? flIntervalScale : 1.0f );
	float flIntervalMax = sk_xen_grunt_burst_interval_max.GetFloat() * ( m_bIsSwarmingEnabled ? flIntervalScale : 1.0f );
	pRegulator->SetBurstInterval( flIntervalMin, flIntervalMax );

	float flShotCountMin = sk_xen_grunt_burst_shot_count_min.GetFloat() * ( m_bIsSwarmingEnabled ? flShotCountScale : 1.0f );
	float flShotCountMax = sk_xen_grunt_burst_shot_count_max.GetFloat() * ( m_bIsSwarmingEnabled ? flShotCountScale : 1.0f );
	pRegulator->SetBurstShotCountRange( flShotCountMin, flShotCountMax );

	float flRestMin = sk_xen_grunt_shot_rest_interval_min.GetFloat() * ( m_bIsSwarmingEnabled ? flRestIntervalScale : 1.0f );
	float flRestMax = sk_xen_grunt_shot_rest_interval_max.GetFloat() * ( m_bIsSwarmingEnabled ? flRestIntervalScale : 1.0f );
	pRegulator->SetRestInterval( flRestMin, flRestMax );
}

//-----------------------------------------------------------------------------
int CNPC_XenGrunt::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( !GetEnemy() )
		return COND_NONE;

	float flMinRange = InnateRange1MinRange();
	float flMaxRange = InnateRange1MaxRange();
	float flConeAngle = sk_xen_grunt_range1_cone_angle.GetFloat();

	if ( flDist < flMinRange )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > flMaxRange )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < flConeAngle )
		return COND_NOT_FACING_ATTACK;

	if ( GetShotRegulator() && GetShotRegulator()->IsInRestInterval() )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const
{
	if ( IsInJumpCooldown() )
		return false;

	const float MAX_JUMP_RISE = sk_xen_grunt_jump_rise_maximum.GetFloat();
	const float MAX_JUMP_DISTANCE = sk_xen_grunt_jump_distance_maximum.GetFloat();
	const float MAX_JUMP_DROP = sk_xen_grunt_jump_drop_maximum.GetFloat();

	return BaseClass::IsJumpLegal( startPos, apex, endPos, MAX_JUMP_RISE, MAX_JUMP_DROP, MAX_JUMP_DISTANCE );
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::ValidHeadTarget( const Vector &lookTargetPos )
{
	Vector vFacing = HeadDirection3D();
	return DotProduct( vFacing, ( lookTargetPos - EyePosition() ).Normalized() ) > 0.5f;
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::StartTouch( CBaseEntity *pOther )
{
	CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pOther );
	if ( pBCC )
	{
		Vector vecMyVel = GetAbsVelocity();
		Vector vecOtherVel = pOther->GetAbsVelocity();
		Vector vecForce = ( pOther->EyePosition() - EyePosition() ).Normalized() * ( vecMyVel.Length() + vecOtherVel.Length() );
		// Running or falling into a character hurts it: 2% of both speeds added up, 50 at most, none below 500 units/s
		float flDamage = Min( vecForce.Length() * 0.02f, 50.0f );
		if ( flDamage > 10.0f )
		{
			CTakeDamageInfo info( this, this, vecForce, EyePosition(), flDamage, DMG_CRUSH );
			pBCC->TakeDamage( info );
		}
	}

	BaseClass::StartTouch( pOther );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
AIMoveResult_t CAI_XenGruntMotor::MoveJumpStop()
{
	GetOuter()->AddJumpCooldown( true );
	return BaseClass::MoveJumpStop();
}

//-----------------------------------------------------------------------------
int CAI_XenGruntMotor::MoveJumpExecute()
{
	GetOuter()->AddJumpCooldown( false );
	return BaseClass::MoveJumpExecute();
}

//-----------------------------------------------------------------------------
void CAI_XenGruntMotor::MoveJumpStart( const Vector &velocity )
{
	if ( GetOuter()->IsInJumpCooldown() )
		return;

	GetOuter()->AddJumpCooldown( false );
	BaseClass::MoveJumpStart( velocity );
}

//-----------------------------------------------------------------------------
#line 891
AI_BEGIN_CUSTOM_NPC( npc_xen_grunt, CNPC_XenGrunt )

	DECLARE_ACTIVITY( ACT_DODGE_LEFT )
	DECLARE_ACTIVITY( ACT_DODGE_RIGHT )

	DECLARE_ANIMEVENT( AE_AGRUNT_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_LOW )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_HIGH )

	DECLARE_TASK( TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_DISABLE )
	DECLARE_TASK( TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_ENABLE )

	DECLARE_CONDITION( COND_XEN_GRUNT_WANT_DODGE_LEFT )
	DECLARE_CONDITION( COND_XEN_GRUNT_WANT_DODGE_RIGHT )
	DECLARE_CONDITION( COND_XEN_GRUNT_HEALTH_MEDIUM )
	DECLARE_CONDITION( COND_XEN_GRUNT_HEALTH_LOW )

AI_END_CUSTOM_NPC()

#line 542
BEGIN_DATADESC( CNPC_XenGrunt )
	DEFINE_FIELD( m_flNextObstacleCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextJumpAvailableTime, FIELD_TIME ),
	DEFINE_FIELD( m_bIsSwarmingEnabled, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flLastTakeDamageTime, FIELD_TIME ),
	DEFINE_FIELD( m_flTakeDamageAccumulationDuration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAccumulatedDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextDodgeAvailableTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextDodgeCheckTime, FIELD_TIME ),
END_DATADESC()

BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_XenGrunt_BehaviorTreeHost )
	DEFINE_BEHAVIORTREEHOST_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCRootBase<CNPC_XenGrunt_BehaviorTreeHost> CNPC_XenGrunt_BehaviorTreeRoot;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_XenGrunt_BehaviorTreeRoot )
	DEFINE_BEHAVIORTREEROOT_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCTaskBase<CNPC_XenGrunt_BehaviorTreeHost> CNPC_XenGrunt_BehaviorTreeTask;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_XenGrunt_BehaviorTreeTask )
	DEFINE_BEHAVIORTREETASK_FIELDS()
END_DATADESC()

// Save files identify the root and task nodes by these factory names.
#ifdef BMS_WIN32_SERVER
INSTALL_BEHAVIORTREEHOST_FACTORIES( CNPC_XenGrunt_BehaviorTree );
#else
static struct CNPC_XenGrunt_BehaviorTreeFactoryInstaller
{
	CNPC_XenGrunt_BehaviorTreeFactoryInstaller()
	{
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_XenGrunt_BehaviorTreeRoot::CBehaviorTreeNodeNPCRootCreate, "CNPC_XenGrunt_BehaviorTreeRoot" );
		BehaviorTreeNodeSafePointerSaveRestoreOperations()->InstallFactory( &CNPC_XenGrunt_BehaviorTreeTask::CBehaviorTreeNodeNPCTaskCreate, "CNPC_XenGrunt_BehaviorTreeTask" );
	}
} s_CNPC_XenGruntBehaviorTreeFactoryInstaller;
#endif

#line 570
LINK_ENTITY_TO_CLASS( npc_xen_grunt, CNPC_XenGrunt );

#line 567
BEGIN_DATADESC( CAI_XenGruntMotor )
END_DATADESC()

#line 572
BEGIN_DATADESC( CAI_XenGruntBase )
END_DATADESC()

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::ShootHornet( bool bSwarm )
{
	Vector vecMuzzle;
	if ( !GetAttachment( "muzzle", vecMuzzle ) )
		return;

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecBodyDir = BodyDirection3D();
	Vector vecHeadDir = HeadDirection3D();

	Vector vecTarget;
	if ( pEnemy )
	{
		Vector vecPredictedPos;
		// Aims at where the enemy will be in 0.625 s, however far away it is
		UTIL_PredictedPosition( this, 0.625f, &vecPredictedPos );

		Vector vecEnemyPredictedPos;
		UTIL_PredictedPosition( pEnemy, 0.625f, &vecEnemyPredictedPos );

		Vector vecOffset;
		VectorSubtract( vecEnemyPredictedPos, pEnemy->GetAbsOrigin(), vecOffset );
		vecTarget = vecOffset + pEnemy->BodyTarget( vecPredictedPos );
	}
	else
	{
		vecTarget = vecMuzzle + vecBodyDir * 65536.0f;
	}

	Vector vecToTarget = ( vecTarget - vecMuzzle ).Normalized();

	// Target more than 45 degrees away from where the head points: shoot straight ahead instead
	Vector vecShootDir = ( DotProduct( vecToTarget, vecHeadDir ) > 0.70710677f ) ? vecToTarget : vecBodyDir;

	QAngle angShoot;
	VectorAngles( vecShootDir, angShoot );

	Vector vecRight, vecUp;
	AngleVectors( angShoot, NULL, &vecRight, &vecUp );

	Vector vecAngVelocity = RandomVector( -360.0f, 360.0f );

	static ConVarRef sk_detenator_hornet_intial_speed( "sk_detenator_hornet_intial_speed" );
	Vector vecVelocity = vecShootDir * sk_detenator_hornet_intial_speed.GetFloat();

	const float flRadius = bSwarm ? sk_xen_grunt_hornet_swarm_projectiles_offset_radius.GetFloat() : 0.0f;
	const float flAmount = bSwarm ? sk_xen_grunt_hornet_swarm_projectiles_amount.GetFloat() : 1.0f;
	const float flRadiusScale = bSwarm ? sk_xen_grunt_hornet_swarm_radius_scale.GetFloat() : 1.0f;

	for ( float flAngle = 0.0f, flStep = ( 2.0f * M_PI_F ) / flAmount; flAngle < 2.0f * M_PI_F; flAngle += flStep )
	{
		Vector vecSpawn = vecMuzzle;
		vecSpawn += vecRight * cosf( flAngle + 1.5f * M_PI_F ) * flRadius;
		vecSpawn += vecUp * sinf( flAngle + 1.5f * M_PI_F ) * flRadius;

		CBlackMesaBaseDetonator *pHornet = CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecSpawn, angShoot, vecVelocity, vecAngVelocity, this );
		if ( !pHornet )
			continue;

		variant_t startAngleVariant;
		startAngleVariant.SetFloat( bSwarm ? flAngle : RandomFloat( -M_PI_F, M_PI_F ) );

		variant_t noiseFactorVariant;
		noiseFactorVariant.SetFloat( RandomFloat( bSwarm ? 0.125f : 0.0f, bSwarm ? 0.875f : 0.4375f ) );

		variant_t radiusScaleVariant;
		radiusScaleVariant.SetFloat( flRadiusScale );

		// No homing. The hornets spiral around a straight line, single shots as well (grenade_hornet.cpp).
		pHornet->AcceptInput( "DisableSeeking", this, this, variant_t(), 0 );
		pHornet->AcceptInput( "SetSwarmingWithStartingAngle", this, this, startAngleVariant, 0 );
		pHornet->AcceptInput( "SetSwarmingWithNoiseFactor", this, this, noiseFactorVariant, 0 );
		pHornet->AcceptInput( "SetSwarmingWithRadiusScale", this, this, radiusScaleVariant, 0 );
	}
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::MeleeAttack( bool bRight )
{
	Vector vecClaw;
	if ( !GetAttachment( bRight ? "rightclaw" : "leftclaw", vecClaw ) )
		return;

	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetLocalAngles(), &vecForward, &vecRight, &vecUp );

	float flForce = sk_xen_grunt_melee_force.GetFloat();
	Vector vecForce = ( vecRight * ( bRight ? 96.0f : -96.0f ) + vecForward * 480.0f + vecUp * 32.0f ).Normalized() * flForce;

	QAngle angViewPunch = UTIL_QAngleFromConVar( bRight ? sk_xen_grunt_melee_viewpunch_low : sk_xen_grunt_melee_viewpunch_high );

	Vector vecMins = NAI_Hull::Mins( GetHullType() );
	Vector vecMaxs = NAI_Hull::Maxs( GetHullType() );

	trace_t tr;
	UTIL_TraceHull( EyePosition(), vecClaw + vecForward * sk_xen_grunt_melee_trace_distance.GetFloat(), vecMins, vecMaxs, MASK_SHOT_HULL, this, COLLISION_GROUP_NONE, &tr );

	CBaseEntity *pHit = tr.m_pEnt;
	if ( !pHit || pHit->m_takedamage != DAMAGE_YES )
		return;

	float flDamage = sk_xen_grunt_melee_damage.GetFloat();
	CTakeDamageInfo info( this, this, vecForce, vecClaw, flDamage, DMG_CLUB );

	if ( UTIL_ShouldShowBlood( pHit->BloodColor() ) )
	{
		SpawnBlood( vecClaw, vecForce, pHit->BloodColor(), flDamage );
	}

	pHit->SetAbsOrigin( pHit->GetAbsOrigin() + Vector( 0, 0, 2 ) );
	pHit->RemoveFlag( FL_ONGROUND );
	pHit->SetGroundEntity( NULL );
	pHit->TakeDamage( info );

	CBasePlayer *pPlayer = ToBasePlayer( pHit );
	if ( pPlayer )
	{
		pPlayer->ViewPunch( angViewPunch );
		pPlayer->VelocityPunch( vecForce );
		UTIL_ScreenShake( pHit->GetAbsOrigin(), 100.0f, 1.5f, 1.0f, 2.0f, SHAKE_START );
	}
	else if ( pHit->GetMoveType() == MOVETYPE_VPHYSICS && pHit->VPhysicsGetObject() )
	{
		if ( !BreakOrDropPlayerHeldItem( this, pHit, NULL, pHit->GetHealth() ) )
		{
			CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pHit );
			if ( pProp )
			{
				pProp->Break( this, CTakeDamageInfo( this, this, pProp->GetHealth(), DMG_CLUB ) );
			}
		}
	}

	if ( pHit->IsPlayer() )
	{
		EmitSound( "Player.FallGib" );
	}

	if ( pHit->IsWorld() )
	{
		EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
	}
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::LocalNavigatorCheckForObstacles( float flInterval )
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime > m_flNextObstacleCheckTime )
	{
		m_flNextObstacleCheckTime = flCurTime + RandomFloat( 0.125f, 0.5f );

		if ( GetSquad() )
		{
			AISquadIter_t iter;
			for ( CAI_BaseNPC *pMember = GetSquad()->GetFirstMember( &iter ); pMember; pMember = GetSquad()->GetNextMember( &iter ) )
			{
				if ( !pMember || !pMember->IsAlive() || pMember == this )
					continue;

				float flRadius = pMember->CollisionProp()->BoundingRadius() * 1.125f;
				Vector vecPos = pMember->GetAbsOrigin() + pMember->GetAbsVelocity() * flInterval;
				GetLocalNavigator()->AddObstacle( vecPos, flRadius, AIMST_AVOID_NPC );
			}
		}

		CBaseEntity *pEntity;
		for ( CEntitySphereQuery sphere( GetAbsOrigin(), 256.0f, FL_CLIENT | FL_FAKECLIENT | FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			CBaseCombatCharacter *pBCC = dynamic_cast<CBaseCombatCharacter *>( pEntity );
			if ( !pBCC || pBCC == this || pBCC->IsMarkedForDeletion() || IRelationType( pBCC ) == D_HT )
				continue;

			float flRadius = pBCC->CollisionProp()->BoundingRadius() * 1.125f;
			Vector vecPos = pBCC->GetAbsOrigin() + pBCC->GetAbsVelocity() * flInterval;
			GetLocalNavigator()->AddObstacle( vecPos, flRadius, AIMST_AVOID_DANGER );
		}
	}
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( pEnemy && pEnemy->FVisible( this ) )
	{
		Vector vecEnemyLKP = GetEnemyLKP();
		Vector vecMoveDir = move.dir;
		Vector vecToEnemy = ( vecEnemyLKP - EyePosition() ).Normalized();

		float flDot = DotProduct( vecMoveDir, vecToEnemy );
		float flMinDot = -0.38268343f;
		if ( flDot > flMinDot )
		{
			AddFacingTarget( pEnemy, pEnemy->WorldSpaceCenter(), 1.0f, ( flDot - flMinDot ) * 0.25f );
		}
	}

	LocalNavigatorCheckForObstacles( flInterval );
	return BaseClass::OverrideMoveFacing( move, flInterval );
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::OverrideMove( float flInterval )
{
	LocalNavigatorCheckForObstacles( flInterval );
	return BaseClass::OverrideMove( flInterval );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::GatherAvoidanceConditions( const Vector &vecThreatDir )
{
	float flCurTime = gpGlobals->curtime;
	if ( m_flNextDodgeAvailableTime > flCurTime )
		return;

	// The conditions are only cleared here, on the next check that finds the enemy aiming at the grunt
	m_flNextDodgeAvailableTime = flCurTime + sk_xen_grunt_dodge_span_abosolute_minimum.GetFloat();

	ClearCondition( COND_XEN_GRUNT_WANT_DODGE_LEFT );
	ClearCondition( COND_XEN_GRUNT_WANT_DODGE_RIGHT );

	float flLedgeDist = sk_xen_grunt_dodge_ledge_distance_check.GetFloat();

	Vector vecForward, vecRight, vecUp;
	AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );

	Vector vecThreatFlat = Vector( vecThreatDir.x, vecThreatDir.y, 0 ).Normalized();
	Vector vecForwardFlat = Vector( vecForward.x, vecForward.y, 0 ).Normalized();

	// Aimed at from the side: a sidestep would not help
	if ( abs( DotProduct( vecThreatFlat, vecForwardFlat ) ) < 0.5f )
		return;

	CAI_MoveProbe *pMoveProbe = GetMoveProbe();

	// Needs 160 units of free ground on that side, so it doesn't dodge off a ledge
	if ( pMoveProbe->TestGroundMove( GetAbsOrigin(), GetAbsOrigin() - vecRight * flLedgeDist + vecUp * 16.0f, MASK_NPCWORLDSTATIC, 100.0f, AITGM_IGNORE_INITIAL_STAND_POS, NULL ) )
	{
		SetCondition( COND_XEN_GRUNT_WANT_DODGE_LEFT );
	}

	if ( pMoveProbe->TestGroundMove( GetAbsOrigin(), GetAbsOrigin() + vecRight * flLedgeDist + vecUp * 16.0f, MASK_NPCWORLDSTATIC, 100.0f, AITGM_IGNORE_INITIAL_STAND_POS, NULL ) )
	{
		SetCondition( COND_XEN_GRUNT_WANT_DODGE_RIGHT );
	}

	if ( HasCondition( COND_XEN_GRUNT_WANT_DODGE_LEFT ) && HasCondition( COND_XEN_GRUNT_WANT_DODGE_RIGHT ) )
	{
		ClearCondition( RandomFloat( 0.0f, 1.0f ) < 0.5f ? COND_XEN_GRUNT_WANT_DODGE_LEFT : COND_XEN_GRUNT_WANT_DODGE_RIGHT );
	}
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::UpdateEnemyGunDirectionAvoidance()
{
	float flCurTime = gpGlobals->curtime;
	if ( flCurTime < m_flNextDodgeCheckTime )
		return;

	float flMinSpan = sk_xen_grunt_dodge_span_randomization_minimum.GetFloat();
	float flMaxSpan = sk_xen_grunt_dodge_span_randomization_maximum.GetFloat();
	m_flNextDodgeCheckTime = flCurTime + RandomFloat( flMinSpan, flMaxSpan );

	float flChance = sk_xen_grunt_dodge_chance.GetFloat();
	if ( RandomFloat( 0.0f, 1.0f ) > flChance )
		return;

	CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
	if ( !pEnemy )
		// Without an enemy it dodges the player's aim
		pEnemy = UTIL_GetLocalPlayer();

	if ( !pEnemy )
		return;

	Vector vecToMe = ( EyePosition() - pEnemy->EyePosition() ).Normalized();

	Vector vecAim;
	AngleVectors( pEnemy->EyeAngles(), &vecAim, NULL, NULL );

	// Aim within 15 degrees of its eyes. It reacts to aiming, not to shots.
	if ( DotProduct( vecAim, vecToMe ) >= 0.9659258f && pEnemy->FVisible( this ) )
	{
		GatherAvoidanceConditions( vecAim );
	}
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::AddJumpCooldown( bool bForce )
{
	float flCurTime = gpGlobals->curtime;
	if ( bForce || flCurTime > m_flNextJumpAvailableTime )
	{
		float flMinCooldown = sk_xen_grunt_jump_cooldown_minimum.GetFloat();
		float flMaxCooldown = sk_xen_grunt_jump_cooldown_maximum.GetFloat();
		m_flNextJumpAvailableTime = flCurTime + RandomFloat( flMinCooldown, flMaxCooldown );
	}
}

//-----------------------------------------------------------------------------
bool CNPC_XenGrunt::IsInJumpCooldown() const
{
	return m_flNextJumpAvailableTime > gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
CAI_XenGruntMotor::CAI_XenGruntMotor( CNPC_XenGrunt *pOuter )
 :	BaseClass( pOuter )
{
}

//-----------------------------------------------------------------------------
CAI_Motor *CNPC_XenGrunt::CreateMotor()
{
	return new CAI_XenGruntMotor( this );
}

//-----------------------------------------------------------------------------
#line 909

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_DISABLE:
#ifdef _MSC_VER
		if ( m_bIsSwarmingEnabled )
		{
			m_bIsSwarmingEnabled = false;
			OnUpdateShotRegulator();
			GetShotRegulator()->Reset( true );
		}
		TaskComplete();
		break;

	case TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_ENABLE:
		if ( !m_bIsSwarmingEnabled )
		{
			m_bIsSwarmingEnabled = true;
			OnUpdateShotRegulator();
			GetShotRegulator()->Reset( true );
		}
		TaskComplete();
		break;
#else
		if ( !m_bIsSwarmingEnabled )
		{
			TaskComplete();
			return;
		}
		m_bIsSwarmingEnabled = false;
		OnUpdateShotRegulator();
		GetShotRegulator()->Reset( true );
		TaskComplete();
		break;

	case TASK_XEN_GRUNT_RANGE_ATTACK1_SWARM_ENABLE:
		if ( m_bIsSwarmingEnabled )
		{
			TaskComplete();
			return;
		}
		m_bIsSwarmingEnabled = true;
		OnUpdateShotRegulator();
		GetShotRegulator()->Reset( true );
		TaskComplete();
		break;
#endif

	case TASK_ANNOUNCE_ATTACK:
		CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), 256, 2.5f, this );
		EmitSound( "npc_sounds_alien_grunt.Alert" );
		TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::Spawn()
{
	Precache();
	SetModel( STRING( GetModelName() ) );

	BaseClass::Spawn();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );

	SetHullType( HULL_AGRUNT );
	SetHullSizeNormal();

	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );
	SetDefaultEyeOffset();
	m_flFieldOfView = -0.7f;
	SetBloodColor( BLOOD_COLOR_YELLOW );

	m_iMaxHealth = sk_xen_grunt_health.GetInt();
	m_iHealth = GetMaxHealth();
	m_flNextAttack = 0;
	AddSpawnFlags( SF_NPC_LONG_RANGE );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND );
	CapabilitiesAdd( bits_CAP_USE | bits_CAP_DOORS_GROUP );
	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_USE_SHOT_REGULATOR | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK2 );
	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE );

	m_HackedGunPos = Vector( 0, 0, 48 );

	OnUpdateShotRegulator();
	GetShotRegulator()->Reset( true );

	NPCInit();

	SetDistLook( 4096.0f );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();
	if ( nEvent == AE_AGRUNT_RANGE_ATTACK1 )
	{
		EmitSound( "weapon_hivehand.Single_NPC" );
		ShootHornet( m_bIsSwarmingEnabled );
		return;
	}

	if ( nEvent == AE_AGRUNT_MELEE_ATTACK_LOW )
	{
		MeleeAttack( true );
		return;
	}

	if ( nEvent == AE_AGRUNT_MELEE_ATTACK_HIGH )
	{
		MeleeAttack( false );
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
void CNPC_XenGrunt::GatherConditions()
{
	float flMaxHealth = GetMaxHealth();
	float flHealth = m_iHealth;

	ClearCondition( COND_XEN_GRUNT_HEALTH_MEDIUM );
	ClearCondition( COND_XEN_GRUNT_HEALTH_LOW );

	if ( flHealth < flMaxHealth * 0.3515625f )
	{
		SetCondition( COND_XEN_GRUNT_HEALTH_LOW );
	}
	else if ( flHealth < flMaxHealth * 0.6591797f )
	{
		SetCondition( COND_XEN_GRUNT_HEALTH_MEDIUM );
	}

	UpdateEnemyGunDirectionAvoidance();

	BaseClass::GatherConditions();
}

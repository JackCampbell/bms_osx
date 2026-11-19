//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "props.h"
#include "ai_blended_movement.h"
#include "ai_baseactor.h"
#include "ai_behaviortreehost.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_hecu_marine_health( "sk_hecu_marine_health", "60.0", 0 );
ConVar sk_hecu_marine_jump_rise_maximum( "sk_hecu_marine_jump_rise_maximum", "56.0", 0 );
ConVar sk_hecu_marine_jump_distance_maximum( "sk_hecu_marine_jump_distance_maximum", "160.0", 0 );
ConVar sk_hecu_marine_jump_drop_maximum( "sk_hecu_marine_jump_drop_maximum", "176.0", 0 );
ConVar sk_hecu_marine_jump_horizontal_speed_maximum( "sk_hecu_marine_jump_horizontal_speed_maximum", "192.0", 0 );
ConVar sk_hecu_marine_jump_gravity( "sk_hecu_marine_jump_gravity", "1.0", 0 );
ConVar sk_hecu_marine_jump_cooldown_minimum( "sk_hecu_marine_jump_cooldown_minimum", "3.5", 0 );
ConVar sk_hecu_marine_jump_cooldown_maximum( "sk_hecu_marine_jump_cooldown_maximum", "7.0", 0 );
ConVar sk_hecu_marine_melee1_distance_minimum( "sk_hecu_marine_melee1_distance_minimum", "0.0", 0 );
ConVar sk_hecu_marine_melee1_distance_maximum( "sk_hecu_marine_melee1_distance_maximum", "64.0", 0 );
ConVar sk_hecu_marine_melee1_cone_angle( "sk_hecu_marine_melee1_cone_angle", "0.86602540378443864676372317075294", 0 );
ConVar sk_hecu_marine_melee2_distance_minimum( "sk_hecu_marine_melee2_distance_minimum", "64.0", 0 );
ConVar sk_hecu_marine_melee2_distance_maximum( "sk_hecu_marine_melee2_distance_maximum", "192.0", 0 );
ConVar sk_hecu_marine_melee2_cone_angle( "sk_hecu_marine_melee2_cone_angle", "0.7933533402912351645797769615013", 0 );
ConVar sk_hecu_marine_melee_delta_z_maximum( "sk_hecu_marine_melee_delta_z_maximum", "64.0", 0 );
ConVar sk_hecu_marine_melee_damage( "sk_hecu_marine_melee_damage", "25.0", 0 );
ConVar sk_hecu_marine_melee_trace_distance( "sk_hecu_marine_melee_trace_distance", "32.0", 0 );
ConVar sk_hecu_marine_melee_force( "sk_hecu_marine_melee_force", "512.0", 0 );
ConVar sk_hecu_marine_melee_viewpunch_low( "sk_hecu_marine_melee_viewpunch_low", "0.0 0.0 0.0", 0 );
ConVar sk_hecu_marine_melee_viewpunch_high( "sk_hecu_marine_melee_viewpunch_high", "0.0 0.0 0.0", 0 );
ConVar sk_hecu_marine_dodge_chance( "sk_hecu_marine_dodge_chance", "1.0", 0 );
ConVar sk_hecu_marine_dodge_span_abosolute_minimum( "sk_hecu_marine_dodge_span_abosolute_minimum", "0.5625", 0 );
ConVar sk_hecu_marine_dodge_span_randomization_minimum( "sk_hecu_marine_dodge_span_randomization_minimum", "1.75", 0 );
ConVar sk_hecu_marine_dodge_span_randomization_maximum( "sk_hecu_marine_dodge_span_randomization_maximum", "5.25", 0 );
ConVar sk_hecu_marine_dodge_ledge_distance_check( "sk_hecu_marine_dodge_ledge_distance_check", "160.0", 0 );

class CAI_HazardousEnvironmentCombatUnitMotor : public CAI_BlendedMotor
{
public:
	DECLARE_CLASS( CAI_HazardousEnvironmentCombatUnitMotor, CAI_BlendedMotor );
	DECLARE_DATADESC();

	virtual void MoveJumpStart( Vector const& a0 );
	virtual int MoveJumpExecute();
	virtual AIMoveResult_t MoveJumpStop();

private:
};

class CAI_HazardousEnvironmentCombatUnitBase : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CAI_HazardousEnvironmentCombatUnitBase, CAI_BaseActor );
	DECLARE_DATADESC();


private:
};

enum
{
	TASK_HECU_MARINE_SET_STANDING = CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase>::NEXT_TASK,	// 172
};

enum
{
	COND_HECU_MARINE_HEALTH_MEDIUM = LAST_SHARED_CONDITION,	// 72
	COND_HECU_MARINE_HEALTH_LOW,	// 73
};

class CNPC_HazardousEnvironmentCombatUnit : public CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase>
{
public:
	DECLARE_CLASS( CNPC_HazardousEnvironmentCombatUnit, CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual bool CanStandOn( CBaseEntity* a0 ) const;
	virtual void StartTouch( CBaseEntity* a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual Disposition_t IRelationType( CBaseEntity* a0 );
	virtual CAI_Motor * CreateMotor();
	virtual void GatherConditions();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void CheckFlinches();
	virtual void ClearCondition( int a0 );
	virtual int GetSoundInterests();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual float MaxYawSpeed();
	virtual bool IsJumpLegal( Vector const& a0, Vector const& a1, Vector const& a2 ) const;
	virtual float GetMaxJumpSpeed() const;
	virtual float GetJumpGravity() const;
	virtual bool OverrideMove( float a0 );
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual bool ValidEyeTarget( Vector const& a0 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual bool IsHeavyDamage( CTakeDamageInfo const& a0 );
	virtual bool ValidHeadTarget( Vector const& a0 );

private:
	void LocalNavigatorCheckForObstacles( float flInterval );
	void GatherAvoidanceConditions( const Vector &vecPos );
	bool IsInJumpCooldown() const;

	DEFINE_CUSTOM_AI;	// m_ScheduleLoader at 0x10a4

private:
	bool	m_bIsSwarmingEnabled;	// 0x10a5
	char	m_pad_10a6[2];
	float	m_flNextObstacleCheckTime;	// 0x10a8
	float	m_flNextJumpAvailableTime;	// 0x10ac
	float	m_flLastTakeDamageTime;	// 0x10b0
	float	m_flTakeDamageAccumulationDuration;	// 0x10b4
	float	m_flAccumulatedDamage;	// 0x10b8
	float	m_flNextDodgeAvailableTime;	// 0x10bc
	float	m_flNextDodgeCheckTime;	// 0x10c0
	// sizeof 4292 (0x10c4)
};

void CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpStart( Vector const& a0 )
{
	BaseClass::MoveJumpStart( a0 );
}

int CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpExecute()
{
	return BaseClass::MoveJumpExecute();
}

AIMoveResult_t CAI_HazardousEnvironmentCombatUnitMotor::MoveJumpStop()
{
	return BaseClass::MoveJumpStop();
}

void CNPC_HazardousEnvironmentCombatUnit::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_HazardousEnvironmentCombatUnit::Precache()
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( "models/humans/marine.mdl" ) );
	}

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

Class_T CNPC_HazardousEnvironmentCombatUnit::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

int CNPC_HazardousEnvironmentCombatUnit::OnTakeDamage( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage( a0 );
}

bool CNPC_HazardousEnvironmentCombatUnit::CanStandOn( CBaseEntity *pSurface ) const
{
	if ( pSurface && dynamic_cast<CBaseCombatCharacter *>( pSurface ) )
		return false;

	return BaseClass::CanStandOn( pSurface );
}

void CNPC_HazardousEnvironmentCombatUnit::StartTouch( CBaseEntity* a0 )
{
	BaseClass::StartTouch( a0 );
}

void CNPC_HazardousEnvironmentCombatUnit::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Activity CNPC_HazardousEnvironmentCombatUnit::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( eNewActivity == ACT_IDLE )
		eNewActivity = ACT_IDLE_ANGRY;

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

Disposition_t CNPC_HazardousEnvironmentCombatUnit::IRelationType( CBaseEntity *pTarget )
{
	const char *pszClassname = pTarget->GetClassname();
	if ( pszClassname && ( strstr( pszClassname, "player" ) || strstr( pszClassname, "npc_human_" ) ) )
		return D_HT;

	return BaseClass::IRelationType( pTarget );
}

CAI_Motor * CNPC_HazardousEnvironmentCombatUnit::CreateMotor()
{
	return BaseClass::CreateMotor();
}

void CNPC_HazardousEnvironmentCombatUnit::GatherConditions()
{
	BaseClass::GatherConditions();
}

void CNPC_HazardousEnvironmentCombatUnit::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_HazardousEnvironmentCombatUnit::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CNPC_HazardousEnvironmentCombatUnit::CheckFlinches()
{
}

void CNPC_HazardousEnvironmentCombatUnit::ClearCondition( int iCondition )
{
	if ( iCondition == COND_HEAVY_DAMAGE )
	{
		m_flAccumulatedDamage = 0;
	}

	BaseClass::ClearCondition( iCondition );
}

int CNPC_HazardousEnvironmentCombatUnit::GetSoundInterests()
{
	return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_BULLET_IMPACT | SOUND_CARCASS | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY;
}

void CNPC_HazardousEnvironmentCombatUnit::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_HazardousEnvironmentCombatUnit::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_HazardousEnvironmentCombatUnit::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_HazardousEnvironmentCombatUnit::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

bool CNPC_HazardousEnvironmentCombatUnit::MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 )
{
	return BaseClass::MovementCost( a0, a1, a2, a3, a4, a5 );
}

float CNPC_HazardousEnvironmentCombatUnit::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

bool CNPC_HazardousEnvironmentCombatUnit::IsJumpLegal( Vector const& a0, Vector const& a1, Vector const& a2 ) const
{
	return BaseClass::IsJumpLegal( a0, a1, a2 );
}

float CNPC_HazardousEnvironmentCombatUnit::GetMaxJumpSpeed() const
{
	return sk_hecu_marine_jump_horizontal_speed_maximum.GetFloat();
}

float CNPC_HazardousEnvironmentCombatUnit::GetJumpGravity() const
{
	return sk_hecu_marine_jump_gravity.GetFloat();
}

bool CNPC_HazardousEnvironmentCombatUnit::OverrideMove( float flInterval )
{
	LocalNavigatorCheckForObstacles( flInterval );
	return BaseClass::OverrideMove( flInterval );
}

void CNPC_HazardousEnvironmentCombatUnit::LocalNavigatorCheckForObstacles( float flInterval )
{
}

void CNPC_HazardousEnvironmentCombatUnit::GatherAvoidanceConditions( const Vector &vecPos )
{
}

bool CNPC_HazardousEnvironmentCombatUnit::IsInJumpCooldown() const
{
	return m_flNextJumpAvailableTime > gpGlobals->curtime;
}

bool CNPC_HazardousEnvironmentCombatUnit::OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 )
{
	return BaseClass::OverrideMoveFacing( a0, a1 );
}

bool CNPC_HazardousEnvironmentCombatUnit::ValidEyeTarget( const Vector &lookTargetPos )
{
	return ValidHeadTarget( lookTargetPos );
}

int CNPC_HazardousEnvironmentCombatUnit::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_HazardousEnvironmentCombatUnit::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

bool CNPC_HazardousEnvironmentCombatUnit::IsHeavyDamage( const CTakeDamageInfo &info )
{
	return m_flAccumulatedDamage > sk_hecu_marine_health.GetFloat() * 0.3955078125f;
}

bool CNPC_HazardousEnvironmentCombatUnit::ValidHeadTarget( Vector const& a0 )
{
	return BaseClass::ValidHeadTarget( a0 );
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_HazardousEnvironmentCombatUnit )	// base CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost
	DEFINE_FIELD( m_flNextObstacleCheckTime, FIELD_TIME ),	// +0x10a8
	DEFINE_FIELD( m_flNextJumpAvailableTime, FIELD_TIME ),	// +0x10ac
	DEFINE_FIELD( m_bIsSwarmingEnabled, FIELD_BOOLEAN ),	// +0x10a5
	DEFINE_FIELD( m_flLastTakeDamageTime, FIELD_TIME ),	// +0x10b0
	DEFINE_FIELD( m_flTakeDamageAccumulationDuration, FIELD_FLOAT ),	// +0x10b4
	DEFINE_FIELD( m_flAccumulatedDamage, FIELD_FLOAT ),	// +0x10b8
	DEFINE_FIELD( m_flNextDodgeAvailableTime, FIELD_TIME ),	// +0x10bc
	DEFINE_FIELD( m_flNextDodgeCheckTime, FIELD_TIME ),	// +0x10c0
END_DATADESC()

typedef CAI_BehaviorTreeHost<CAI_HazardousEnvironmentCombatUnitBase> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost )	// base CAI_HazardousEnvironmentCombatUnitBase
	DEFINE_BEHAVIORTREEHOST_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCRootBase<CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeRoot )	// base CBehaviorTreeNodeDecoratorBase
	DEFINE_BEHAVIORTREEROOT_FIELDS()
END_DATADESC()

typedef CBehaviorTreeNodeNPCTaskBase<CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeHost> CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask;
BEGIN_BEHAVIORTREEHOST_DATADESC( CNPC_HazardousEnvironmentCombatUnit_BehaviorTreeTask )	// base CBehaviorTreeNodeBase
	DEFINE_BEHAVIORTREETASK_FIELDS()
END_DATADESC()

BEGIN_DATADESC( CAI_HazardousEnvironmentCombatUnitMotor )	// base CAI_BlendedMotor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_hecu_marine, CNPC_HazardousEnvironmentCombatUnit );	// sizeof 4292

COMPILE_TIME_ASSERT( sizeof( CNPC_HazardousEnvironmentCombatUnit ) == 0x10c4 );

AI_BEGIN_CUSTOM_NPC( npc_hecu_marine, CNPC_HazardousEnvironmentCombatUnit )

	DECLARE_TASK( TASK_HECU_MARINE_SET_STANDING )

	DECLARE_CONDITION( COND_HECU_MARINE_HEALTH_MEDIUM )
	DECLARE_CONDITION( COND_HECU_MARINE_HEALTH_LOW )

AI_END_CUSTOM_NPC()

BEGIN_DATADESC( CAI_HazardousEnvironmentCombatUnitBase )	// base CAI_BaseActor
END_DATADESC()


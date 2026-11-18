//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_force_leap.h"
#include "ai_squadslot.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


ConVar sk_alien_grunt_health( "sk_alien_grunt_health", "0", 0 );
ConVar sk_alien_grunt_hornet_min_range( "sk_alien_grunt_hornet_min_range", "0", 0 );
ConVar sk_alien_grunt_hornet_max_range( "sk_alien_grunt_hornet_max_range", "0", 0 );
ConVar sk_alien_grunt_melee_range( "sk_alien_grunt_melee_range", "0", 0 );
ConVar sk_alien_grunt_melee_jump_range( "sk_alien_grunt_melee_jump_range", "0", 0 );
ConVar sk_alien_grunt_melee_dmg( "sk_alien_grunt_melee_dmg", "0", 0 );
ConVar sk_alien_grunt_melee_viewpunch( "sk_alien_grunt_melee_viewpunch", "0", 0 );
ConVar sk_alien_grunt_melee_viewpunch_lowattack( "sk_alien_grunt_melee_viewpunch_lowattack", "0", 0 );
ConVar sk_alien_grunt_front_dmg_scale( "sk_alien_grunt_front_dmg_scale", "0", 0 );
ConVar sk_alien_grunt_turn_speed( "sk_alien_grunt_turn_speed", "50", 0 );
ConVar sk_alien_grunt_rage_threshold( "sk_alien_grunt_rage_threshold", "0", 0 );
ConVar sk_alien_grunt_rage_reset_delay( "sk_alien_grunt_rage_reset_delay", "0", 0 );
ConVar sk_alien_grunt_burst_interval_min( "sk_alien_grunt_burst_interval_min", "0.0625", 0 );
ConVar sk_alien_grunt_burst_interval_max( "sk_alien_grunt_burst_interval_max", "0.25", 0 );
ConVar sk_alien_grunt_burst_shot_count_min( "sk_alien_grunt_burst_shot_count_min", "8", 0 );
ConVar sk_alien_grunt_burst_shot_count_max( "sk_alien_grunt_burst_shot_count_max", "12", 0 );
ConVar sk_alien_grunt_shot_rest_interval_min( "sk_alien_grunt_shot_rest_interval_min", "0.25", 0 );
ConVar sk_alien_grunt_shot_rest_interval_max( "sk_alien_grunt_shot_rest_interval_max", "0.75", 0 );

static int AE_AGRUNT_RANGE_ATTACK1;
static int AE_AGRUNT_MELEE_ATTACK_HIGH;
static int AE_AGRUNT_MELEE_ATTACK_LOW;

enum
{
	SCHED_AGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,	// 88
	SCHED_AGRUNT_PATROL,	// 89
	SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,	// 90
};

class CNPC_AlienGrunt : public CAI_BaseActor
{
public:
	static const char *AGRUNT_ARMORED_MDL;

	DECLARE_CLASS( CNPC_AlienGrunt, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
	virtual void OnUpdateShotRegulator();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();

	enum
	{
		SQUAD_SLOT_CHARGE = LAST_SHARED_SQUADSLOT,
	};

	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void ThrowSnark();
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	DEFINE_CUSTOM_AI;

private:
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1064
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10dc
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x1110
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11dc
	CountdownTimer	m_Timer1200;	// 0x1200
	CountdownTimer	m_Timer120c;	// 0x120c
	CountdownTimer	m_Timer1218;	// 0x1218
	// sizeof 4644 (0x1224)
};

const char *CNPC_AlienGrunt::AGRUNT_ARMORED_MDL = "models/xenians/agrunt.mdl";

void CNPC_AlienGrunt::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienGrunt::Precache()
{
	PrecacheModel( AGRUNT_ARMORED_MDL );
	SetModelName( MAKE_STRING( AGRUNT_ARMORED_MDL ) );

	UTIL_PrecacheOther( "grenade_hornet" );
	UTIL_PrecacheOther( "npc_snark" );

	PrecacheScriptSound( "npc_sounds_alien_grunt.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Die" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeAttack" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.ShoveHit" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Jump" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Land" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeHigh" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeLow" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Step" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.AnnounceAttack" );
	PrecacheScriptSound( "weapon_hivehand.Single_NPC" );

	PrecacheParticleSystem( "agrunt_spineglow" );

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

Class_T CNPC_AlienGrunt::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

void CNPC_AlienGrunt::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGrunt::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

int CNPC_AlienGrunt::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt::StartTask( Task_t const* a0 )
{
	if ( IsCurSchedule( SCHED_MOVE_AWAY_FROM_ENEMY ) && a0->iTask == TASK_MOVE_AWAY_PATH )
	{
		Task_t task = { TASK_MOVE_AWAY_PATH, 128.0f };
		BaseClass::StartTask( &task );
	}
	else
	{
		BaseClass::StartTask( a0 );
	}
}

void CNPC_AlienGrunt::RunTask( Task_t const* a0 )
{
	if ( a0->iTask == TASK_MELEE_ATTACK2 )
	{
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
	}

	BaseClass::RunTask( a0 );
}

bool CNPC_AlienGrunt::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGrunt::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGrunt::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGrunt::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGrunt::MaxYawSpeed()
{
	return sk_alien_grunt_turn_speed.GetFloat();
}

bool CNPC_AlienGrunt::OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 )
{
	return BaseClass::OverrideMoveFacing( a0, a1 );
}

void CNPC_AlienGrunt::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();
}

int CNPC_AlienGrunt::RangeAttack1Conditions( float a0, float a1 )
{
	if ( !GetEnemy() )
		return COND_NONE;

	if ( a1 < InnateRange1MinRange() )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( a1 > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < 0.8660254f )
		return COND_NOT_FACING_ATTACK;

	if ( GetShotRegulator()->IsInRestInterval() )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienGrunt::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

float CNPC_AlienGrunt::InnateRange1MinRange()
{
	return sk_alien_grunt_hornet_min_range.GetFloat();
}

float CNPC_AlienGrunt::InnateRange1MaxRange()
{
	return sk_alien_grunt_hornet_max_range.GetFloat();
}

const char* CNPC_AlienGrunt::GetSquadSlotDebugName( int a0 )
{
	if ( a0 == SQUAD_SLOT_CHARGE )
		return "SQUAD_SLOT_CHARGE";

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt, CNPC_AlienGrunt )

	DECLARE_ANIMEVENT( AE_AGRUNT_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_LOW )

	DECLARE_SQUADSLOT( SQUAD_SLOT_CHARGE )

	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_ADVANCE,

		"	Tasks"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE_ANGRY"
		"		TASK_FACE_ENEMY						0"
		"		TASK_GET_PATH_TO_ENEMY			    0"
		"		TASK_RUN_PATH						0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT						    3"
		"		TASK_SET_SCHEDULE				    SCHEDULE:SCHED_AGRUNT_PATROL"
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_ENEMY_DEAD       COND_ENEMY_UNREACHABLE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_PATROL,

		"	Tasks"
		"		TASK_WANDER						900540"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT						3"
		"		TASK_WAIT_RANDOM				3"
		"		TASK_SET_SCHEDULE				SCHEDULE:SCHED_AGRUNT_PATROL"
		"	Interrupts"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_HEAR_DANGER       COND_HEAR_PLAYER"
		"		COND_HEAR_MOVE_AWAY"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
	)


	DEFINE_SCHEDULE
	(
		SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,

		"	Tasks "
		"		TASK_SET_TOLERANCE_DISTANCE		48"
		"		TASK_GET_PATH_TO_ENEMY_LKP_LOS	0"
		"		TASK_RUN_PATH					0"
		"		TASK_SET_SCHEDULE				SCHEDULE:SCHED_AGRUNT_ADVANCE	"
		"	Interrupts "
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
	)

AI_END_CUSTOM_NPC()

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienGrunt )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt, CNPC_AlienGrunt );	// sizeof 4644



float CNPC_AlienGrunt::InnateMelee1MaxRange() const
{
	return sk_alien_grunt_melee_range.GetFloat();
}

float CNPC_AlienGrunt::InnateMelee2MaxRange() const
{
	return sk_alien_grunt_melee_jump_range.GetFloat();
}

void CNPC_AlienGrunt::ThrowSnark()
{
}

void CNPC_AlienGrunt::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGrunt::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGrunt::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGrunt::RangeAttackSound()
{
	EmitSound( "weapon_hivehand.Single_NPC" );
}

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
#include "ai_default.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


ConVar sk_mgrunt_health( "sk_mgrunt_health", "120", 0 );
ConVar sk_mgrunt_melee_range( "sk_mgrunt_melee_range", "128", 0 );
ConVar sk_mgrunt_melee_jump_range( "sk_mgrunt_melee_jump_range", "192", 0 );
ConVar sk_mgrunt_melee_dmg( "sk_mgrunt_melee_dmg", "30", 0 );
ConVar sk_mgrunt_front_dmg_scale( "sk_mgrunt_front_dmg_scale", "0.8", 0 );
ConVar sk_mgrunt_turn_speed( "sk_mgrunt_turn_speed", "30", 0 );
ConVar sk_mgrunt_rage_threshold( "sk_mgrunt_rage_threshold", "0", 0 );
ConVar sk_mgrunt_rage_reset_delay( "sk_mgrunt_rage_reset_delay", "0", 0 );
ConVar g_debug_mgrunt_charge( "g_debug_mgrunt_charge", "0", 0 );
ConVar sk_mgrunt_charge_dmg( "sk_mgrunt_charge_dmg", "50", 0 );
ConVar sk_mgrunt_charge_cooldown( "sk_mgrunt_charge_cooldown", "5", 0 );
ConVar sk_mgrunt_charge_chance( "sk_mgrunt_charge_chance", "90", FCVAR_CHEAT, "Percentage 0-100" );
ConVar sk_mgrunt_charge_push_vel( "sk_mgrunt_charge_push_vel", "100", 0 );
ConVar sk_mgrunt_charge_push_vel_vert( "sk_mgrunt_charge_push_vel_vert", "50", 0 );

class CTraceFilterCharge : public CTraceFilterEntitiesOnly
{
public:
	DECLARE_CLASS( CTraceFilterCharge, CTraceFilterEntitiesOnly );

	virtual bool ShouldHitEntity( IHandleEntity* a0, int a1 );

private:
};

class CTraceFilterSkipPhysics : public CTraceFilter
{
public:
	DECLARE_CLASS( CTraceFilterSkipPhysics, CTraceFilter );

	virtual bool ShouldHitEntity( IHandleEntity* a0, int a1 );

private:
};

static int ACT_MGRUNT_CHARGE_START;
static int ACT_MGRUNT_CHARGE_CANCEL;
static int ACT_MGRUNT_CHARGE_RUN;
static int ACT_MGRUNT_CHARGE_CRASH;
static int ACT_MGRUNT_CHARGE_STOP;
static int ACT_MGRUNT_CHARGE_HIT;
static int ACT_MGRUNT_CHARGE_ANTICIPATION;
static int ACT_MGRUNT_SEARCH;
static int ACT_MGRUNT_ROAR;

enum
{
	TASK_MGRUNT_CHARGE = LAST_SHARED_TASK,	// 150
	TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION,	// 151
};

enum
{
	COND_MGRUNT_HAS_CHARGE_TARGET = LAST_SHARED_CONDITION,	// 72
	COND_MGRUNT_CAN_CHARGE,	// 73
};

class CNPC_AlienGrunt_Melee : public CAI_BaseActor
{
public:
	static const char *AGRUNT_UNARMORED_MDL;

	DECLARE_CLASS( CNPC_AlienGrunt_Melee, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMove( float a0 );
	virtual void OnUpdateShotRegulator();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	enum
	{
		SQUAD_SLOT_CHARGE = LAST_SHARED_SQUADSLOT,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_1,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_2,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_3,
		SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_4,
	};

	enum
	{
		SCHED_MGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,
		SCHED_MGRUNT_PATROL,
		SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE,
		SCHED_MGRUNT_CHARGE_TARGET,
		SCHED_MGRUNT_FIND_CHARGE_POSITION,
		SCHED_MGRUNT_CHARGE,
		SCHED_MGRUNT_CHARGE_CRASH,
		SCHED_MGRUNT_CHARGE_CANCEL,
		SCHED_MGRUNT_TAKE_COVER_FROM_ENEMY,
		SCHED_MGRUNT_ROAR,
	};

	void RangeAttack();
	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void ThrowSnark();
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();

	static int AE_AGRUNT_RANGE_ATTACK1;
	static int AE_AGRUNT_MELEE_ATTACK_HIGH;
	static int AE_AGRUNT_MELEE_ATTACK_LOW;
	static int AE_MGRUNT_CHARGE_EARLYOUT;
	static int AE_MGRUNT_CHARGE_HIT;

	DEFINE_CUSTOM_AI;

private:
	int		m_nUnknown1064;	// 0x1064
	float	m_flUnknown1068;	// 0x1068
	int		m_nUnknown106c;	// 0x106c
	int		m_nUnknown1070;	// 0x1070
	EHANDLE	m_hUnknown1074;	// 0x1074
	EHANDLE	m_hUnknown1078;	// 0x1078
	EHANDLE	m_hUnknown107c;	// 0x107c
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1080
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10f8
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x112c
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11f8
	CountdownTimer	m_Timer121c;	// 0x121c
	CountdownTimer	m_Timer1228;	// 0x1228
	CountdownTimer	m_Timer1234;	// 0x1234
	// sizeof 4672 (0x1240)
};

const char *CNPC_AlienGrunt_Melee::AGRUNT_UNARMORED_MDL = "models/xenians/agrunt_unarmored.mdl";

bool CTraceFilterCharge::ShouldHitEntity( IHandleEntity* a0, int a1 )
{
	return BaseClass::ShouldHitEntity( a0, a1 );
}

bool CTraceFilterSkipPhysics::ShouldHitEntity( IHandleEntity* a0, int a1 )
{
	return BaseClass::ShouldHitEntity( a0, a1 );
}

void CNPC_AlienGrunt_Melee::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienGrunt_Melee::Precache()
{
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( AGRUNT_UNARMORED_MDL ) );
	}
	PrecacheModel( STRING( GetModelName() ) );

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

Class_T CNPC_AlienGrunt_Melee::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_AlienGrunt_Melee::GetIdealAccel() const
{
	return GetIdealSpeed() * 2;
}

void CNPC_AlienGrunt_Melee::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGrunt_Melee::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

void CNPC_AlienGrunt_Melee::GatherConditions()
{
	BaseClass::GatherConditions();
}

int CNPC_AlienGrunt_Melee::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt_Melee::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienGrunt_Melee::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

bool CNPC_AlienGrunt_Melee::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt_Melee::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGrunt_Melee::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGrunt_Melee::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGrunt_Melee::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGrunt_Melee::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

bool CNPC_AlienGrunt_Melee::OverrideMove( float a0 )
{
	if ( IsCurSchedule( SCHED_MGRUNT_CHARGE ) )
		return false;

	return BaseClass::OverrideMove( a0 );
}

void CNPC_AlienGrunt_Melee::OnUpdateShotRegulator()
{
}

int CNPC_AlienGrunt_Melee::RangeAttack1Conditions( float a0, float a1 )
{
	return COND_NONE;
}

int CNPC_AlienGrunt_Melee::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt_Melee::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

float CNPC_AlienGrunt_Melee::InnateRange1MinRange()
{
	return FLT_MAX;
}

float CNPC_AlienGrunt_Melee::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

const char* CNPC_AlienGrunt_Melee::GetSquadSlotDebugName( int a0 )
{
	if ( a0 == SQUAD_SLOT_CHARGE )
		return "SQUAD_SLOT_CHARGE";

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt_Melee::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt_melee, CNPC_AlienGrunt_Melee )

	DECLARE_ANIMEVENT( AE_AGRUNT_RANGE_ATTACK1 )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_AGRUNT_MELEE_ATTACK_LOW )
	DECLARE_ANIMEVENT( AE_MGRUNT_CHARGE_EARLYOUT )
	DECLARE_ANIMEVENT( AE_MGRUNT_CHARGE_HIT )

	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_START )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_CANCEL )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_RUN )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_CRASH )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_STOP )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_HIT )
	DECLARE_ACTIVITY( ACT_MGRUNT_CHARGE_ANTICIPATION )
	DECLARE_ACTIVITY( ACT_MGRUNT_SEARCH )
	DECLARE_ACTIVITY( ACT_MGRUNT_ROAR )

	DECLARE_SQUADSLOT( SQUAD_SLOT_CHARGE )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_2 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_3 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_MGRUNT_NAUGHTY_CHARGE_4 )

	DECLARE_TASK( TASK_MGRUNT_CHARGE )
	DECLARE_TASK( TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION )

	DECLARE_CONDITION( COND_MGRUNT_HAS_CHARGE_TARGET )
	DECLARE_CONDITION( COND_MGRUNT_CAN_CHARGE )

	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_MGRUNT_CHARGE			0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_TARGET,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_MGRUNT_CHARGE					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_CRASH,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_CHARGE_CRASH"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_CHARGE_CANCEL,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_CHARGE_CANCEL"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_FIND_CHARGE_POSITION,

		"	Tasks"
		"		TASK_MGRUNT_GET_PATH_TO_CHARGE_POSITION		0"
		"		TASK_RUN_PATH									0"
		"		TASK_WAIT_FOR_MOVEMENT							0"
		"	Interrupts"
		"		COND_GIVE_WAY"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING			0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_PLAY_SEQUENCE			ACTIVITY:ACT_MGRUNT_ROAR"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_TAKE_COVER_FROM_ENEMY,

		"	Tasks"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_NEW_ENEMY"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_DEAD"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_ADVANCE,

		"	Tasks"
		"		TASK_SET_ACTIVITY					ACTIVITY:ACT_IDLE_ANGRY"
		"		TASK_FACE_ENEMY						0"
		"		TASK_GET_PATH_TO_ENEMY			    0"
		"		TASK_RUN_PATH						0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT						    3"
		"	Interrupts"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_ENEMY_DEAD       COND_ENEMY_UNREACHABLE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_MGRUNT_PATROL,

		"	Tasks"
		"		TASK_WANDER						900540"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT						3"
		"		TASK_WAIT_RANDOM				3"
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
		SCHED_MGRUNT_ESTABLISH_LINE_OF_FIRE,

		"	Tasks "
		"		TASK_SET_TOLERANCE_DISTANCE		48"
		"		TASK_GET_PATH_TO_ENEMY_LKP_LOS	0"
		"		TASK_RUN_PATH					0	"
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

BEGIN_DATADESC( CNPC_AlienGrunt_Melee )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_melee, CNPC_AlienGrunt_Melee );	// sizeof 4672

int CNPC_AlienGrunt_Melee::AE_AGRUNT_RANGE_ATTACK1;
int CNPC_AlienGrunt_Melee::AE_AGRUNT_MELEE_ATTACK_HIGH;
int CNPC_AlienGrunt_Melee::AE_AGRUNT_MELEE_ATTACK_LOW;
int CNPC_AlienGrunt_Melee::AE_MGRUNT_CHARGE_EARLYOUT;
int CNPC_AlienGrunt_Melee::AE_MGRUNT_CHARGE_HIT;


void CNPC_AlienGrunt_Melee::RangeAttack()
{
}

float CNPC_AlienGrunt_Melee::InnateMelee1MaxRange() const
{
	return sk_mgrunt_melee_range.GetFloat();
}

float CNPC_AlienGrunt_Melee::InnateMelee2MaxRange() const
{
	return sk_mgrunt_melee_jump_range.GetFloat();
}

void CNPC_AlienGrunt_Melee::ThrowSnark()
{
}

void CNPC_AlienGrunt_Melee::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGrunt_Melee::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGrunt_Melee::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGrunt_Melee::RangeAttackSound()
{
}

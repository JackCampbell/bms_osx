//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_behavior.h"
#include "ai_baseflyer.h"
#include "ai_squadslot.h"
#include "ai_behavior_assault.h"
#include "ai_utils.h"
#include "dopplereffecthelper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_controller_health( "sk_controller_health", "0", 0 );
ConVar sk_controller_enemy_avoidance_distance( "sk_controller_enemy_avoidance_distance", "512", 0 );
ConVar sk_controller_max_linear_speed( "sk_controller_max_linear_speed", "0", 0 );
ConVar sk_controller_max_linear_accel_f( "sk_controller_max_linear_accel_f", "0", 0 );
ConVar sk_controller_max_linear_accel_r( "sk_controller_max_linear_accel_r", "0", 0 );
ConVar sk_controller_max_linear_accel_u( "sk_controller_max_linear_accel_u", "0", 0 );
ConVar sk_controller_throw_next_attack( "sk_controller_throw_next_attack", "0", 0 );
ConVar sk_controller_lift_duration( "sk_controller_lift_duration", "0", 0 );
ConVar sk_controller_min_small_eballs( "sk_controller_min_small_eballs", "0", 0 );
ConVar sk_controller_max_small_eballs( "sk_controller_max_small_eballs", "0", 0 );
ConVar sk_controller_max_large_eballs( "sk_controller_max_large_eballs", "0", 0 );
ConVar sk_controller_random_object_lift_chance( "sk_controller_random_object_lift_chance", "0.25", 0 );
ConVar sk_controller_take_ownership_over_slaves_chance( "sk_controller_take_ownership_over_slaves_chance", "0.25", 0 );
ConVar sk_controller_maximum_controlled_slaves_count( "sk_controller_maximum_controlled_slaves_count", "4", 0 );
ConVar sk_controller_wait_for_movement_timeout( "sk_controller_wait_for_movement_timeout", "5.0", 0 );

class CNPC_Xort;

static int ACT_CONTROLLER_ATTACK_HANDS;
static int ACT_CONTROLLER_ATTACK_HEAD;
static int ACT_CONTROLLER_ATTACK_LIFT;
static int ACT_CONTROLLER_ATTACK_THROW;
static int ACT_CONTROLLER_ATTACK_BOTH;
static int ACT_FLYZ;
static int AE_CONTROLLER_GLOW_START;
static int AE_CONTROLLER_GLOW_STOP;
static int AE_CONTROLLER_LIFT_OBJ;
static int AE_CONTROLLER_THROW_OBJ;

enum
{
	SQUAD_SLOT_PHYS_ATTACK = LAST_SHARED_SQUADSLOT,	// 8
};

enum
{
	TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ = LAST_SHARED_TASK + 1,	// 151
	TASK_CONTROLLER_OBJ_LIFT,	// 152
	TASK_CONTROLLER_OBJ_THROW,	// 153
	TASK_CONTROLLER_FIND_AND_SELECT_SLAVE,	// 154
	TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE,	// 155
};

enum
{
	SCHED_CONTROLLER_RANGE_ATTACK1 = LAST_SHARED_SCHEDULE + 3,	// 91
	SCHED_CONTROLLER_PHYS_OBJECT,	// 92
	SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES,	// 93
};

class CNPC_AlienController : public CAI_BehaviorHost<CAI_BaseFlyer>, public IMotionEvent
{
public:
	CNPC_AlienController();

	DECLARE_CLASS( CNPC_AlienController, CAI_BehaviorHost<CAI_BaseFlyer> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void UpdateOnRemove();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual void PopulatePoseParameters();
	virtual void GatherConditions();
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual void TaskFail( int a0 );
	virtual void TaskFail( char const* a0 );
	virtual void BuildScheduleTestBits();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 );
	virtual bool OverrideMove( float a0 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual void ValidateGoalPosition( Vector& a0 );
	virtual void ComputeIdealPosition( Vector& a0 );
	virtual void ComputeLinearVelocity( float const& a0 );
	virtual void UpdateAnimations();
	virtual void SetPoses( float const& a0 );
	virtual float GetMaxSpeed();
	virtual Vector GetLinearAccel();
	virtual Vector2D GetThetaPitchLimit();
	virtual Vector2D GetThetaRollLimit();
	virtual Vector GetMaxAngularAccel();
	virtual bool CreateBehaviors();
	virtual IMotionEvent::simresult_e Simulate( IPhysicsMotionController* a0, IPhysicsObject* a1, float a2, Vector& a3, Vector& a4 );
	void InputThrowObject( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	CAI_AssaultBehavior	m_AssaultBehavior;	// 0xe90
	float	m_flTaskTime;	// 0xec4 (unsaved; StartTask sets it, RunTask reads it)
	CAI_ShotRegulator	m_BallRegulator;	// 0xec8
	CAI_ShotRegulator	m_ShotRegulator2;	// 0xee8
	CDopplerEffectHelper	m_HoverSound;	// 0xf08
	char	m_pad_f1c[4];
	EHANDLE	m_hChosenThrowObj;	// 0xf20
	short	m_poseMove[2];	// 0xf24
	short	m_poseHead[3];	// 0xf28
	char	m_pad_f2e[2];
	float	m_flFlightWeight[2];	// 0xf30
	bool	m_bShootLeftHand;	// 0xf38
	char	m_pad_f39[3];
	float	m_flFlightAltitude;	// 0xf3c
	EHANDLE	m_hSelectedSlave;	// 0xf40
	CUtlVector< CHandle< CNPC_Xort > >	m_hOwnedSlaves;	// 0xf44
	// sizeof 3928 (0xf58)
};

void CNPC_AlienController::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienController::Precache()
{
	BaseClass::Precache();
}

Class_T CNPC_AlienController::Classify()
{
	return BaseClass::Classify();
}

int CNPC_AlienController::OnTakeDamage( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage( a0 );
}

void CNPC_AlienController::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_AlienController::UpdateOnRemove()
{
	BaseClass::UpdateOnRemove();
}

void CNPC_AlienController::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

void CNPC_AlienController::PopulatePoseParameters()
{
	BaseClass::PopulatePoseParameters();
}

void CNPC_AlienController::GatherConditions()
{
	BaseClass::GatherConditions();
}

void CNPC_AlienController::OnScheduleChange()
{
	BaseClass::OnScheduleChange();
}

int CNPC_AlienController::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_AlienController::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_AlienController::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienController::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

void CNPC_AlienController::TaskFail( int a0 )
{
	BaseClass::TaskFail( a0 );
}

void CNPC_AlienController::TaskFail( char const* a0 )
{
	BaseClass::TaskFail( a0 );
}

void CNPC_AlienController::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();
}

void CNPC_AlienController::DeathSound( CTakeDamageInfo const& a0 )
{
	BaseClass::DeathSound( a0 );
}

void CNPC_AlienController::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_AlienController::IdleSound()
{
	BaseClass::IdleSound();
}

void CNPC_AlienController::PainSound( CTakeDamageInfo const& a0 )
{
	BaseClass::PainSound( a0 );
}

bool CNPC_AlienController::MovementCost( int a0, Vector const& a1, Vector const& a2, int a3, int a4, float* a5 )
{
	return BaseClass::MovementCost( a0, a1, a2, a3, a4, a5 );
}

bool CNPC_AlienController::OverrideMove( float a0 )
{
	return BaseClass::OverrideMove( a0 );
}

int CNPC_AlienController::RangeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack1Conditions( a0, a1 );
}

void CNPC_AlienController::ValidateGoalPosition( Vector& a0 )
{
	BaseClass::ValidateGoalPosition( a0 );
}

void CNPC_AlienController::ComputeIdealPosition( Vector& a0 )
{
	BaseClass::ComputeIdealPosition( a0 );
}

void CNPC_AlienController::ComputeLinearVelocity( float const& a0 )
{
	BaseClass::ComputeLinearVelocity( a0 );
}

void CNPC_AlienController::UpdateAnimations()
{
	BaseClass::UpdateAnimations();
}

void CNPC_AlienController::SetPoses( float const& a0 )
{
	BaseClass::SetPoses( a0 );
}

float CNPC_AlienController::GetMaxSpeed()
{
	return BaseClass::GetMaxSpeed();
}

Vector CNPC_AlienController::GetLinearAccel()
{
	return BaseClass::GetLinearAccel();
}

Vector2D CNPC_AlienController::GetThetaPitchLimit()
{
	return BaseClass::GetThetaPitchLimit();
}

Vector2D CNPC_AlienController::GetThetaRollLimit()
{
	return BaseClass::GetThetaRollLimit();
}

Vector CNPC_AlienController::GetMaxAngularAccel()
{
	return BaseClass::GetMaxAngularAccel();
}

bool CNPC_AlienController::CreateBehaviors()
{
	AddBehavior( &m_AssaultBehavior );

	return BaseClass::CreateBehaviors();
}

IMotionEvent::simresult_e CNPC_AlienController::Simulate( IPhysicsMotionController* a0, IPhysicsObject* a1, float a2, Vector& a3, Vector& a4 )
{
	return IMotionEvent::SIM_NOTHING;
}

void CNPC_AlienController::InputThrowObject( inputdata_t &inputdata )
{
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienController )	// base CAI_BaseFlyer
	DEFINE_ARRAY( m_flFlightWeight, FIELD_FLOAT, 2 ),	// +0xf30
	DEFINE_ARRAY( m_poseMove, FIELD_SHORT, 2 ),	// +0xf24
	DEFINE_ARRAY( m_poseHead, FIELD_SHORT, 3 ),	// +0xf28
//	DEFINE_EMBEDDED_ARRAY( m_BallRegulator, 2 ),	// +0xec8 td=CAI_ShotRegulator
	DEFINE_FIELD( m_bShootLeftHand, FIELD_BOOLEAN ),	// +0xf38
	DEFINE_FIELD( m_hChosenThrowObj, FIELD_EHANDLE ),	// +0xf20
	DEFINE_EMBEDDED( m_HoverSound ),	// +0xf08 td=CDopplerEffectHelper
//	DEFINE_PHYSPTR( m_pPhysicsController ),	// +0xf1c
	DEFINE_FIELD( m_flFlightAltitude, FIELD_FLOAT ),	// +0xf3c
//	DEFINE_INPUTFUNC( FIELD_EHANDLE, "ThrowObject", InputThrowObject ),
	DEFINE_FIELD( m_hSelectedSlave, FIELD_EHANDLE ),	// +0xf40
//	DEFINE_UTLVECTOR( m_controlledAlienSlavesList, FIELD_EHANDLE ),	// +0xf44
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_controller, CNPC_AlienController );	// sizeof 3928

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliencontroller, CNPC_AlienController )

	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_HANDS )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_HEAD )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_LIFT )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_THROW )
	DECLARE_ACTIVITY( ACT_CONTROLLER_ATTACK_BOTH )
	DECLARE_ACTIVITY( ACT_FLYZ )

	DECLARE_ANIMEVENT( AE_CONTROLLER_GLOW_START )
	DECLARE_ANIMEVENT( AE_CONTROLLER_GLOW_STOP )
	DECLARE_ANIMEVENT( AE_CONTROLLER_LIFT_OBJ )
	DECLARE_ANIMEVENT( AE_CONTROLLER_THROW_OBJ )

	DECLARE_TASK( TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ )
	DECLARE_TASK( TASK_CONTROLLER_OBJ_LIFT )
	DECLARE_TASK( TASK_CONTROLLER_OBJ_THROW )
	DECLARE_TASK( TASK_CONTROLLER_FIND_AND_SELECT_SLAVE )
	DECLARE_TASK( TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE )

	DECLARE_SQUADSLOT( SQUAD_SLOT_PHYS_ATTACK )

	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_RANGE_ATTACK1,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_FLYER_CHASE_ENEMY_FAILED"
		"		TASK_RANGE_ATTACK1				0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_HEAVY_DAMAGE"
		"		COND_ENEMY_OCCLUDED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_PHYS_OBJECT,

		"	Tasks"
		"		TASK_CONTROLLER_GET_PATH_AWAY_FROM_OBJ		0"
		"		TASK_CONTROLLER_OBJ_LIFT					0"
		"		TASK_CONTROLLER_OBJ_THROW					0"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
	)


	DEFINE_SCHEDULE
	(
		SCHED_CONTROLLER_TAKE_CONTROL_OVER_SLAVES,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE								SCHEDULE:SCHED_FLYER_CHASE_ENEMY"
		"		TASK_SET_TOLERANCE_DISTANCE							256"
		"		TASK_SET_GOAL										GOAL:ENEMY"
		"		TASK_GET_PATH_TO_GOAL								PATH:COVER"
		"		TASK_RUN_PATH_TIMED									0.5"
		"		TASK_CONTROLLER_FIND_AND_SELECT_SLAVE				0"
		"		TASK_FACE_TARGET									0"
		"		TASK_SET_TOLERANCE_DISTANCE							192"
		"		TASK_SET_GOAL										GOAL:TARGET"
		"		TASK_GET_PATH_TO_GOAL								PATH:TRAVEL"
		"		TASK_RUN_PATH_TIMED									0.75"
		"		TASK_FACE_TARGET									0"
		"		TASK_CONTROLLER_TAKE_OWNERSHIP_OVER_SELECTED_SLAVE	0"
		"		TASK_FACE_TARGET									0"
		"		TASK_SET_TOLERANCE_DISTANCE							128"
		"		TASK_SET_GOAL										GOAL:TARGET"
		"		TASK_GET_PATH_TO_GOAL								PATH:TRAVEL"
		"		TASK_RUN_PATH_TIMED									1.25"
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()

CNPC_AlienController::CNPC_AlienController() :
	m_HoverSound( "npc_sounds_alien_controller.HoverLoop", 1.0f, 100.0f, 8016.0f )
{
}

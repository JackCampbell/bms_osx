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
#include "bms_basedetenator.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


extern ConVar sk_alien_grunt_turn_speed;
extern ConVar sk_alien_grunt_hornet_min_range;
extern ConVar sk_alien_grunt_hornet_max_range;
extern ConVar sk_alien_grunt_melee_range;
extern ConVar sk_alien_grunt_melee_jump_range;
extern ConVar sk_alien_grunt_burst_interval_min;
extern ConVar sk_alien_grunt_burst_interval_max;
extern ConVar sk_alien_grunt_burst_shot_count_min;
extern ConVar sk_alien_grunt_burst_shot_count_max;
extern ConVar sk_alien_grunt_shot_rest_interval_min;
extern ConVar sk_alien_grunt_shot_rest_interval_max;


enum
{
	SCHED_AGRUNT_ADVANCE = LAST_SHARED_SCHEDULE,	// 88
	SCHED_AGRUNT_PATROL,	// 89
	SCHED_AGRUNT_ESTABLISH_LINE_OF_FIRE,	// 90
};

class CNPC_AlienGruntElite : public CAI_BaseActor
{
public:
	static const char *AGRUNT_ARMORED_MDL;

	DECLARE_CLASS( CNPC_AlienGruntElite, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual float GetIdealAccel() const;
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
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();
	void LightAttack( Vector vecSrc, QAngle angAngles );
	void HeavyAttack( Vector vecSrc );
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	static int AE_AGRUNT_RANGE_ATTACK1;
	static int AE_AGRUNT_MELEE_ATTACK_HIGH;
	static int AE_AGRUNT_MELEE_ATTACK_LOW;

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

const char *CNPC_AlienGruntElite::AGRUNT_ARMORED_MDL = "models/xenians/agrunt.mdl";

void CNPC_AlienGruntElite::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienGruntElite::Precache()
{
	PrecacheModel( AGRUNT_ARMORED_MDL );
	PrecacheModel( "models/xenians/agrunt_02.mdl" );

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
	UTIL_PrecacheOther( "item_snark_grenade" );

	BaseClass::Precache();
}

Class_T CNPC_AlienGruntElite::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_AlienGruntElite::GetIdealAccel() const
{
	return GetIdealSpeed() * 2.0f;
}

void CNPC_AlienGruntElite::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGruntElite::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
}

int CNPC_AlienGruntElite::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

void CNPC_AlienGruntElite::StartTask( Task_t const* a0 )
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

void CNPC_AlienGruntElite::RunTask( Task_t const* a0 )
{
	switch ( a0->iTask )
	{
	case TASK_MELEE_ATTACK2:
		AutoMovement();
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;
	}

	BaseClass::RunTask( a0 );
}
bool CNPC_AlienGruntElite::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGruntElite::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGruntElite::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGruntElite::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGruntElite::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGruntElite::MaxYawSpeed()
{
	return sk_alien_grunt_turn_speed.GetFloat();
}

void CNPC_AlienGruntElite::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();

	CAI_ShotRegulator *pRegulator = GetShotRegulator();

	float flBurstMin = sk_alien_grunt_burst_interval_min.GetFloat();
	float flBurstMax = sk_alien_grunt_burst_interval_max.GetFloat();
	pRegulator->SetBurstInterval( flBurstMin, flBurstMax );

	float flShotsMin = sk_alien_grunt_burst_shot_count_min.GetFloat();
	float flShotsMax = sk_alien_grunt_burst_shot_count_max.GetFloat();
	pRegulator->SetBurstShotCountRange( flShotsMin, flShotsMax );

	float flRestMin = sk_alien_grunt_shot_rest_interval_min.GetFloat();
	float flRestMax = sk_alien_grunt_shot_rest_interval_max.GetFloat();
	pRegulator->SetRestInterval( flRestMin, flRestMax );
}
int CNPC_AlienGruntElite::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( flDot < 0.65f )
		return COND_NOT_FACING_ATTACK;

	if ( flDist > sk_alien_grunt_hornet_max_range.GetFloat() )
		return COND_ENEMY_TOO_FAR;

	if ( flDist < sk_alien_grunt_hornet_min_range.GetFloat() )
		return COND_NONE;

	if ( GetShotRegulator()->IsInRestInterval() )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienGruntElite::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDot < 0.5f )
		return COND_NONE;

	if ( flDist > sk_alien_grunt_melee_range.GetFloat() )
		return COND_NONE;

	if ( GetEnemy() )
	{
		const Vector &vecMine = WorldSpaceCenter();
		const Vector &vecEnemy = GetEnemy()->WorldSpaceCenter();
		if ( fabs( vecEnemy.z - vecMine.z ) > 80.0f )
			return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK1;
}

void CNPC_AlienGruntElite::LightAttack( Vector vecSrc, QAngle angAngles )
{
	AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );
	CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecSrc, angAngles, GetAbsVelocity(), angImpulse, this );
}

void CNPC_AlienGruntElite::HeavyAttack( Vector vecSrc )
{
	for ( int i = 0; i < 4; i++ )
	{
		AngularImpulse angImpulse = RandomAngularImpulse( -720, 720 );
		Vector vecOffset( RandomFloat( -27, 27 ), RandomFloat( -27, 27 ), RandomFloat( -27, 27 ) );

		Vector vecTarget = GetEnemy()->GetAbsOrigin();
		vecTarget.z += 70.0f;

		CBlackMesaBaseDetonator *pHornet = CBlackMesaBaseDetonator::Create( DETENATOR_HORNET, vecTarget + vecOffset, 400.0f, this, NULL );
		pHornet->SetAbsOrigin( vecSrc );

		variant_t emptyVariant;
		pHornet->AcceptInput( "DisableSeeking", this, this, emptyVariant, 0 );
	}
}

int CNPC_AlienGruntElite::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

float CNPC_AlienGruntElite::InnateRange1MinRange()
{
	return sk_alien_grunt_hornet_min_range.GetFloat();
}

float CNPC_AlienGruntElite::InnateRange1MaxRange()
{
	return sk_alien_grunt_hornet_max_range.GetFloat();
}

const char* CNPC_AlienGruntElite::GetSquadSlotDebugName( int a0 )
{
	if ( a0 == SQUAD_SLOT_CHARGE )
		return "SQUAD_SLOT_CHARGE";

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGruntElite::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengruntelite, CNPC_AlienGruntElite )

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

BEGIN_DATADESC( CNPC_AlienGruntElite )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_elite, CNPC_AlienGruntElite );	// sizeof 4644

int CNPC_AlienGruntElite::AE_AGRUNT_RANGE_ATTACK1;
int CNPC_AlienGruntElite::AE_AGRUNT_MELEE_ATTACK_HIGH;
int CNPC_AlienGruntElite::AE_AGRUNT_MELEE_ATTACK_LOW;


float CNPC_AlienGruntElite::InnateMelee1MaxRange() const
{
	return sk_alien_grunt_melee_range.GetFloat();
}

float CNPC_AlienGruntElite::InnateMelee2MaxRange() const
{
	return sk_alien_grunt_melee_jump_range.GetFloat();
}

void CNPC_AlienGruntElite::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGruntElite::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGruntElite::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGruntElite::RangeAttackSound()
{
	EmitSound( "weapon_hivehand.Single_NPC" );
}

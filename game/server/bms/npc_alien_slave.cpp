//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_follow.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_force_leap.h"
#include "ai_default.h"
#include "ai_senses.h"
#include "ai_senses.h"
#include "ai_senses.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_alien_slave_health( "sk_alien_slave_health", "0", 0 );
ConVar sk_alien_slave_357_damage_scale( "sk_alien_slave_357_damage_scale", "0", 0 );
ConVar sk_alien_slave_dmg_zap( "sk_alien_slave_dmg_zap", "0", 0 );
ConVar sk_alien_slave_dmg_claw( "sk_alien_slave_dmg_claw", "0", 0 );
ConVar sk_alien_slave_zap_cone( "sk_alien_slave_zap_cone", "0", 0 );
ConVar sk_alien_slave_claw_range( "sk_alien_slave_claw_range", "0", 0 );
ConVar sk_alien_slave_dispel_range( "sk_alien_slave_dispel_range", "0", 0 );
ConVar sk_alien_slave_dispel_damage( "sk_alien_slave_dispel_dmg", "0", 0 );
ConVar sk_alien_slave_dispel_punch_angle( "sk_alien_slave_dispel_angle", "0", 0 );
ConVar sk_alien_slave_dispel_force( "sk_alien_slave_dispel_force", "0", 0 );
ConVar sk_alien_slave_dispel_forcez( "sk_alien_slave_dispel_forcez", "0", 0 );
ConVar sk_alien_slave_dispel_time( "sk_alien_slave_dispel_time", "0", 0 );
ConVar sk_alien_slave_dispel_enable( "sk_alien_slave_dispel_enable", "0", 0 );
ConVar sk_alien_slave_bullet_dmg_scale( "sk_alien_slave_bullet_dmg_scale", "0", 0 );
ConVar sk_alien_slave_357_dmg_scale( "sk_alien_slave_357_dmg_scale", "0", 0 );
ConVar sk_alien_slave_buckshot_dmg_scale( "sk_alien_slave_buckshot_dmg_scale", "0", 0 );
ConVar sk_alien_slave_charge_time( "sk_alien_slave_charge_time", "1.0", 0 );
ConVar sk_alien_slave_viewpunch_claw_left( "sk_alien_slave_viewpunch_claw_left", "0", 0 );
ConVar sk_alien_slave_viewpunch_claw_right( "sk_alien_slave_viewpunch_claw_right", "0", 0 );
ConVar gib_system_allow_vort_fx( "sv_gib_system_allow_vort_fx", "1", FCVAR_ARCHIVE );
ConVar sk_alien_slave_angry_points_limit( "sk_alien_slave_angry_points_limit", "15", 0 );
ConVar sk_alien_slave_angry_points_injured_min( "sk_alien_slave_angry_points_injured_min", "3", 0 );
ConVar sk_alien_slave_angry_points_injured_max( "sk_alien_slave_angry_points_injured_max", "3", 0 );
ConVar sk_alien_slave_angry_points_friendly_injured_min( "sk_alien_slave_angry_points_friendly_injured_min", "1", 0 );
ConVar sk_alien_slave_angry_points_friendly_injured_max( "sk_alien_slave_angry_points_friendly_injured_max", "2", 0 );
ConVar sk_alien_slave_angry_points_friendly_killed_min( "sk_alien_slave_angry_points_friendly_killed_min", "4", 0 );
ConVar sk_alien_slave_angry_points_friendly_killed_max( "sk_alien_slave_angry_points_friendly_killed_max", "6", 0 );
ConVar sk_alien_slave_angry_become_coward_on_health_value_of( "sk_alien_slave_angry_become_coward_on_health_value_of", "0.65", 0 );
ConVar sk_alien_slave_remain_possessed( "sk_alien_slave_remain_possessed", "1", 0 );

static int AE_VORTIGAUNT_CLAW_LEFT;
static int AE_VORTIGAUNT_CLAW_RIGHT;
static int AE_VORTIGAUNT_ZAP_POWERUP;
static int AE_VORTIGAUNT_ZAP_SHOOT;
static int AE_VORTIGAUNT_ZAP_DON;
static int AE_VORTIGAUNT_SWING_SOUND;
static int AE_VORTIGAUNT_SHOOT_SOUNDSTART;
static int AE_VORTIGAUNT_START_DISPEL;
static int AE_VORTIGAUNT_ACCEL_DISPEL;
static int AE_VORTIGAUNT_DISPEL;
static int ACT_VORTIGAUNT_DISPEL;
extern int ACT_TELEPORT_LAND;

class CNPC_AlienSlave : public CAI_BaseActor
{
public:
	CNPC_AlienSlave();
	DECLARE_CLASS( CNPC_AlienSlave, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void OnRestore();
	virtual Class_T Classify();
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Touch( CBaseEntity* a0 );
	virtual void StopLoopingSounds();
	virtual Vector BodyTarget( Vector const& a0, bool a1 );
	virtual float SequenceDuration( CStudioHdr* a0, int a1 );
	virtual int SelectWeightedSequence( Activity a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Activity NPC_TranslateActivity( Activity a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual Disposition_t IRelationType( CBaseEntity* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool IsInterruptable();
	virtual bool CanFlinch();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual float MaxYawSpeed();
	virtual Vector FacingPosition();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MaxRange();
	virtual bool InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool CreateBehaviors();

	enum
	{
		SCHED_VORTIGAUNT_RANGE_ATTACK = LAST_SHARED_SCHEDULE,
		SCHED_ALIENSLAVE_UNUSED_89,
		SCHED_VORTIGAUNT_TAKE_COVER,
		SCHED_VORTIGAUNT_DISPEL_ATTACK,
		SCHED_VORTIGAUNT_CHASE_ENEMY,
		SCHED_VORT_TELEPORT,
	};

	bool IsPossessed() const;

	static float m_flDispelTestTime;

	DEFINE_CUSTOM_AI;

private:
	float	m_flNextIdleSoundTime;	// 0x1064
	int	m_BodyTargetBone;	// 0x1068
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x106c
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x10e4
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x11b0
	CAI_FollowBehavior		m_FollowBehavior;	// 0x11e4
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x12d0
	Vector	m_vShotDirection;	// 0x12f4
	int	m_nLightningSprite;	// 0x1300
	float	m_flNextPainSoundTime;	// 0x1304
	int	m_nRunZapSequence;	// 0x1308
	CNetworkVar( bool, m_bIsPossessed );	// 0x130c
	bool	m_bIsInitiallyPassive;	// 0x130d
	bool	m_bIsInFearOfClass[27];	// 0x130e
	char	m_pad_1329[3];
	CNetworkVar( EHANDLE, m_hAlienControllerOwner );	// 0x132c
	int	m_nAngryMessagePoints;	// 0x1330
	bool	m_bPlayTeleportAnimOnSpawn;	// 0x1334
	char	m_pad_1335[3];
	// sizeof 4920 (0x1338)
};

void CNPC_AlienSlave::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienSlave::Precache()
{
	m_nLightningSprite = PrecacheModel( "sprites/lgtning.vmt" );
	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheModel( "sprites/vortring1.vmt" );

	PrecacheScriptSound( "NPC_Vortigaunt.ZapPowerup" );
	PrecacheScriptSound( "NPC_Vortigaunt.ClawBeam" );
	PrecacheScriptSound( "NPC_Vortigaunt.Swing" );
	PrecacheScriptSound( "NPC_Vortigaunt.StartShootLoop" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepLeft" );
	PrecacheScriptSound( "NPC_Vortigaunt.FootstepRight" );
	PrecacheScriptSound( "NPC_Vortigaunt.Explode" );
	PrecacheScriptSound( "NPC_Vortigaunt.Pain" );
	PrecacheScriptSound( "NPC_Vortigaunt.Death" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert" );
	PrecacheScriptSound( "NPC_Vortigaunt.Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.Alert_Idle" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelStart" );
	PrecacheScriptSound( "NPC_Vortigaunt.DispelImpact" );

	PrecacheParticleSystem( "vortigaunt_zap" );
	PrecacheParticleSystem( "vortigaunt_beam" );
	PrecacheParticleSystem( "vortigaunt_beam_charge" );
	PrecacheParticleSystem( "vortigaunt_hand_glow" );
	PrecacheMaterial( "sprites/light_glow02_add" );
	PrecacheParticleSystem( "vortigaunt_evil_eye_test" );
	PrecacheParticleSystem( "telekinesis" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/vortigaunt_slave.mdl" ) );

	BaseClass::Precache();
}

void CNPC_AlienSlave::OnRestore()
{
	BaseClass::OnRestore();
}

Class_T CNPC_AlienSlave::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

void CNPC_AlienSlave::TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 )
{
	BaseClass::TraceAttack( a0, a1, a2, a3 );
}

void CNPC_AlienSlave::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_AlienSlave::Touch( CBaseEntity* a0 )
{
	CBaseEntity::Touch( a0 );

	if ( !m_bIsPossessed && a0->IsPlayer() )
	{
		SetCondition( COND_GIVE_WAY );
	}
}

void CNPC_AlienSlave::StopLoopingSounds()
{
	StopSound( "NPC_Vortigaunt.StartHealLoop" );
	StopSound( "NPC_Vortigaunt.StartShootLoop" );
	StopSound( "NPC_Vortigaunt.SuitCharge" );
	StopSound( "NPC_Vortigaunt.ZapPowerup" );

	BaseClass::StopLoopingSounds();
}

Vector CNPC_AlienSlave::BodyTarget( const Vector &posSrc, bool bNoisy )
{
	if ( m_BodyTargetBone != -1 )
	{
		Vector vecPosition;
		QAngle angAngles;
		GetBonePosition( m_BodyTargetBone, vecPosition, angAngles );
		return vecPosition;
	}

	return BaseClass::BodyTarget( posSrc, bNoisy );
}

float CNPC_AlienSlave::SequenceDuration( CStudioHdr *pStudioHdr, int iSequence )
{
	if ( GetActivity() == ACT_RANGE_ATTACK1 && sk_alien_slave_charge_time.GetFloat() > 0.0f )
		return BaseClass::SequenceDuration( pStudioHdr, iSequence ) * sk_alien_slave_charge_time.GetFloat();

	return BaseClass::SequenceDuration( pStudioHdr, iSequence );
}

int CNPC_AlienSlave::SelectWeightedSequence( Activity a0 )
{
	if ( a0 == ACT_RUN )
		return m_nRunZapSequence;

	return CBaseAnimating::SelectWeightedSequence( a0 );
}

void CNPC_AlienSlave::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Activity CNPC_AlienSlave::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( m_bIsPossessed )
	{
		if ( m_NPCState == NPC_STATE_ALERT || m_NPCState == NPC_STATE_COMBAT )
		{
			if ( eNewActivity == ACT_IDLE )
				return ACT_IDLE_STIMULATED;

			if ( eNewActivity == ACT_WALK )
				return ACT_WALK_AIM;
		}
		else if ( m_NPCState == NPC_STATE_IDLE && !IsMoving() )
		{
			return ACT_IDLE_ANGRY;
		}
	}

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

int CNPC_AlienSlave::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

Disposition_t CNPC_AlienSlave::IRelationType( CBaseEntity *pTarget )
{
	if ( m_bIsPossessed )
		return BaseClass::IRelationType( pTarget );

	if ( pTarget && m_bIsInFearOfClass[ pTarget->Classify() ] )
	{
		if ( m_nAngryMessagePoints < sk_alien_slave_angry_points_limit.GetInt() )
			return D_FR;

		if ( m_iHealth > sk_alien_slave_health.GetInt() * sk_alien_slave_angry_become_coward_on_health_value_of.GetFloat() )
			return D_HT;

		return D_FR;
	}

	return D_LI;
}

Vector CNPC_AlienSlave::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_1DEGREES;
}

void CNPC_AlienSlave::OnScheduleChange()
{
	StopLoopingSounds();

	BaseClass::OnScheduleChange();
}

int CNPC_AlienSlave::SelectSchedule()
{
	if ( m_bPlayTeleportAnimOnSpawn )
	{
		m_bPlayTeleportAnimOnSpawn = false;
		return SCHED_VORT_TELEPORT;
	}

	if ( !m_bIsPossessed && HasCondition( COND_GIVE_WAY ) )
		return SCHED_MOVE_AWAY;

	return BaseClass::SelectSchedule();
}

int CNPC_AlienSlave::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	if ( GetEnemy() )
	{
		if ( failedSchedule == SCHED_TAKE_COVER_FROM_ENEMY || failedSchedule == SCHED_BACK_AWAY_FROM_ENEMY )
		{
			if ( GetSenses()->CanSeeEntity( GetEnemy() ) )
				return SCHED_VORTIGAUNT_RANGE_ATTACK;
		}

		if ( failedSchedule == SCHED_CHASE_ENEMY )
			return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

int CNPC_AlienSlave::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_AlienSlave::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienSlave::RunTask( const Task_t *pTask )
{
	if ( pTask->iTask == TASK_GET_PATH_TO_ENEMY_LOS )
	{
		Task_t task = { TASK_GET_PATH_TO_ENEMY_LKP_LOS, pTask->flTaskData };
		RunTask( &task );
		return;
	}

	BaseClass::RunTask( pTask );
}

bool CNPC_AlienSlave::IsInterruptable()
{
	if ( IsCurSchedule( SCHED_VORTIGAUNT_RANGE_ATTACK ) )
		return false;

	return BaseClass::IsInterruptable();
}

bool CNPC_AlienSlave::CanFlinch()
{
	if ( IsCurSchedule( SCHED_VORTIGAUNT_RANGE_ATTACK ) || IsCurSchedule( SCHED_MELEE_ATTACK1 ) )
		return false;

	return BaseClass::CanFlinch();
}

void CNPC_AlienSlave::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Vortigaunt.Death" );
}

void CNPC_AlienSlave::AlertSound()
{
	EmitSound( "NPC_Vortigaunt.Alert" );
}

void CNPC_AlienSlave::IdleSound()
{
	EmitSound( "NPC_Vortigaunt.Idle" );
}

void CNPC_AlienSlave::PainSound( const CTakeDamageInfo &info )
{
	if ( gpGlobals->curtime > m_flNextPainSoundTime )
	{
		EmitSound( "NPC_Vortigaunt.Pain" );
		m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 1.0f, 4.0f );
	}
}

bool CNPC_AlienSlave::ShouldPlayIdleSound()
{
	if ( HasSpawnFlags( SF_NPC_GAG ) || gpGlobals->curtime < m_flNextIdleSoundTime )
		return false;

	m_flNextIdleSoundTime = gpGlobals->curtime + RandomFloat( 3.0f, 6.0f );
	return random->RandomInt( 0, 2 ) == 0;
}

float CNPC_AlienSlave::MaxYawSpeed()
{
	switch ( GetActivity() )
	{
	case ACT_RANGE_ATTACK1:
		return 0.0f;

	default:
		return 45.0f;
	}
}

Vector CNPC_AlienSlave::FacingPosition()
{
	return WorldSpaceCenter();
}

int CNPC_AlienSlave::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( m_flNextAttack > gpGlobals->curtime )
		return COND_NONE;

	if ( IsCurSchedule( SCHED_SCENE_GENERIC ) )
		return COND_NONE;

	if ( flDist <= 70 )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( flDist > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( flDot < 0.707106781187 )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_AlienSlave::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist > sk_alien_slave_claw_range.GetFloat() )
		return COND_NONE;

	if ( flDot < 0.7 )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

int CNPC_AlienSlave::MeleeAttack2Conditions( float flDot, float flDist )
{
	if ( !sk_alien_slave_dispel_enable.GetBool() )
		return COND_NONE;

	if ( m_flDispelTestTime > gpGlobals->curtime )
		return COND_NONE;

	if ( flDist > sk_alien_slave_dispel_range.GetFloat() )
		return COND_NONE;

	m_flDispelTestTime = gpGlobals->curtime + sk_alien_slave_dispel_time.GetFloat();
	return COND_CAN_MELEE_ATTACK2;
}

float CNPC_AlienSlave::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

bool CNPC_AlienSlave::InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 )
{
	return BaseClass::InnateWeaponLOSCondition( a0, a1, a2 );
}

bool CNPC_AlienSlave::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FollowBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_alienslave, CNPC_AlienSlave )

	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_LEFT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_CLAW_RIGHT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_POWERUP )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_SHOOT )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ZAP_DON )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SWING_SOUND )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_SHOOT_SOUNDSTART )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_START_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_ACCEL_DISPEL )
	DECLARE_ANIMEVENT( AE_VORTIGAUNT_DISPEL )

	DECLARE_ACTIVITY( ACT_VORTIGAUNT_DISPEL )
	DECLARE_ACTIVITY( ACT_TELEPORT_LAND )

	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_RANGE_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_ENEMY					0"
		"		TASK_ANNOUNCE_ATTACK			0"
		"		TASK_RANGE_ATTACK1				0"
		"		TASK_WAIT						0.2"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_TAKE_COVER,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_COMBAT_FACE"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.2"
		"		TASK_FIND_COVER_FROM_ENEMY		0"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_REMEMBER					MEMORY:INCOVER"
		"		TASK_SET_ACTIVITY				ACTIVITY:ACT_IDLE"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2       COND_SEE_ENEMY       COND_SEE_PLAYER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_DISPEL_ATTACK,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY			0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_VORTIGAUNT_DISPEL"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORTIGAUNT_CHASE_ENEMY,

		"	Tasks"
		"		TASK_FACE_ENEMY					0"
		"		TASK_STOP_MOVING				0"
		"		TASK_SET_FAIL_SCHEDULE			SCHEDULE:SCHED_CHASE_ENEMY_FAILED"
		"		TASK_GET_CHASE_PATH_TO_ENEMY	300"
		"		TASK_RUN_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_FACE_ENEMY					0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_ENEMY_UNREACHABLE"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK2"
		"		COND_TOO_CLOSE_TO_ATTACK"
		"		COND_TASK_FAILED"
		"		COND_LOST_ENEMY"
		"		COND_BETTER_WEAPON_AVAILABLE"
		"		COND_HEAR_DANGER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_VORT_TELEPORT,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_PLAY_SEQUENCE		ACTIVITY:ACT_TELEPORT_LAND"
		"	Interrupts"
		"		COND_NO_CUSTOM_INTERRUPTS"
	)

AI_END_CUSTOM_NPC()

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienSlave )	// base CAI_BaseActor
	DEFINE_FIELD( m_BodyTargetBone, FIELD_INTEGER ),	// +0x1068
	DEFINE_FIELD( m_vShotDirection, FIELD_VECTOR ),	// +0x12f4
	DEFINE_FIELD( m_nLightningSprite, FIELD_INTEGER ),	// +0x1300
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_FLOAT ),	// +0x1304
	DEFINE_FIELD( m_nRunZapSequence, FIELD_INTEGER ),	// +0x1308
	DEFINE_KEYFIELD( m_bIsInitiallyPassive, FIELD_BOOLEAN, "passive" ),	// +0x130d
	DEFINE_FIELD( m_bIsPossessed, FIELD_BOOLEAN ),	// +0x130c
	DEFINE_ARRAY( m_bIsInFearOfClass, FIELD_BOOLEAN, 27 ),	// +0x130e
	DEFINE_FIELD( m_hAlienControllerOwner, FIELD_EHANDLE ),	// +0x132c
	DEFINE_FIELD( m_nAngryMessagePoints, FIELD_INTEGER ),	// +0x1330
	DEFINE_KEYFIELD( m_bPlayTeleportAnimOnSpawn, FIELD_BOOLEAN, "bPlayTeleportAnimOnSpawn" ),	// +0x1334
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNPC_AlienSlave, DT_NPC_AlienSlave )
	SendPropBool( SENDINFO( m_bIsPossessed ) ),	// +0x130c
	SendPropEHandle( SENDINFO( m_hAlienControllerOwner ) ),	// +0x132c
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_alien_slave_dummy, CNPC_AlienSlave );	// sizeof 4920



float CNPC_AlienSlave::m_flDispelTestTime;

bool CNPC_AlienSlave::IsPossessed() const
{
	return m_bIsPossessed;
}

CNPC_AlienSlave::CNPC_AlienSlave()
{
}

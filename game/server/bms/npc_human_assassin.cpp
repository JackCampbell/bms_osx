//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_sentence.h"
#include "ai_blended_movement.h"
#include "ai_moveprobe.h"
#include "ai_baseactor.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_fragevade.h"
#include "ai_behavior_standoff.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_assassin_pistol_damage( "sk_human_assassin_pistol_damage", "3", 0 );
ConVar sk_human_assassin_pistol_spread( "sk_human_assassin_pistol_spread", "0.04362", 0 );
ConVar sk_human_assassin_pistol_burstinterval( "sk_human_assassin_pistol_burstinterval", "0.15", 0 );
ConVar sk_human_assassin_pistol_burstcount( "sk_human_assassin_pistol_burstcount", "2", 0 );
ConVar sk_human_assassin_pistol_restinterval( "sk_human_assassin_pistol_restinterval", "1", 0 );
ConVar sk_human_assassin_pistol_range( "sk_human_assassin_pistol_range", "512", 0 );
ConVar sk_human_assassin_melee_range( "sk_human_assassin_melee_range", "75", 0 );
ConVar sk_human_assassin_melee_damage( "sk_human_assassin_melee_damage", "25", 0 );
ConVar sk_human_assassin_melee_viewpunch( "sk_human_assassin_melee_viewpunch", "0", 0 );
ConVar sk_human_assassin_health( "sk_human_assassin_health", "100", 0 );
ConVar sk_human_assassin_flip_hratio( "sk_human_assassin_flip_hratio", "128", 0 );
ConVar sk_human_assassin_jump_rise( "sk_human_assassin_jump_rise", "300", 0 );
ConVar sk_human_assassin_jump_distance( "sk_human_assassin_jump_distance", "756", 0 );
ConVar sk_human_assassin_jump_drop( "sk_human_assassin_jump_drop", "756", 0 );
ConVar sk_human_assassin_decloak_damage( "sk_human_assassin_decloak_damage", "4", 0 );
ConVar sk_human_assassin_decloak_flip( "sk_human_assassin_decloak_flip", "3", 0 );
ConVar sk_human_assassin_decloak_melee( "sk_human_assassin_decloak_melee", "3", 0 );
ConVar sk_human_assassin_decloak_shoot( "sk_human_assassin_decloak_shoot", "0.2", 0 );
ConVar sk_human_assassin_force_cloak( "sk_human_assassin_force_cloak", "0", 0 );
ConVar sk_human_assassin_use_voice( "sk_human_assassin_use_voice", "0", 0 );

class CAI_AssassinMotor : public CAI_BlendedMotor
{
public:
	DECLARE_CLASS( CAI_AssassinMotor, CAI_BlendedMotor );

	virtual void MoveJumpStart( Vector const& a0 );
	virtual int MoveJumpExecute();
	virtual AIMoveResult_t MoveJumpStop();

	void ReCloak( float flTime, bool bDecloak );

private:
};

extern ConVar skill;

static int AE_MELEE_ATTACK_HIGH;
static int AE_MELEE_ATTACK_LOW;
static int AE_PISTOL_FIRE_RIGHT;
static int AE_PISTOL_FIRE_LEFT;
static int ACT_ASSASSIN_FLIP_PISTOL;
static int ACT_ASSASSIN_FLIP_PISTOL_JUMP;
static int ACT_ASSASSIN_FLIP_PISTOL_GLIDE;
static int ACT_ASSASSIN_FLIP_PISTOL_LAND;

enum
{
	TASK_HUMAN_ASSASSIN_FIND_FLIP = LAST_SHARED_TASK,	// 150
};

enum
{
	COND_ASSASSIN_FORCE_FLIP = LAST_SHARED_CONDITION,	// 0
};

enum
{
	SCHED_ASSASSIN_FLANK_ENEMY = LAST_SHARED_SCHEDULE,	// 88
	SCHED_ASSASSIN_RUN_RANDOM,	// 89
	SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY,	// 90
	SCHED_ASSASSIN_FORCE_FLIP,	// 91
};

class CNPC_Human_Assassin : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CNPC_Human_Assassin, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void FireBullets( FireBulletsInfo_t const& a0 );
	virtual float GetIdealSpeed() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector Weapon_ShootPosition();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual void DoMuzzleFlash();
	virtual bool CreateComponents();
	virtual CAI_Motor * CreateMotor();
	virtual void GatherConditions();
	virtual void PrescheduleThink();
	virtual int SelectSchedule();
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool IsInterruptable();
	virtual void BuildScheduleTestBits();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual void FoundEnemySound();
	virtual bool ShouldPlayIdleSound();
	virtual bool IsJumpLegal( Vector const& a0, Vector const& a1, Vector const& a2 ) const;
	virtual float GetMaxJumpSpeed() const;
	virtual float GetJumpGravity() const;
	virtual void OnRangeAttack1();
	virtual void OnUpdateShotRegulator();
	void CheckForceFlip();
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual bool CreateBehaviors();

	DEFINE_CUSTOM_AI;

private:
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x1064
	CAI_FragEvadeBehavior	m_FragEvadeBehavior;	// 0x1098
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x10b0
	bool	m_bFireRight;	// 0x117c
	char	m_pad_117d[3];
	CHandle<CBaseAnimating>	m_pSecondWeapon;	// 0x1180
	float	m_flFlipTime;	// 0x1184
	Vector	m_vFlipSpot;	// 0x1188
	Vector	m_vFlipVelocity;	// 0x1194
	CBaseEntity *	m_pEyeTrail1;	// 0x11a0
	CBaseEntity *	m_pEyeTrail2;	// 0x11a4
	CAI_Sentence< CNPC_Human_Assassin > m_Sentences;	// 0x11a8
	// sizeof 4544 (0x11c0)
};

void CAI_AssassinMotor::MoveJumpStart( Vector const& a0 )
{
	BaseClass::MoveJumpStart( a0 );
}

int CAI_AssassinMotor::MoveJumpExecute()
{
	return BaseClass::MoveJumpExecute();
}

AIMoveResult_t CAI_AssassinMotor::MoveJumpStop()
{
	return BaseClass::MoveJumpStop();
}

void CAI_AssassinMotor::ReCloak( float flTime, bool bDecloak )
{
	CBaseEntity *pOuter = GetOuter();

	if ( flTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() >= 3 ) )
	{
		EntityMessageBegin( pOuter, true );
			WRITE_BYTE( bDecloak );
			WRITE_FLOAT( flTime );
		MessageEnd();
	}
}

void CNPC_Human_Assassin::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_Human_Assassin::Precache()
{
	PrecacheModel( "models/humans/hassassin.mdl" );
	PrecacheModel( "models/weapons/w_glock_lh.mdl" );

	PrecacheParticleSystem( "npc_assassin_eyeglow" );
	PrecacheParticleSystem( "npc_assassin_jump" );
	PrecacheParticleSystem( "npc_assassin_land" );

	PrecacheScriptSound( "NPC_Assassin.Die" );
	PrecacheScriptSound( "NPC_Assassin.Pain" );
	PrecacheScriptSound( "NPC_Assassin.FootstepLeft" );
	PrecacheScriptSound( "NPC_Assassin.FootstepRight" );
	PrecacheScriptSound( "NPC_Assassin.Land" );
	PrecacheScriptSound( "NPC_Assassin.Jump" );
	PrecacheScriptSound( "NPC_Assassin.SentenceParameters" );

	BaseClass::Precache();
}

Class_T CNPC_Human_Assassin::Classify()
{
	return CLASS_HUMAN_MILITARY;
}

void CNPC_Human_Assassin::Event_Killed( CTakeDamageInfo const& a0 )
{
	BaseClass::Event_Killed( a0 );
}

void CNPC_Human_Assassin::FireBullets( FireBulletsInfo_t const& a0 )
{
	BaseClass::FireBullets( a0 );
}

float CNPC_Human_Assassin::GetIdealSpeed() const
{
	Activity activity = const_cast<CNPC_Human_Assassin *>( this )->GetActivity();
	if ( activity == ACT_RUN || activity == ACT_RUN_AIM_PISTOL )
		return BaseClass::GetIdealSpeed() * 0.75f;

	return BaseClass::GetIdealSpeed();
}

void CNPC_Human_Assassin::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_Human_Assassin::Weapon_ShootPosition()
{
	Vector vecShootPos;
	vecShootPos.Zero();
	GetAttachment( m_bFireRight ? "anim_attachment_RH" : "anim_attachment_LH", vecShootPos );
	return vecShootPos;
}

int CNPC_Human_Assassin::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

void CNPC_Human_Assassin::DoMuzzleFlash()
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && m_pSecondWeapon )
	{
		pWeapon->WeaponSound( SPECIAL1 );

		if ( m_bFireRight )
			pWeapon->DoMuzzleFlash();
		else
			m_pSecondWeapon->DoMuzzleFlash();
		return;
	}

	BaseClass::DoMuzzleFlash();
}

bool CNPC_Human_Assassin::CreateComponents()
{
	return BaseClass::CreateComponents();
}

CAI_Motor * CNPC_Human_Assassin::CreateMotor()
{
	return BaseClass::CreateMotor();
}

void CNPC_Human_Assassin::GatherConditions()
{
	BaseClass::GatherConditions();
	CheckForceFlip();
}

void CNPC_Human_Assassin::CheckForceFlip()
{
	ClearCondition( COND_ASSASSIN_FORCE_FLIP );

	if ( gpGlobals->curtime < m_flFlipTime )
		return;

	if ( !HasCondition( COND_ENEMY_FACING_ME ) )
		return;

	if ( !HasCondition( COND_LIGHT_DAMAGE ) && !HasCondition( COND_HEAVY_DAMAGE ) )
		return;

	if ( !( GetFlags() & FL_ONGROUND ) || GetNavType() == NAV_JUMP )
		return;

	m_flFlipTime = gpGlobals->curtime + 1.0f;

	Vector vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, NULL );

	float flRand = RandomFloat( 0.0f, 1.0f );
	float flInv = 1.0f - flRand;
	if ( RandomInt( 0, 1 ) )
		vecRight = -vecRight;

	Vector vecDirs[4] =
	{
		vecRight,
		-vecRight,
		vecRight * flInv - vecForward * flRand,
		-vecForward * flInv - vecRight * flRand,
	};

	for ( int i = ARRAYSIZE( vecDirs ) - 1; i >= 0; i-- )
	{
		trace_t tr;
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecDirs[i] * 256.0f, NAI_Hull::Mins( GetHullType() ), NAI_Hull::Maxs( GetHullType() ), MASK_SHOT, this, GetCollisionGroup(), &tr );
		if ( tr.fraction == 1.0f )
		{
			AIMoveTrace_t moveTrace;
			GetMoveProbe()->MoveLimit( NAV_JUMP, GetAbsOrigin(), tr.endpos, MASK_NPCSOLID, GetEnemy(), 100.0f, 0, &moveTrace );
			if ( IsMoveBlocked( moveTrace ) )
				return;

			SetCondition( COND_ASSASSIN_FORCE_FLIP );
			m_vFlipSpot = moveTrace.vEndPosition;
			m_vFlipVelocity = moveTrace.vJumpVelocity;
			return;
		}
	}
}

void CNPC_Human_Assassin::PrescheduleThink()
{
	BaseClass::PrescheduleThink();
	m_Sentences.UpdateSentenceQueue();
}

int CNPC_Human_Assassin::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_Human_Assassin::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_CHASE_ENEMY || scheduleType == SCHED_ESTABLISH_LINE_OF_FIRE )
		return SCHED_ASSASSIN_FLANK_ENEMY;

	if ( scheduleType == SCHED_TAKE_COVER_FROM_ENEMY )
		return SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY;

	return BaseClass::TranslateSchedule( scheduleType );
}
void CNPC_Human_Assassin::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_Human_Assassin::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

bool CNPC_Human_Assassin::IsInterruptable()
{
	if ( BaseClass::IsInterruptable() )
		return true;

	Activity activity = GetActivity();
	return ( activity == ACT_ASSASSIN_FLIP_PISTOL_JUMP || activity == ACT_ASSASSIN_FLIP_PISTOL_GLIDE || activity == ACT_ASSASSIN_FLIP_PISTOL_LAND || activity == ACT_ASSASSIN_FLIP_PISTOL );
}

void CNPC_Human_Assassin::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( !IsCurSchedule( SCHED_ASSASSIN_FORCE_FLIP ) && HasCondition( COND_ASSASSIN_FORCE_FLIP ) )
	{
		SetCustomInterruptCondition( COND_ASSASSIN_FORCE_FLIP );
	}
}

void CNPC_Human_Assassin::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Assassin.Die" );
}

void CNPC_Human_Assassin::AlertSound()
{
	if ( sk_human_assassin_use_voice.GetBool() )
	{
		m_Sentences.Speak( "ASSASSIN_ALERT_IDLE", SENTENCE_PRIORITY_NORMAL, SENTENCE_CRITERIA_NORMAL );
	}
}

void CNPC_Human_Assassin::IdleSound()
{
	switch ( m_NPCState )
	{
	case NPC_STATE_IDLE:
		if ( sk_human_assassin_use_voice.GetBool() )
		{
			m_Sentences.Speak( "ASSASSIN_IDLE", SENTENCE_PRIORITY_NORMAL, SENTENCE_CRITERIA_NORMAL );
		}
		break;

	case NPC_STATE_ALERT:
		AlertSound();
		break;

	case NPC_STATE_COMBAT:
		if ( sk_human_assassin_use_voice.GetBool() )
		{
			m_Sentences.Speak( "ASSASSIN_COMBAT", SENTENCE_PRIORITY_HIGH, SENTENCE_CRITERIA_NORMAL );
		}
		break;
	}
}

void CNPC_Human_Assassin::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Assassin.Pain" );
}

void CNPC_Human_Assassin::FoundEnemySound()
{
	if ( sk_human_assassin_use_voice.GetBool() )
	{
		m_Sentences.Speak( "ASSASSIN_NEW_ENEMY", SENTENCE_PRIORITY_MEDIUM, SENTENCE_CRITERIA_NORMAL );
	}
}

bool CNPC_Human_Assassin::ShouldPlayIdleSound()
{
	if ( ( m_NPCState == NPC_STATE_IDLE || m_NPCState == NPC_STATE_ALERT || m_NPCState == NPC_STATE_COMBAT ) &&
		random->RandomInt( 0, 99 ) == 0 && !HasSpawnFlags( SF_NPC_GAG ) )
	{
		return true;
	}

	return false;
}

bool CNPC_Human_Assassin::IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const
{
	const float MAX_JUMP_RISE = sk_human_assassin_jump_rise.GetFloat();
	const float MAX_JUMP_DISTANCE = sk_human_assassin_jump_distance.GetFloat();
	const float MAX_JUMP_DROP = sk_human_assassin_jump_drop.GetFloat();

	return BaseClass::IsJumpLegal( startPos, apex, endPos, MAX_JUMP_RISE, MAX_JUMP_DROP, MAX_JUMP_DISTANCE );
}

float CNPC_Human_Assassin::GetMaxJumpSpeed() const
{
	return BaseClass::GetMaxJumpSpeed();
}

float CNPC_Human_Assassin::GetJumpGravity() const
{
	return 2.0f;
}

void CNPC_Human_Assassin::OnRangeAttack1()
{
	float flDecloakTime = sk_human_assassin_decloak_shoot.GetFloat();
	if ( flDecloakTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() >= 3 ) )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 1 );
			WRITE_FLOAT( flDecloakTime );
		MessageEnd();
	}

	BaseClass::OnRangeAttack1();
}

void CNPC_Human_Assassin::OnUpdateShotRegulator()
{
	GetShotRegulator()->SetBurstInterval( sk_human_assassin_pistol_burstinterval.GetFloat(), sk_human_assassin_pistol_burstinterval.GetFloat() );
	GetShotRegulator()->SetBurstShotCountRange( sk_human_assassin_pistol_burstcount.GetFloat(), sk_human_assassin_pistol_burstcount.GetFloat() );
	GetShotRegulator()->SetRestInterval( sk_human_assassin_pistol_restinterval.GetFloat(), sk_human_assassin_pistol_restinterval.GetFloat() );
}

int CNPC_Human_Assassin::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( flDist > sk_human_assassin_melee_range.GetFloat() )
		return COND_NONE;

	if ( flDot < 0.7 )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

bool CNPC_Human_Assassin::CreateBehaviors()
{
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FragEvadeBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Assassin )	// base CAI_BaseActor
	DEFINE_FIELD( m_bFireRight, FIELD_BOOLEAN ),	// +0x117c
	DEFINE_FIELD( m_flFlipTime, FIELD_FLOAT ),	// +0x1184
	DEFINE_FIELD( m_vFlipSpot, FIELD_VECTOR ),	// +0x1188
	DEFINE_FIELD( m_vFlipVelocity, FIELD_VECTOR ),	// +0x1194
	DEFINE_FIELD( m_pSecondWeapon, FIELD_EHANDLE ),	// +0x1180
	DEFINE_FIELD( m_pEyeTrail1, FIELD_CLASSPTR ),	// +0x11a0
	DEFINE_FIELD( m_pEyeTrail2, FIELD_CLASSPTR ),	// +0x11a4
	DEFINE_EMBEDDED( m_Sentences ),	// +0x11a8 td=CAI_SentenceBase
END_DATADESC()

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_assassin, CNPC_Human_Assassin )

	DECLARE_CONDITION( COND_ASSASSIN_FORCE_FLIP )

	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_LOW )
	DECLARE_ANIMEVENT( AE_PISTOL_FIRE_RIGHT )
	DECLARE_ANIMEVENT( AE_PISTOL_FIRE_LEFT )

	DECLARE_TASK( TASK_HUMAN_ASSASSIN_FIND_FLIP )

	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_JUMP )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_GLIDE )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_LAND )

	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_FORCE_FLIP,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE						SCHEDULE:SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY"
		"		TASK_HUMAN_ASSASSIN_FIND_FLIP				0	"
		"	Interrupts	"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT							0.1"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_ASSASSIN_FLANK_ENEMY"
		"		TASK_FIND_COVER_FROM_ENEMY			0"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"		TASK_REMEMBER						MEMORY:INCOVER"
		"		TASK_FACE_ENEMY						0	"
		"	Interrupts	COND_CAN_MELEE_ATTACK1	COND_NEW_ENEMY	COND_HEAR_DANGER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_FLANK_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_ASSASSIN_RUN_RANDOM"
		"		TASK_SET_TOLERANCE_DISTANCE				48"
		"		TASK_SET_ROUTE_SEARCH_TIME				1"
		"		TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS	30"
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_RUN_RANDOM,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_RANGE_ATTACK1"
		"		TASK_SET_TOLERANCE_DISTANCE				48"
		"		TASK_SET_ROUTE_SEARCH_TIME				1"
		"		TASK_GET_PATH_TO_RANDOM_NODE			128"
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_RANGE_ATTACK1"
	)

AI_END_CUSTOM_NPC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Human_Assassin, DT_NPC_Human_Assassin )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_human_assassin, CNPC_Human_Assassin );	// sizeof 4544




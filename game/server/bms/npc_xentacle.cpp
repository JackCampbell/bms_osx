//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Xen tentacle that hides, strikes at targets and reacts to noise
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_motor.h"
#include "ai_memory.h"
#include "soundent.h"
#include "npcevent.h"
#include "activitylist.h"
#include "eventlist.h"
#include "vstdlib/random.h"
#include "saverestore_utlvector.h"
#include "npc_tentacle.h"
#include "npc_classify_bms.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern int AE_TENTACLE_STRIKE;
extern int AE_TENTACLE_TAP;

#define XENTACLE_MODEL			"models/xenians/xentacle.mdl"
#define XENTACLE_ALERT_SOUND	"npc_sounds_xentacle.Alert"
#define XENTACLE_SING_SOUND		"npc_sounds_xentacle.Sing"
#define XENTACLE_SWOOSH_SOUND	"npc_sounds_xentacle.Swoosh"

#define XENTACLE_NUM_TARGETS	16

class CNPC_Xentacle : public CNPC_Tentacle
{
	DECLARE_CLASS( CNPC_Xentacle, CNPC_Tentacle );

public:
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Activate( void );

	virtual int		GetSoundInterests( void );
	virtual float	HearingSensitivity( void );
	virtual bool	QueryHearSound( CSound *pSound );

	virtual int		OnTakeDamage( const CTakeDamageInfo &info );

	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual int		SelectSchedule( void );
	virtual int		SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );

	virtual float	GetZFromLevel( int iLevel ) const;

	void			InputBecomeAwareOf( inputdata_t &inputdata );
	void			InputStopBeingAwareOf( inputdata_t &inputdata );
	void			InputScriptedAttack( inputdata_t &inputdata );

	Vector			CaclulateIdealPositionForTarget( const Vector &vecTarget, int iLevel );
	void			UpdateIdealPosition( void );
	bool			IsInIdealPosition( void ) const;
	bool			EvaluateNoisePosition( const Vector &vecNoise ) const;

private:
	enum
	{
		SCHED_XENTACLE_IDLE = NEXT_SCHEDULE,
		SCHED_XENTACLE_BORED,
		SCHED_XENTACLE_SCRIPTED_ATTACK,
		SCHED_XENTACLE_REACT_TO_NOISE,
		SCHED_XENTACLE_REACT_TO_DAMAGE,
	};

	enum
	{
		TASK_XENTACLE_EVALUATE_NOISE_POSITION = NEXT_TASK,
		TASK_XENTACLE_SELECT_RANDOM_TARGET,
		TASK_XENTACLE_FACE_TARGET,
		TASK_XENTACLE_STRIKE_TARGET,
		TASK_XENTACLE_TAP_TARGET,
		TASK_XENTACLE_HIDE,
		TASK_XENTACLE_SHOW,
	};

	enum
	{
		COND_WANT_SCRIPTED_ATTACK = LAST_SHARED_CONDITION + 1,
		COND_HEAVILY_DAMAGED,
	};

	CUtlVector< EHANDLE >	m_potentialPreyList;
	float			m_flNextBoredTime;
	float			m_flNextDamageCheckTime;
	Vector			m_vecIdealPosition;
	Vector			m_vecInitialOrigin;
	string_t		m_iszTargetNames[XENTACLE_NUM_TARGETS];
	CUtlVector< EHANDLE >	m_targetsList;
};

LINK_ENTITY_TO_CLASS( npc_xentacle, CNPC_Xentacle );

BEGIN_DATADESC( CNPC_Xentacle )
	DEFINE_UTLVECTOR( m_potentialPreyList, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextBoredTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextDamageCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecIdealPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecInitialOrigin, FIELD_VECTOR ),
	DEFINE_INPUTFUNC( FIELD_STRING, "BecomeAwareOf", InputBecomeAwareOf ),
	DEFINE_INPUTFUNC( FIELD_STRING, "StopBeingAwareOf", InputStopBeingAwareOf ),
	DEFINE_INPUTFUNC( FIELD_STRING, "ScriptedAttack", InputScriptedAttack ),
	DEFINE_KEYFIELD( m_iszTargetNames[0], FIELD_STRING, "target01" ),
	DEFINE_KEYFIELD( m_iszTargetNames[1], FIELD_STRING, "target02" ),
	DEFINE_KEYFIELD( m_iszTargetNames[2], FIELD_STRING, "target03" ),
	DEFINE_KEYFIELD( m_iszTargetNames[3], FIELD_STRING, "target04" ),
	DEFINE_KEYFIELD( m_iszTargetNames[4], FIELD_STRING, "target05" ),
	DEFINE_KEYFIELD( m_iszTargetNames[5], FIELD_STRING, "target06" ),
	DEFINE_KEYFIELD( m_iszTargetNames[6], FIELD_STRING, "target07" ),
	DEFINE_KEYFIELD( m_iszTargetNames[7], FIELD_STRING, "target08" ),
	DEFINE_KEYFIELD( m_iszTargetNames[8], FIELD_STRING, "target09" ),
	DEFINE_KEYFIELD( m_iszTargetNames[9], FIELD_STRING, "target10" ),
	DEFINE_KEYFIELD( m_iszTargetNames[10], FIELD_STRING, "target11" ),
	DEFINE_KEYFIELD( m_iszTargetNames[11], FIELD_STRING, "target12" ),
	DEFINE_KEYFIELD( m_iszTargetNames[12], FIELD_STRING, "target13" ),
	DEFINE_KEYFIELD( m_iszTargetNames[13], FIELD_STRING, "target14" ),
	DEFINE_KEYFIELD( m_iszTargetNames[14], FIELD_STRING, "target15" ),
	DEFINE_KEYFIELD( m_iszTargetNames[15], FIELD_STRING, "target16" ),
	DEFINE_UTLVECTOR( m_targetsList, FIELD_EHANDLE ),
END_DATADESC()

float CNPC_Xentacle::GetZFromLevel( int iLevel ) const
{
	switch ( iLevel )
	{
	case 0:
		return 32.0f;
	case 1:
		return 216.0f;
	case 2:
		return 408.0f;
	}

	return 600.0f;
}

float CNPC_Xentacle::HearingSensitivity( void )
{
	return 16.0f;
}

int CNPC_Xentacle::SelectSchedule( void )
{
	if ( HasCondition( COND_WANT_SCRIPTED_ATTACK ) )
		return SCHED_XENTACLE_SCRIPTED_ATTACK;

	if ( HasCondition( COND_HEAVILY_DAMAGED ) )
		return SCHED_XENTACLE_REACT_TO_DAMAGE;

	if ( HasCondition( COND_HEAR_PLAYER ) || HasCondition( COND_HEAR_DANGER ) || HasCondition( COND_HEAR_COMBAT ) || HasCondition( COND_HEAR_WORLD ) )
		return SCHED_XENTACLE_REACT_TO_NOISE;

	return ( gpGlobals->curtime > m_flNextBoredTime ) ? SCHED_XENTACLE_BORED : SCHED_XENTACLE_IDLE;
}

int CNPC_Xentacle::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	return SCHED_XENTACLE_IDLE;
}

int CNPC_Xentacle::GetSoundInterests( void )
{
	return BaseClass::GetSoundInterests() | ALL_SCENTS;
}

bool CNPC_Xentacle::QueryHearSound( CSound *pSound )
{
	CBaseEntity *pOwner = pSound->m_hOwner;
	if ( !pOwner )
		return BaseClass::QueryHearSound( pSound );

	if ( ( pSound->SoundType() & SOUND_PLAYER ) && ( pOwner->GetFlags() & FL_DUCKING ) )
		return false;

	for ( int i = 0; i < m_potentialPreyList.Count(); i++ )
	{
		if ( m_potentialPreyList[i] == pOwner )
			return BaseClass::QueryHearSound( pSound );
	}

	return false;
}

void CNPC_Xentacle::Precache( void )
{
	PrecacheModel( XENTACLE_MODEL );
	PrecacheScriptSound( XENTACLE_ALERT_SOUND );
	PrecacheScriptSound( XENTACLE_SING_SOUND );
	PrecacheScriptSound( XENTACLE_SWOOSH_SOUND );

	BaseClass::Precache();
}

void CNPC_Xentacle::Spawn( void )
{
	BaseClass::Spawn();

	SetModel( XENTACLE_MODEL );
	SetMoveType( MOVETYPE_NOCLIP );

	m_flNextBoredTime = gpGlobals->curtime + RandomFloat( 5.0f, 15.0f );
	m_flNextDamageCheckTime = gpGlobals->curtime + 0.35f;

	m_vecInitialOrigin = GetAbsOrigin();
	m_vSavePosition.Invalidate();
}

int CNPC_Xentacle::OnTakeDamage( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo = info;

	if ( !IsCurSchedule( SCHED_XENTACLE_REACT_TO_DAMAGE ) )
	{
		if ( info.GetDamageType() & ( DMG_CRUSH | DMG_BLAST | DMG_SHOCK | DMG_ENERGYBEAM | DMG_ALWAYSGIB ) )
		{
			if ( gpGlobals->curtime > m_flNextDamageCheckTime )
			{
				m_flNextDamageCheckTime = gpGlobals->curtime + 0.35f;
				SetCondition( COND_HEAVILY_DAMAGED );
			}
		}
	}

	if ( m_iHealth - info.GetDamage() <= 0 )
	{
		m_iHealth = 9999;
		newInfo.SetDamage( 0 );
		newInfo.SetDamageCustom( 0 );
	}

	return BaseClass::OnTakeDamage( newInfo );
}

void CNPC_Xentacle::HandleAnimEvent( animevent_t *pEvent )
{
	BaseClass::HandleAnimEvent( pEvent );
}

void CNPC_Xentacle::InputStopBeingAwareOf( inputdata_t &inputdata )
{
}

Vector CNPC_Xentacle::CaclulateIdealPositionForTarget( const Vector &vecTarget, int iLevel )
{
	return vecTarget;
}

void CNPC_Xentacle::UpdateIdealPosition( void )
{
}

void CNPC_Xentacle::RunTask( const Task_t *pTask )
{
	BaseClass::RunTask( pTask );
}

bool CNPC_Xentacle::IsInIdealPosition( void ) const
{
	return ( m_vecIdealPosition - GetAbsOrigin() ).LengthSqr() < 16.0f;
}

bool CNPC_Xentacle::EvaluateNoisePosition( const Vector &vecNoise ) const
{
	return false;
}

void CNPC_Xentacle::InputScriptedAttack( inputdata_t &inputdata )
{
}

void CNPC_Xentacle::StartTask( const Task_t *pTask )
{
	BaseClass::StartTask( pTask );
}

void CNPC_Xentacle::InputBecomeAwareOf( inputdata_t &inputdata )
{
}

void CNPC_Xentacle::Activate( void )
{
	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
// Schedules
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_xentacle, CNPC_Xentacle )

	DECLARE_CONDITION( COND_WANT_SCRIPTED_ATTACK )
	DECLARE_CONDITION( COND_HEAVILY_DAMAGED )

	DECLARE_TASK( TASK_XENTACLE_EVALUATE_NOISE_POSITION )
	DECLARE_TASK( TASK_XENTACLE_SELECT_RANDOM_TARGET )
	DECLARE_TASK( TASK_XENTACLE_FACE_TARGET )
	DECLARE_TASK( TASK_XENTACLE_STRIKE_TARGET )
	DECLARE_TASK( TASK_XENTACLE_TAP_TARGET )
	DECLARE_TASK( TASK_XENTACLE_HIDE )
	DECLARE_TASK( TASK_XENTACLE_SHOW )

	DEFINE_SCHEDULE
	(
		SCHED_XENTACLE_IDLE,

		"	Tasks"
		"		TASK_TENTACLE_IDLE					0"
		"	Interrupts"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_WORLD"
		"		COND_WANT_SCRIPTED_ATTACK"
		"		COND_HEAVILY_DAMAGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTACLE_BORED,

		"	Tasks"
		"		TASK_XENTACLE_SELECT_RANDOM_TARGET	0"
		"		TASK_XENTACLE_FACE_TARGET			0"
		"		TASK_XENTACLE_STRIKE_TARGET			0"
		"		TASK_WAIT_RANDOM					0.5"
		"		TASK_XENTACLE_TAP_TARGET			0"
		"		TASK_XENTACLE_TAP_TARGET			0"
		"		TASK_WAIT_RANDOM					0.25"
		"		TASK_XENTACLE_TAP_TARGET			0"
		"		TASK_WAIT_RANDOM					0.125"
		"	Interrupts"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_WORLD"
		"		COND_WANT_SCRIPTED_ATTACK"
		"		COND_HEAVILY_DAMAGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTACLE_REACT_TO_NOISE,

		"	Tasks"
		"		TASK_XENTACLE_EVALUATE_NOISE_POSITION	0"
		"		TASK_XENTACLE_FACE_TARGET				0"
		"		TASK_XENTACLE_STRIKE_TARGET				0"
		"		TASK_WAIT_RANDOM						0.125"
		"	Interrupts"
		"		COND_WANT_SCRIPTED_ATTACK"
		"		COND_HEAVILY_DAMAGED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTACLE_REACT_TO_DAMAGE,

		"	Tasks"
		"		TASK_XENTACLE_HIDE					0"
		"		TASK_WAIT							5.0"
		"		TASK_XENTACLE_SHOW					0"
		"		TASK_WAIT_RANDOM					0.125"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_XENTACLE_SCRIPTED_ATTACK,

		"	Tasks"
		"		TASK_XENTACLE_FACE_TARGET			0"
		"		TASK_XENTACLE_STRIKE_TARGET			0"
		"		TASK_WAIT_RANDOM					0.125"
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()

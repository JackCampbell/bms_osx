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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// How it differs from npc_tentacle:
// - It hears only entities added with the BecomeAwareOf input, plus sounds with no owner. A map must add the player.
// - It slides through the world to stand 320 units from what it hits, but only hits spots 240 to 400 units from
//   where it was placed and 0 to 600 units above that.
// - When bored it hits one of the entities named in the keys target01 to target16.
// - It can't be killed, but blast, crush, shock and energy damage makes it hide for 5 s.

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

	virtual bool	ShouldAttractAutoAim( CBaseEntity *pAimingEnt ) { return false; }

	void			InputBecomeAwareOf( inputdata_t &inputdata );
	void			InputStopBeingAwareOf( inputdata_t &inputdata );
	void			InputScriptedAttack( inputdata_t &inputdata );

	void			CaclulateIdealPositionForTarget( const Vector &vecTarget, int iLevel );
	void			UpdateIdealPosition( void );
	bool			IsInIdealPosition( void ) const;
	Vector			EvaluateNoisePosition( const Vector &vecNoise ) const;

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
		TASK_XENTACLE_SELECT_RANDOM_TARGET = NEXT_TASK,
		TASK_XENTACLE_EVALUATE_NOISE_POSITION,
		TASK_XENTACLE_FACE_TARGET,
		TASK_XENTACLE_STRIKE_TARGET,
		TASK_XENTACLE_TAP_TARGET,
		TASK_XENTACLE_HIDE,
		TASK_XENTACLE_SHOW,
	};

	enum
	{
		COND_WANT_SCRIPTED_ATTACK = LAST_SHARED_CONDITION,
		COND_HEAVILY_DAMAGED,
	};

	CUtlVector< EHANDLE >	m_potentialPreyList;		// What it can hear
	float			m_flNextBoredTime;
	float			m_flNextDamageCheckTime;
	Vector			m_vecIdealPosition;
	Vector			m_vecInitialOrigin;
	string_t		m_iszTargetNames[XENTACLE_NUM_TARGETS];
	CUtlVector< EHANDLE >	m_targetsList;				// Every entity named by target01 to target16
};

#line 108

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
	// Hears sounds from 16 times their normal distance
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

	if ( gpGlobals->curtime > m_flNextBoredTime )
		return SCHED_XENTACLE_BORED;

	return SCHED_XENTACLE_IDLE;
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
	if ( pSound->m_hOwner )
	{
		if ( pSound->IsSoundType( SOUND_PLAYER ) && ( pSound->m_hOwner->GetFlags() & FL_DUCKING ) )
			return false;

		if ( m_potentialPreyList.Find( pSound->m_hOwner ) == m_potentialPreyList.InvalidIndex() )
			return false;
	}

	return BaseClass::QueryHearSound( pSound );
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

	// Bored after 5 to 15 s without hitting anything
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
		// Only the type counts, not the amount. Bullets never make it hide.
		if ( info.GetDamageType() & ( DMG_CRUSH | DMG_BLAST | DMG_SHOCK | DMG_ENERGYBEAM | DMG_ALWAYSGIB ) )
		{
			if ( gpGlobals->curtime > m_flNextDamageCheckTime )
			{
				m_flNextDamageCheckTime = gpGlobals->curtime + 0.35f;
				SetCondition( COND_HEAVILY_DAMAGED );
			}
		}
	}

	// Would die: heal instead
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
	int nEvent = pEvent->Event();
	if ( nEvent == AE_TENTACLE_STRIKE || nEvent == AE_TENTACLE_TAP )
	{
		Vector vecTip;
		if ( GetAttachment( "Tip", vecTip ) )
		{
			// Tap 50 damage within 128 units, strike 100 within 192. Only when the tip is near a floor.
			float flDamage = ( nEvent == AE_TENTACLE_TAP ) ? 50.0f : 100.0f;
			float flRadius = ( nEvent == AE_TENTACLE_TAP ) ? 128.0f : 192.0f;

			CTraceFilterWorldAndPropsOnly filter;
			trace_t tr;
			UTIL_TraceLine( vecTip + Vector( 0, 0, 32 ), vecTip + Vector( 0, 0, -64 ), MASK_SOLID_BRUSHONLY, &filter, &tr );

			if ( tr.fraction < 1.0f )
			{
				UTIL_ImpactTrace( &tr, 1337.0f, DMG_CRUSH | DMG_SLASH | DMG_BLAST | DMG_ALWAYSGIB );
				UTIL_ScreenShake( tr.endpos, 5.0f, 4.0f, 1.0f, 256.0f, SHAKE_START );

				RadiusDamage( CTakeDamageInfo( this, this, flDamage, DMG_CRUSH | DMG_SLASH | DMG_BLAST | DMG_ALWAYSGIB ), tr.endpos, flRadius, CLASS_NONE, this );

				CSoundEnt::InsertSound( SOUND_COMBAT | SOUND_DANGER | SOUND_CONTEXT_EXPLOSION, tr.endpos, 768, 0.25f, this );
			}
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

void CNPC_Xentacle::InputStopBeingAwareOf( inputdata_t &inputdata )
{
	const char *pszName = inputdata.value.String();
	CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, pszName, this, inputdata.pActivator, inputdata.pCaller );
	if ( pEntity )
	{
		m_potentialPreyList.FindAndRemove( pEntity );
	}
}

void CNPC_Xentacle::CaclulateIdealPositionForTarget( const Vector &vecTarget, int iLevel )
{
	Vector vecDir = GetAbsOrigin() - vecTarget;
	vecDir.z = 0.0f;

	// It moves its base here, through walls if needed (noclip)
	m_vecIdealPosition = vecTarget + vecDir.Normalized() * 320.0f;
	m_vecIdealPosition.z = vecTarget.z - GetZFromLevel( iLevel );
}

void CNPC_Xentacle::UpdateIdealPosition( void )
{
	if ( IsInIdealPosition() )
	{
		SetAbsVelocity( vec3_origin );
		return;
	}

	Vector vecDelta = m_vecIdealPosition - GetAbsOrigin();
	float flSpeed = MAX( vecDelta.Length() * 4.0f, 16.0f );
	SetAbsVelocity( vecDelta.Normalized() * flSpeed );
}

void CNPC_Xentacle::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XENTACLE_STRIKE_TARGET:
	case TASK_XENTACLE_TAP_TARGET:
		if ( IsActivityFinished() )
		{
			m_flNextBoredTime = gpGlobals->curtime + RandomFloat( 5.0f, 15.0f );
			TaskComplete();
		}
		break;

	case TASK_XENTACLE_FACE_TARGET:
	case TASK_XENTACLE_HIDE:
	case TASK_XENTACLE_SHOW:
		{
#ifdef _MSC_VER
			float flYaw = GetLocalAngles().y;
			float flYawDiff = AngleDiff( flYaw, GetMotor()->GetIdealYaw() );
			UpdateIdealPosition();
			float flYawScale = Lerp( fabs( flYawDiff ) / 180.0f, 0.25f, 1.0f );
#else
			float flYawDiff = AngleDiff( GetLocalAngles().y, GetMotor()->GetIdealYaw() );
			UpdateIdealPosition();
			float flYawScale = fabs( flYawDiff ) / 240.0f + 0.25f;
#endif
			GetMotor()->SetYawSpeed( flYawScale * 33.75f );
			GetMotor()->UpdateYaw();

			if ( IsActivityFinished() && FacingIdeal() && IsInIdealPosition() )
			{
				TaskComplete();
			}
		}
		break;

	case TASK_TENTACLE_IDLE:
		if ( gpGlobals->curtime > m_flNextSong )
		{
			if ( !HasSpawnFlags( SF_NPC_GAG ) )
			{
				EmitSound( XENTACLE_SING_SOUND );
			}
			m_flNextSong = gpGlobals->curtime + RandomFloat( 5.0f, 10.0f );
		}

		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

bool CNPC_Xentacle::IsInIdealPosition( void ) const
{
	return ( m_vecIdealPosition - GetAbsOrigin() ).LengthSqr() < 16.0f;
}

Vector CNPC_Xentacle::EvaluateNoisePosition( const Vector &vecNoise ) const
{
	// Pulls the spot into the ring it can reach, then drops it to a floor at most 128 units below.
	// An invalid result means it can't hit there and the attack is dropped.
	Vector vecResult( VEC_T_NAN, VEC_T_NAN, VEC_T_NAN );

	if ( vecNoise.IsValid() )
	{
#ifdef _MSC_VER
		Vector vecStart = vecNoise;
		Vector vecDelta = vecNoise - m_vecInitialOrigin;
		vecDelta.z = 0.0f;

		CTraceFilterWorldAndPropsOnly filter;

		float flDist = vecDelta.Length();

		if ( flDist < 240.0f )
		{
			vecStart = m_vecInitialOrigin + vecDelta.Normalized() * 240.0f;
			vecStart.z = vecNoise.z;
		}

		if ( flDist > 400.0f )
		{
			vecStart = m_vecInitialOrigin + vecDelta.Normalized() * 400.0f;
			vecStart.z = vecNoise.z;
		}
#else
		CTraceFilterWorldAndPropsOnly filter;
		Vector vecStart = vecNoise;
		Vector vecDelta = vecStart - m_vecInitialOrigin;
		vecDelta.z = 0.0f;
		float flDist = vecDelta.Length();

		if ( flDist < 240.0f )
		{
			Vector vecDir = vecDelta.Normalized();
			vecStart.x = m_vecInitialOrigin.x + vecDir.x * 240.0f;
			vecStart.y = m_vecInitialOrigin.y + vecDir.y * 240.0f;
		}

		if ( flDist > 400.0f )
		{
			Vector vecDir = vecDelta.Normalized();
			vecStart.x = m_vecInitialOrigin.x + vecDir.x * 400.0f;
			vecStart.y = m_vecInitialOrigin.y + vecDir.y * 400.0f;
		}
#endif

		trace_t tr;
		UTIL_TraceLine( vecStart, vecStart - Vector( 0, 0, 128 ), MASK_SOLID_BRUSHONLY, &filter, &tr );

		if ( tr.fraction < 1.0f )
		{
			vecResult = tr.endpos;

			if ( vecResult.z - m_vecInitialOrigin.z < 0.0f )
			{
				vecResult.Invalidate();
			}

			if ( vecResult.z - m_vecInitialOrigin.z > 600.0f )
			{
				vecResult.Invalidate();
			}
			return vecResult;
		}
	}

	return vecResult;
}

void CNPC_Xentacle::InputScriptedAttack( inputdata_t &inputdata )
{
	const char *pszName = inputdata.value.String();
	CBaseEntity *pTarget = gEntList.FindEntityByName( NULL, pszName, this, inputdata.pActivator, inputdata.pCaller );
	if ( pTarget )
	{
		Vector vecPosition = EvaluateNoisePosition( pTarget->GetAbsOrigin() );
		if ( vecPosition.IsValid() )
		{
			m_vSavePosition = vecPosition;
			SetCondition( COND_WANT_SCRIPTED_ATTACK );
		}
	}
}

void CNPC_Xentacle::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_XENTACLE_EVALUATE_NOISE_POSITION:
		{
			m_vSavePosition.Invalidate();
			CSound *pSound = GetBestSound();
			if ( !pSound )
			{
				TaskFail( FAIL_BAD_POSITION );
				break;
			}

			// Footsteps and gunfire: hit the sound itself. Anything else: hit the mapper target nearest to the sound.
			if ( pSound->IsSoundType( SOUND_PLAYER ) || pSound->IsSoundType( SOUND_COMBAT ) )
			{
				m_vSavePosition = EvaluateNoisePosition( pSound->GetSoundReactOrigin() );
			}
			else
			{
				Vector vecClosest( VEC_T_NAN, VEC_T_NAN, VEC_T_NAN );
				float flClosest = FLT_MAX;
				for ( int i = 0; i < m_targetsList.Count(); i++ )
				{
					CBaseEntity *pTarget = m_targetsList[i];
					if ( pTarget )
					{
						Vector vecTarget = pTarget->GetAbsOrigin();
						float flDist = ( pSound->GetSoundReactOrigin() - vecTarget ).Length();
						if ( flDist < flClosest )
						{
							flClosest = flDist;
							vecClosest = vecTarget;
						}
					}
				}
				m_vSavePosition = EvaluateNoisePosition( vecClosest );
			}

			if ( !m_vSavePosition.IsValid() )
				TaskFail( FAIL_BAD_POSITION );
			else
				TaskComplete();
		}
		break;

	case TASK_XENTACLE_SELECT_RANDOM_TARGET:
		{
			m_vSavePosition.Invalidate();
			if ( m_targetsList.Count() )
			{
				CBaseEntity *pTarget = m_targetsList[ RandomInt( 0, m_targetsList.Count() - 1 ) ];
				if ( pTarget )
				{
					m_vSavePosition = EvaluateNoisePosition( pTarget->GetAbsOrigin() );
					if ( !m_vSavePosition.IsValid() )
						TaskFail( FAIL_BAD_POSITION );
					else
						TaskComplete();
				}
				else
				{
					TaskFail( FAIL_BAD_POSITION );
				}
			}
			else
			{
				TaskFail( FAIL_BAD_POSITION );
			}
		}
		break;

	case TASK_XENTACLE_FACE_TARGET:
	case TASK_XENTACLE_STRIKE_TARGET:
	case TASK_XENTACLE_TAP_TARGET:
		{
			if ( m_vSavePosition.IsValid() )
			{
				int iLevel = GetLevelFromDeltaZ( m_vSavePosition.z - m_vecInitialOrigin.z );
				const char *pszType = ( pTask->iTask == TASK_XENTACLE_STRIKE_TARGET ) ? "STRIKE" : ( ( pTask->iTask == TASK_XENTACLE_TAP_TARGET ) ? "TAP" : "STATIC" );

				Activity activity = (Activity)GetOrCreateActivityID( UTIL_VarArgs( "ACT_TENTACLE_%s%i", pszType, iLevel ) );
				if ( activity == ACT_INVALID )
				{
					TaskFail( FAIL_BAD_ACTIVITY );
					return;
				}

				ResetActivity();
				SetIdealActivity( activity );

				if ( pTask->iTask == TASK_XENTACLE_FACE_TARGET )
				{
					CaclulateIdealPositionForTarget( m_vSavePosition, iLevel );
					GetMotor()->SetIdealYaw( UTIL_VecToYaw( m_vSavePosition - GetAbsOrigin() ) );

					if ( !HasSpawnFlags( SF_NPC_GAG ) )
					{
						EmitSound( XENTACLE_ALERT_SOUND );
					}
				}

				m_iLevel = iLevel;
			}
			else
			{
				TaskFail( FAIL_BAD_POSITION );
			}
		}
		break;

	case TASK_XENTACLE_HIDE:
	case TASK_XENTACLE_SHOW:
		{
			Activity activity = (Activity)GetOrCreateActivityID( UTIL_VarArgs( "ACT_TENTACLE_%s", ( pTask->iTask == TASK_XENTACLE_HIDE ) ? "DIE" : "RESSURECT" ) );
			if ( activity == ACT_INVALID )
			{
				TaskFail( FAIL_BAD_ACTIVITY );
				return;
			}

			ResetActivity();
			SetIdealActivity( activity );

			m_iLevel = 3;
			m_vecIdealPosition = m_vecInitialOrigin;
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

#line 603

void CNPC_Xentacle::InputBecomeAwareOf( inputdata_t &inputdata )
{
	const char *pszName = inputdata.value.String();
	CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, pszName, this, inputdata.pActivator, inputdata.pCaller );
	if ( !pEntity )
		return;

	if ( m_potentialPreyList.Find( pEntity ) == -1 )
	{
		m_potentialPreyList.AddToTail( pEntity );
	}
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

#line 576
BEGIN_DATADESC( CNPC_Xentacle )
	DEFINE_UTLVECTOR( m_potentialPreyList, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextBoredTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextDamageCheckTime, FIELD_TIME ),
	DEFINE_FIELD( m_vecIdealPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecInitialOrigin, FIELD_VECTOR ),
	// Each input takes one entity name. ScriptedAttack strikes that entity once, if it is in reach.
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

#line 107
LINK_ENTITY_TO_CLASS( npc_xentacle, CNPC_Xentacle );

#line 709

void CNPC_Xentacle::Activate( void )
{
	BaseClass::Activate();

	for ( int i = 0; i < XENTACLE_NUM_TARGETS; i++ )
	{
		if ( m_iszTargetNames[i] == NULL_STRING )
			continue;

		CBaseEntity *pTarget = NULL;
		while ( true )
		{
			pTarget = gEntList.FindEntityByName( pTarget, m_iszTargetNames[i] );
			if ( !pTarget )
				break;

			m_targetsList.AddToTail( pTarget );
		}
	}
}

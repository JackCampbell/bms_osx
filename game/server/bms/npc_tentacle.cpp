//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Xen tentacle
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
#include "studio.h"
#include "vstdlib/random.h"
#include "npc_tentacle.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Too much health to kill. It pays no attention to what it sees: it turns to a sound and hits that spot twice.
// A crouching player's footsteps don't count. With no sound it idles if the player is over 600 units away (height
// ignored), and otherwise keeps hitting the last spot.

int AE_TENTACLE_STRIKE;
// Only npc_xentacle handles this one
int AE_TENTACLE_TAP;

#define TENTACLE_MODEL		"models/xenians/tentacle.mdl"
#define TENTACLE_SING_SOUND	"npc_sounds_tentacle.Sing"

#line 434
AI_BEGIN_CUSTOM_NPC( npc_tentacle, CNPC_Tentacle )

	DECLARE_ANIMEVENT( AE_TENTACLE_STRIKE )
	DECLARE_ANIMEVENT( AE_TENTACLE_TAP )

	DECLARE_TASK( TASK_TENTACLE_ATTACK_SAVEPOSITION )
	DECLARE_TASK( TASK_TENTACLE_RANDOM_SAVEPOSITION )
	DECLARE_TASK( TASK_TENTACLE_IDLE )

	DEFINE_SCHEDULE
	(
		SCHED_TENTACLE_REACT_TO_SOUND,

		"	Tasks"
		"		TASK_STORE_BESTSOUND_IN_SAVEPOSITION	0"
		"		TASK_WAIT_RANDOM						0.25"
		"		TASK_TENTACLE_ATTACK_SAVEPOSITION		0"
		"		TASK_WAIT_RANDOM						0.25"
		"		TASK_TENTACLE_ATTACK_SAVEPOSITION		0"
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		// Not random: it never picks a new position, so it hits the last one again
		SCHED_TENTACLE_ATTACK_RANDOM,

		"	Tasks"
		"		TASK_WAIT_RANDOM                      0.25"
		"		TASK_TENTACLE_ATTACK_SAVEPOSITION     0"
		"	Interrupts"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_WORLD"
	)

	DEFINE_SCHEDULE
	(
		SCHED_TENTACLE_IDLE,

		"	Tasks"
		"		TASK_TENTACLE_IDLE			0"
		"	Interrupts"
		"		COND_HEAR_DANGER"
		"		COND_HEAR_COMBAT"
		"		COND_HEAR_PLAYER"
		"		COND_HEAR_WORLD"
	)

AI_END_CUSTOM_NPC()

#line 31

BEGIN_DATADESC( CNPC_Tentacle )
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
	DEFINE_FIELD( m_flInitialYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextLevelChange, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextSong, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextSweep, FIELD_FLOAT ),
	DEFINE_FIELD( m_iLevel, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextGrenadeInteruptCheck, FIELD_FLOAT ),
END_DATADESC()

#line 30
LINK_ENTITY_TO_CLASS( npc_tentacle, CNPC_Tentacle );
#line 42

Class_T CNPC_Tentacle::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}

int CNPC_Tentacle::GetSoundInterests( void )
{
	return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_CONTEXT_PLAYER_VEHICLE;
}

float CNPC_Tentacle::HearingSensitivity( void )
{
	// Hears sounds from four times their normal distance
	return 4.0f;
}

float CNPC_Tentacle::MaxYawSpeed( void )
{
	return 15.0f;
}

Vector CNPC_Tentacle::BodyTarget( const Vector &posSrc, bool bNoisy )
{
	return EyePosition();
}

float CNPC_Tentacle::GetZFromLevel( int iLevel ) const
{
	switch ( iLevel )
	{
	case 0:
		return 0.0f;
	case 1:
		return 216.0f;
	case 2:
		return 408.0f;
	}

	return 600.0f;
}

int CNPC_Tentacle::GetLevelFromDeltaZ( float flDeltaZ ) const
{
	if ( flDeltaZ < 216.0f )
		return 0;
	if ( flDeltaZ < 408.0f )
		return 1;
	if ( flDeltaZ < 600.0f )
		return 2;

	return 3;
}

float CNPC_Tentacle::VecToYaw( const Vector &vecDir )
{
	float flYaw;
	if ( vecDir.y != 0 && vecDir.x != 0 )
		flYaw = RAD2DEG( atan2( vecDir.y, vecDir.x ) );
	else
		flYaw = 0;

	return flYaw;
}

int CNPC_Tentacle::SelectSchedule( void )
{
	if ( HasCondition( COND_HEAR_PLAYER ) || HasCondition( COND_HEAR_DANGER ) || HasCondition( COND_HEAR_COMBAT ) || HasCondition( COND_HEAR_WORLD ) )
		return SCHED_TENTACLE_REACT_TO_SOUND;

	CBasePlayer *pPlayer = AI_GetSinglePlayer();
	if ( pPlayer )
	{
		if ( pPlayer->GetAbsOrigin().AsVector2D().DistTo( GetAbsOrigin().AsVector2D() ) > 600.0f )
			return SCHED_TENTACLE_IDLE;

		return SCHED_TENTACLE_ATTACK_RANDOM;
	}

	return SCHED_TENTACLE_IDLE;
}

bool CNPC_Tentacle::CreateVPhysics( void )
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		const char *pBoneNames[MAXSTUDIOBONES];

		int i;
		for ( i = 0; i < GetModelPtr()->numbones(); i++ )
		{
			pBoneNames[i] = GetModelPtr()->pBone( i )->pszName();
		}

		m_BoneFollowerManager.InitBoneFollowers( this, GetModelPtr()->numbones(), pBoneNames );
	}

	return true;
}

bool CNPC_Tentacle::QueryHearSound( CSound *pSound )
{
	if ( pSound->SoundContext() & 0x40000000 )
		return false;

	if ( pSound->IsSoundType( SOUND_COMBAT ) || pSound->IsSoundType( SOUND_DANGER ) )
	{
		// Ignores gunfire and danger caused by things it fears
		if ( IRelationType( pSound->m_hOwner ) == D_FR )
			return false;
	}

	// Crouching keeps the player safe
	if ( pSound->IsSoundType( SOUND_PLAYER ) && pSound->m_hOwner && ( pSound->m_hOwner->GetFlags() & FL_DUCKING ) )
		return false;

	// Ignores other tentacles of the same class
	if ( pSound->m_hOwner && pSound->m_hOwner->ClassMatches( m_iClassname ) )
		return false;

	return BaseClass::QueryHearSound( pSound );
}

Vector CNPC_Tentacle::EyePosition( void )
{
	Vector vecEye;
	if ( GetAttachment( "Eye", vecEye ) )
		return vecEye;

	return BaseClass::EyePosition();
}

void CNPC_Tentacle::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_TENTACLE_STRIKE )
	{
		Vector vecTip;
		if ( !GetAttachment( "Tip", vecTip ) )
			return;

#ifdef _MSC_VER
		const Vector &vecOrigin = GetAbsOrigin();
		Vector vecDir( vecOrigin.x - vecTip.x, vecOrigin.y - vecTip.y, 0.0f );
		VectorNormalize( vecDir );

		Vector vecPos = vecTip;
		vecPos.z += 16.0f;
		vecPos += vecDir * 32.0f;
#else
		Vector vecDir = GetAbsOrigin() - vecTip;
		vecDir.z = 0;
		VectorNormalize( vecDir );

		Vector vecPos;
		vecPos.z = vecTip.z + 16.0f;
		vecPos.x = vecTip.x + vecDir.x * 32.0f;
		vecPos.y = vecTip.y + vecDir.y * 32.0f;
#endif

		UTIL_ScreenShake( vecPos, 5.0f, 4.0f, 1.0f, 180.0f, SHAKE_START );

		// 100 damage at the centre, falling to 0 at 90 units. Hits everyone, other aliens too.
		RadiusDamage( CTakeDamageInfo( this, this, 100.0f, DMG_CRUSH | DMG_ALWAYSGIB ), vecPos, 90.0f, CLASS_NONE, this );

		if ( m_debugOverlays & OVERLAY_NPC_SELECTED_BIT )
		{
			QAngle angles;
			VectorAngles( Vector( 0, 0, 1 ), angles );
			NDebugOverlay::Circle( vecPos, angles, 45.0f, 255, 0, 0, 255, false, 1.0f );
			NDebugOverlay::Box( vecPos, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ), 255, 0, 0, 255, 1.0f );
		}
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

void CNPC_Tentacle::Precache( void )
{
	PrecacheModel( TENTACLE_MODEL );
	PrecacheScriptSound( TENTACLE_SING_SOUND );

	BaseClass::Precache();
}

void CNPC_Tentacle::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	SetModel( TENTACLE_MODEL );
	SetMoveType( MOVETYPE_NONE );
	AddSolidFlags( FSOLID_FORCE_WORLD_ALIGNED );
	SetSolid( SOLID_VPHYSICS );
	SetBoneCacheFlags( BCF_NO_ANIMATION_SKIP );
	SetBloodColor( BLOOD_COLOR_GREEN );

	// Far more than any weapon can take off
	m_iHealth = INT_MAX;

	m_flInitialYaw = VecToYaw( BodyDirection2D() );
	m_flMaxYaw = 67.5f;

	m_flNextLevelChange = gpGlobals->curtime + RandomFloat( 5.0f, 15.0f );
	m_flNextSong = gpGlobals->curtime + RandomFloat( 5.0f, 10.0f );
	m_iLevel = RandomInt( 0, 3 );
	m_flNextGrenadeInteruptCheck = gpGlobals->curtime + 2.0f;

	NPCInit();
}

void CNPC_Tentacle::RunAI( void )
{
	m_BoneFollowerManager.UpdateBoneFollowers( this );

	BaseClass::RunAI();
}

void CNPC_Tentacle::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_TENTACLE_ATTACK_SAVEPOSITION:
		GetMotor()->UpdateYaw();
		if ( IsActivityFinished() && FacingIdeal() )
		{
			TaskComplete();
		}
		break;

	case TASK_TENTACLE_IDLE:
		if ( gpGlobals->curtime > m_flNextSong )
		{
			EmitSound( TENTACLE_SING_SOUND );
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

void CNPC_Tentacle::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_STORE_BESTSOUND_IN_SAVEPOSITION:
		m_flNextLevelChange = gpGlobals->curtime + RandomFloat( 10.0f, 15.0f );
		m_flNextGrenadeInteruptCheck = gpGlobals->curtime + 2.0f;
	default:
		BaseClass::StartTask( pTask );
		break;

#ifndef _MSC_VER
	case TASK_TENTACLE_IDLE:
		{
			Activity activity = (Activity)GetOrCreateActivityID( UTIL_VarArgs( "ACT_TENTACLE_IDLE%i", m_iLevel ) );
			if ( activity != ACT_INVALID )
			{
				ResetActivity();
				SetIdealActivity( activity );
			}
			else
			{
				TaskFail( FAIL_BAD_ACTIVITY );
			}
		}
		break;
#endif

	case TASK_TENTACLE_RANDOM_SAVEPOSITION:
		{
			Vector vecForward;
			AngleVectors( QAngle( 0, m_flInitialYaw + RandomFloat( -m_flMaxYaw, m_flMaxYaw ), 0 ), &vecForward );

			if ( gpGlobals->curtime > m_flNextLevelChange )
			{
				CSound *pSound = GetBestSound();
				if ( pSound )
				{
					m_iLevel = GetLevelFromDeltaZ( pSound->GetSoundReactOrigin().z - GetAbsOrigin().z );
					m_iLevel = clamp( m_iLevel + RandomInt( -1, 1 ), 0, 3 );
				}
				else
				{
					m_iLevel = RandomInt( 0, 3 );
				}

				m_flNextLevelChange = gpGlobals->curtime + RandomFloat( 5.0f, 15.0f );
			}

			m_vSavePosition = GetAbsOrigin() + vecForward * 512.0f;
			m_vSavePosition.z += GetZFromLevel( m_iLevel );

			TaskComplete();
		}
		break;

	case TASK_TENTACLE_ATTACK_SAVEPOSITION:
		{
			float flDeltaZ = m_vSavePosition.z - GetAbsOrigin().z;
			float flYaw = AngleDistance( VecToYaw( m_vSavePosition - GetAbsOrigin() ), m_flInitialYaw );
			int iLevel = GetLevelFromDeltaZ( flDeltaZ );

			// One strike animation per height: ACT_TENTACLE_STRIKE0 to 3
			Activity activity = (Activity)GetOrCreateActivityID( UTIL_VarArgs( "ACT_TENTACLE_STRIKE%i", iLevel ) );
			if ( activity != ACT_INVALID )
			{
				ResetActivity();
				SetIdealActivity( activity );

#ifdef _MSC_VER
				GetMotor()->SetIdealYaw( m_flInitialYaw + clamp( flYaw, -m_flMaxYaw, m_flMaxYaw ) );
#else
				GetMotor()->SetIdealYaw( clamp( flYaw, -m_flMaxYaw, m_flMaxYaw ) + m_flInitialYaw );
#endif
				m_iLevel = iLevel;
			}
			else
			{
				TaskFail( FAIL_BAD_ACTIVITY );
			}
		}
		break;

#ifdef _MSC_VER
	case TASK_TENTACLE_IDLE:
		{
			Activity activity = (Activity)GetOrCreateActivityID( UTIL_VarArgs( "ACT_TENTACLE_IDLE%i", m_iLevel ) );
			if ( activity != ACT_INVALID )
			{
				ResetActivity();
				SetIdealActivity( activity );
			}
			else
			{
				TaskFail( FAIL_BAD_ACTIVITY );
			}
		}
		break;
#endif
	}
}

void CNPC_Tentacle::BuildScheduleTestBits( void )
{
	BaseClass::BuildScheduleTestBits();

	if ( IsCurSchedule( SCHED_TENTACLE_REACT_TO_SOUND ) )
	{
		// For 2 s after reacting it can't be distracted, then a grenade sound pulls it away
		if ( gpGlobals->curtime > m_flNextGrenadeInteruptCheck )
			SetCustomInterruptCondition( COND_HEAR_GRENADE );
	}
}

void CNPC_Tentacle::UpdateOnRemove( void )
{
	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

void CNPC_Tentacle::DrawDebugGeometryOverlays( void )
{
	if ( m_debugOverlays & OVERLAY_NPC_SELECTED_BIT )
	{
		Vector vecForward = UTIL_YawToVector( m_flInitialYaw );
		Vector vecLeft;
		Vector vecRight;

		VectorYawRotate( vecForward, m_flMaxYaw, vecLeft );
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + vecLeft * 512.0f, 0, 255, 0, true, 0 );

		VectorYawRotate( vecForward, -m_flMaxYaw, vecRight );
		NDebugOverlay::Line( GetAbsOrigin(), GetAbsOrigin() + vecRight * 512.0f, 0, 255, 0, true, 0 );
	}

	BaseClass::DrawDebugGeometryOverlays();
}

bool CNPC_Tentacle::ShouldAttractAutoAim( CBaseEntity *pAimingEnt )
{
	return false;
}

//-----------------------------------------------------------------------------
// Schedules
//-----------------------------------------------------------------------------
#line 484

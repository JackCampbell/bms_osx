//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_abrams, the HECU M1. Main gun, two miniguns and three health bars (ai_baselandvehicle.cpp has the
//			turret).
//
// Main gun, SCHED_ABRAMS_SUPRESS: turn, wait 0.25 s, reload (0.75 s), fire, wait 2 s, again. The miniguns fire on
// their own from RunAI. The shell itself is in grenade_tank_shell.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_motor.h"
#include "ai_node.h"
#include "ai_baselandvehicle.h"
#include "ai_rotorwash.h"
#include "physics_bone_follower.h"
#include "soundenvelope.h"
#include "shot_manipulator.h"
#include "ammodef.h"
#include "particle_parse.h"
#include "props.h"
#include "npcevent.h"
#include "eventlist.h"
#include "activitylist.h"
#include "bms_shareddefs.h"
#include "bms_basedetenator.h"
#include "vstdlib/random.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ABRAMS_MODEL	"models/props_vehicles/abrams.mdl"

// Most are 0 here, the values are in skill.cfg.
ConVar sk_abrams_maingun_muzzle_damage( "sk_abrams_maingun_muzzle_damage", "0", 0 );	// nothing reads this
ConVar sk_abrams_maingun_muzzle_radius( "sk_abrams_maingun_muzzle_radius", "0", 0 );	// 486. Closer than 0.7 of it, fires without exact aim.
ConVar sk_abrams_maingun_reload_time( "sk_abrams_maingun_reload_time", "0", 0 );
ConVar sk_abrams_maingun_reset_time( "sk_abrams_maingun_reset_time", "0", 0 );
ConVar sk_abrams_maingun_turn_speed_combat( "sk_abrams_maingun_turn_speed_combat", "0", 0 );	// 20 degrees/s
ConVar sk_abrams_maingun_turn_speed_idle( "sk_abrams_maingun_turn_speed_idle", "0", 0 );
ConVar sk_abrams_miniturret_turn_speed( "sk_abrams_miniturret_turn_speed", "0", 0 );	// 2 degrees per think (0.1 s), not per second
ConVar sk_abrams_miniturret_burst_shots( "sk_abrams_miniturret_burst_shots", "0", 0 );	// 30, each is 3 or 4 bullets
ConVar sk_abrams_miniturret_burst_interval( "sk_abrams_miniturret_burst_interval", "0", 0 );	// 0.01, but it can't fire faster than every 0.1 s
ConVar sk_abrams_miniturret_rest_interval( "sk_abrams_miniturret_rest_interval", "0", 0 );	// 5 s between bursts, up to 10% more
ConVar sk_abrams_miniturret_damage( "sk_abrams_miniturret_damage", NULL, 0 );	// 6 per bullet
ConVar sk_abrams_health_stages( "sk_abrams_health_stages", "0", 0 );	// 99, for each of the three health bars
ConVar sk_abrams_body_ground_speed( "sk_abrams_body_ground_speed", "0", 0 );
ConVar sk_abrams_body_turn_speed( "sk_abrams_body_turn_speed", "0", 0 );
ConVar sk_abrams_shell_speed( "sk_abrams_shell_speed", "1200", 0 );	// 2000 units/s

int g_interactionPlayerLaunchedRPG;

static int AE_ABRAMS_FIRE;

//-----------------------------------------------------------------------------
// Motor: tracks, plus the treads sound while moving.
//-----------------------------------------------------------------------------
class CAI_MotorAbramsTracks : public CAI_MotorTracks
{
	DECLARE_CLASS( CAI_MotorAbramsTracks, CAI_MotorTracks );
	DECLARE_DATADESC();

public:
	CAI_MotorAbramsTracks( CAI_BaseNPC *pOuter ) : CAI_MotorTracks( pOuter ) {}

	~CAI_MotorAbramsTracks()
	{
		StopMovingSounds();
	}

	virtual void StopMovingSounds();
	virtual void PlayMovingSounds();

private:
	CSoundPatch *m_pTreadsSP;
};

BEGIN_DATADESC( CAI_MotorAbramsTracks )
	DEFINE_SOUNDPATCH( m_pTreadsSP ),
END_DATADESC()

//-----------------------------------------------------------------------------
class CNPC_Abrams : public CAI_BaseLandVehicle
{
public:
	DECLARE_CLASS( CNPC_Abrams, CAI_BaseLandVehicle );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	CNPC_Abrams()
	{
		m_nDamageState = 0;
		m_pTurretSP = NULL;
		m_pEngineSP = NULL;
		m_hPlayersMissile = NULL;
		m_bEnableMiniguns = true;
		m_bEnableBodyRotation = true;
	}

	virtual void Spawn();
	virtual void Precache();
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove();
	virtual Vector EyePosition();
	virtual bool CreateVPhysics();
	virtual float GetIdealSpeed() const;
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual bool HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt );
	virtual Vector GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget );
	virtual CAI_Motor *CreateMotor();
	virtual void RunAI();
	void UpdateMiniguns();
	virtual int SelectSchedule();
	virtual void StartTask( const Task_t *pTask );
	virtual void RunTask( const Task_t *pTask );
	virtual bool IsValidEnemy( CBaseEntity *pEnemy );
	virtual float MaxYawSpeed();
	virtual float GetGunSpeed() const;
	virtual void OnUpdateTurret( float flVolume );

	void AimMiniTurret1();
	void AimMiniTurret2();
#ifndef _MSC_VER
	inline
#endif
	float AimTurretPose( int iYawPose, int iPitchPose, int iAttachment, const QAngle &angTarget, float flTurnSpeed, float flScale );
#ifndef _MSC_VER
	inline
#endif
	void FireMiniTurret( const Vector &vecTarget, int iAttachment );

	void InputDisableBodyRotation( inputdata_t &inputdata );
	void InputEnableBodyRotation( inputdata_t &inputdata );
	void InputEnableMiniGuns( inputdata_t &inputdata );
	void InputDisableMiniGuns( inputdata_t &inputdata );

private:
	enum
	{
		SCHED_ABRAMS_IDLE = LAST_SHARED_SCHEDULE + 1,
		SCHED_ABRAMS_SUPRESS,
	};

	enum
	{
		TASK_ABRAMS_TURRET_FACE_RANDOM = LAST_SHARED_TASK,
		TASK_ABRAMS_TURRET_FACE_ENEMY,
		TASK_ABRAMS_TURRET_RELOAD,
		TASK_ABRAMS_TURRET_RESET,
	};

	int						m_nDamageState;				// health bars lost. 1: minigun 1 stops, 2: both, 3: dead.
	CAI_ShotRegulator		m_MiniTurret1Regulator;
	CAI_ShotRegulator		m_MiniTurret2Regulator;
	CBoneFollowerManager	m_BoneFollowerManager;
	CSoundPatch				*m_pTurretSP;
	CSoundPatch				*m_pEngineSP;
	// A rocket for the miniguns to shoot at. Only a weapon sending g_interactionPlayerLaunchedRPG would set it, and the
	// Black Mesa RPG (shared/bms/weapon_rpg.cpp) doesn't.
	EHANDLE					m_hPlayersMissile;
	bool					m_bEnableMiniguns;
	bool					m_bEnableBodyRotation;
};

BEGIN_DATADESC( CNPC_Abrams )
	DEFINE_FIELD( m_nDamageState, FIELD_INTEGER ),
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
	DEFINE_SOUNDPATCH( m_pEngineSP ),
	DEFINE_SOUNDPATCH( m_pTurretSP ),
	DEFINE_FIELD( m_hPlayersMissile, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableBodyRotation", InputDisableBodyRotation ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableBodyRotation", InputEnableBodyRotation ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableMiniGuns", InputEnableMiniGuns ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableMiniGuns", InputDisableMiniGuns ),
	DEFINE_KEYFIELD( m_bEnableBodyRotation, FIELD_BOOLEAN, "enablebodyrotation" ),
	DEFINE_KEYFIELD( m_bEnableMiniguns, FIELD_BOOLEAN, "enableminiguns" ),
END_DATADESC()

AI_BEGIN_CUSTOM_NPC( npc_abrams, CNPC_Abrams )

	DECLARE_INTERACTION( g_interactionPlayerLaunchedRPG )

	DECLARE_TASK( TASK_ABRAMS_TURRET_FACE_RANDOM )
	DECLARE_TASK( TASK_ABRAMS_TURRET_FACE_ENEMY )
	DECLARE_TASK( TASK_ABRAMS_TURRET_RELOAD )
	DECLARE_TASK( TASK_ABRAMS_TURRET_RESET )

	DECLARE_ACTIVITY( ACT_GESTURE_RIGHT_FORWARD )
	DECLARE_ACTIVITY( ACT_GESTURE_LEFT_FORWARD )
	DECLARE_ACTIVITY( ACT_GESTURE_RIGHT_BACKWARD )
	DECLARE_ACTIVITY( ACT_GESTURE_LEFT_BACKWARD )

	DECLARE_ANIMEVENT( AE_ABRAMS_FIRE )

	DEFINE_SCHEDULE
	(
		SCHED_ABRAMS_IDLE,

		"	Tasks"
		"		TASK_ABRAMS_TURRET_FACE_RANDOM			0"
		"		TASK_WAIT_RANDOM						10"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_ABRAMS_SUPRESS,

		"	Tasks"
		"		TASK_ABRAMS_TURRET_FACE_ENEMY			0"
		"		TASK_WAIT								0.25"
		"		TASK_ABRAMS_TURRET_RELOAD				0"
		"		TASK_RANGE_ATTACK1						0"
		"		TASK_ABRAMS_TURRET_RESET				0"
		"	Interrupts"
		"		COND_ENEMY_WENT_NULL"
	)

AI_END_CUSTOM_NPC()

LINK_ENTITY_TO_CLASS( npc_abrams, CNPC_Abrams );

//-----------------------------------------------------------------------------
inline float CNPC_Abrams::GetIdealSpeed() const
{
	return sk_abrams_body_ground_speed.GetFloat();
}

//-----------------------------------------------------------------------------
inline float CNPC_Abrams::MaxYawSpeed()
{
	return sk_abrams_body_turn_speed.GetFloat();
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::InputDisableBodyRotation( inputdata_t &inputdata )
{
	m_bEnableBodyRotation = false;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::InputEnableBodyRotation( inputdata_t &inputdata )
{
	m_bEnableBodyRotation = true;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::InputEnableMiniGuns( inputdata_t &inputdata )
{
	m_bEnableMiniguns = true;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::InputDisableMiniGuns( inputdata_t &inputdata )
{
	m_bEnableMiniguns = false;
}

//-----------------------------------------------------------------------------
inline void CAI_MotorAbramsTracks::StopMovingSounds()
{
	if ( m_pTreadsSP )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pTreadsSP );
		m_pTreadsSP = NULL;
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::Precache()
{
	UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_TANK_SHELL ) );

	PrecacheScriptSound( "npc_sounds_abrams.Turret" );
	PrecacheScriptSound( "npc_sounds_abrams.MiniFire" );
	PrecacheScriptSound( "npc_sounds_abrams.Load" );
	PrecacheScriptSound( "npc_sounds_abrams.Fire" );
	PrecacheScriptSound( "npc_sounds_abrams.Treads" );
	PrecacheScriptSound( "npc_sounds_abrams.Idle" );

	PropBreakablePrecacheAll( MAKE_STRING( ABRAMS_MODEL ) );

	PrecacheParticleSystem( "npc_abrams_turret_muzzleflash" );
	PrecacheParticleSystem( "npc_abrams_sentry_muzzleflash" );
	PrecacheParticleSystem( "npc_abrams_yellow" );
	PrecacheParticleSystem( "npc_abrams_red" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline Vector CNPC_Abrams::EyePosition()
{
	matrix3x4_t gunMatrix;
	GetAttachment( LookupAttachment( "gun" ), gunMatrix );

	Vector vecEye;
	MatrixGetColumn( gunMatrix, 3, vecEye );
	return vecEye;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::UpdateOnRemove()
{
	if ( m_pTurretSP )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pTurretSP );
		m_pTurretSP = NULL;
	}

	if ( m_pEngineSP )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pEngineSP );
		m_pEngineSP = NULL;
	}

	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
inline Vector CNPC_Abrams::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	if ( pTarget && pTarget->Classify() == CLASS_MISSILE )
		return VECTOR_CONE_2DEGREES;

	return VECTOR_CONE_10DEGREES;
}

//-----------------------------------------------------------------------------
inline float CNPC_Abrams::GetGunSpeed() const
{
	return GetEnemy() ? sk_abrams_maingun_turn_speed_combat.GetFloat() : sk_abrams_maingun_turn_speed_idle.GetFloat();
}

//-----------------------------------------------------------------------------
inline bool CNPC_Abrams::CreateVPhysics()
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		static const char *pFollowerBoneNames[] =
		{
			"bone.tank.base",
			"bone.tank.pitch",
			"bone.tank.aim",
		};

		m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
	}

	return true;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_ABRAMS_TURRET_FACE_ENEMY:
		if ( GetEnemy() && GetEnemy()->IsAlive() )
		{
			if ( !FInAimCone( GetEnemyLKP() ) && m_bEnableBodyRotation )
			{
				GetMotor()->SetIdealYawToTargetAndUpdate( GetEnemyLKP(), AI_KEEP_YAW_SPEED );
			}
		}
		else
		{
			TaskFail( "No Enemy" );
		}
		break;

	case TASK_ABRAMS_TURRET_FACE_RANDOM:
		// World angles, but m_angAimLocal counts from the hull: where it looks when idle depends on which way it stands.
		m_angAimLocal = GetAbsAngles();
		m_angAimLocal.y += RandomFloat( -45.0f, 45.0f );
		m_angAimLocal.x += RandomFloat( -6.0f, 6.0f );
		m_flUnknownE60 = gpGlobals->curtime + 2.0f;
		break;

	case TASK_ABRAMS_TURRET_RELOAD:
		EmitSound( "npc_sounds_abrams.Load" );
		SetWait( sk_abrams_maingun_reload_time.GetFloat() );
		break;

	case TASK_ABRAMS_TURRET_RESET:
		SetWait( sk_abrams_maingun_reset_time.GetFloat() );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
inline int CNPC_Abrams::SelectSchedule()
{
	if ( HasCondition( COND_FLOATING_OFF_GROUND ) )
	{
		SetGravity( 1.0f );
		SetGroundEntity( NULL );
		return SCHED_FALL_TO_GROUND;
	}

	if ( m_NPCState != NPC_STATE_SCRIPT )
	{
		if ( GetEnemy() )
			return SCHED_ABRAMS_SUPRESS;

		return SCHED_ABRAMS_IDLE;
	}

	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
inline bool CNPC_Abrams::IsValidEnemy( CBaseEntity *pEnemy )
{
	if ( pEnemy->IsAlive() && FClassnameIs( pEnemy, "grenade_rpg" ) )
		return true;

	return BaseClass::IsValidEnemy( pEnemy );
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_ABRAMS_TURRET_FACE_ENEMY:
		{
			if ( !GetEnemy() || !GetEnemy()->IsAlive() )
			{
				TaskFail( "No Enemy" );
				break;
			}

			Vector vecEye = EyePosition();
			Vector vecTarget;

			if ( !GetEnemy()->IsPlayer() )
			{
				vecTarget = GetEnemy()->BodyTarget( vecEye, false );
			}
			// Player: aims at the floor under them. Without a free line, or while it can't see them, at their eyes.
			else if ( !HasCondition( COND_SEE_ENEMY ) )
			{
				vecTarget = GetEnemy()->EyePosition();
			}
			else
			{
				vecTarget = GetEnemyLKP();
				vecTarget.z = GetFloorZ( GetEnemyLKP() );

				trace_t tr;
				UTIL_TraceLine( vecEye, vecTarget, MASK_NPCSOLID, this, COLLISION_GROUP_NONE, &tr );
				if ( tr.m_pEnt != GetEnemy() )
				{
					vecTarget = GetEnemy()->EyePosition();
				}
			}

			SetTargetPosition( vecTarget );

			Vector vecMuzzle = EyePosition();
			float flDistSqr = ( vecTarget - vecMuzzle ).LengthSqr();
			float flMinDistSqr = sk_abrams_maingun_muzzle_radius.GetFloat() * sk_abrams_maingun_muzzle_radius.GetFloat() * 0.5f;

			if ( m_angAimDelta.IsValid() && ( m_angAimDelta.Length() <= 0.001f || flDistSqr <= flMinDistSqr ) && FInViewCone( vecTarget ) )
			{
				GetMotor()->SetIdealYaw( GetLocalAngles().y );
				GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );
				TaskComplete();
			}
			// Allowed to turn the hull: goes on as soon as the hull stands right, without waiting for the gun.
			else if ( m_bEnableBodyRotation )
			{
				if ( FacingIdeal() )
				{
					GetMotor()->SetIdealYaw( GetLocalAngles().y );
					GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );
					TaskComplete();
				}
				else
				{
					GetMotor()->SetIdealYawAndUpdate( GetMotor()->GetIdealYaw(), AI_KEEP_YAW_SPEED );
				}
			}
		}
		break;

	case TASK_ABRAMS_TURRET_FACE_RANDOM:
		if ( !m_angAimLocal.IsValid() || m_angAimLocal.Length() <= 0.25f )
		{
			TaskComplete();
		}
		break;

	case TASK_ABRAMS_TURRET_RELOAD:
	case TASK_ABRAMS_TURRET_RESET:
		if ( IsWaitFinished() )
		{
			TaskComplete();
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
inline bool CNPC_Abrams::HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt )
{
	if ( interactionType == g_interactionPlayerLaunchedRPG )
	{
		m_hPlayersMissile = sourceEnt;
		return true;
	}

	return BaseClass::HandleInteraction( interactionType, data, sourceEnt );
}

//-----------------------------------------------------------------------------
inline CAI_Motor *CNPC_Abrams::CreateMotor()
{
	return new CAI_MotorAbramsTracks( this );
}

//-----------------------------------------------------------------------------
inline int CNPC_Abrams::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( info.GetDamage() <= 0 || !( info.GetDamageType() & ( DMG_BLAST | DMG_ENERGYBEAM ) ) )
		return 0;

	// Damage left over from one health bar is not taken from the next.
	SetHealth( GetHealth() - info.GetDamage() );
	if ( GetHealth() <= 0 )
	{
		m_nDamageState++;
		SetHealth( GetMaxHealth() );
	}

	switch ( m_nDamageState )
	{
	case 1:
		DispatchParticleEffect( "npc_abrams_yellow", PATTACH_POINT_FOLLOW, this, "minigun1" );
		break;

	case 2:
		DispatchParticleEffect( "npc_abrams_yellow", PATTACH_POINT_FOLLOW, this, "minigun2" );
		DispatchParticleEffect( "npc_abrams_red", PATTACH_POINT_FOLLOW, this, "aimrotation" );
		break;

	case 3:
		Event_Killed( info );
		if ( !Event_Gibbed( info ) )
		{
			Event_Dying();
		}
		break;
	}

	return 1;
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_ABRAMS_FIRE )
	{
		Vector vecMuzzle, vecForward;
		QAngle angMuzzle;
		if ( !GetAttachment( "muzzle", vecMuzzle, angMuzzle ) )
			return;

		AngleVectors( angMuzzle, &vecForward );

		CShotManipulator manipulator( vecForward );

		bool bAimed = false;
		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy )
		{
			Vector vecToEnemy = pEnemy->EyePosition();
			vecToEnemy -= vecMuzzle;
			float flDist = vecToEnemy.Length();
			if ( flDist > 0 )
			{
				vecToEnemy /= flDist;
				// Within 26 degrees of the barrel the shell flies straight at the enemy's eyes.
				if ( DotProduct( vecForward, vecToEnemy ) >= 0.9 )
				{
					vecForward = vecToEnemy;
					bAimed = true;
				}
			}
		}

		if ( !bAimed )
		{
			// Only turns the model of the shell. It flies exactly along the barrel, vecForward has no spread.
			VectorAngles( manipulator.ApplySpread( VECTOR_CONE_1DEGREES ), angMuzzle );
		}

		AngularImpulse angVelocity = RandomAngularImpulse( -720, 720 );
		float flSpeed = sk_abrams_shell_speed.GetFloat();
		CBlackMesaBaseDetonator::Create( DETENATOR_TANK_SHELL, vecMuzzle, angMuzzle, vecForward * flSpeed, angVelocity, this );

		EmitSound( "npc_sounds_abrams.Fire" );
		DispatchParticleEffect( "npc_abrams_turret_muzzleflash", PATTACH_POINT_FOLLOW, this, "muzzle" );

		SetPoseParameter( m_poseAim_Pitch, GetPoseParameter( m_poseAim_Pitch ) - 8.0f );	// recoil
		InvalidateBoneCache();
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
inline void CAI_MotorAbramsTracks::PlayMovingSounds()
{
	if ( !m_pTreadsSP )
	{
		CPASAttenuationFilter filter( GetOuter(), "npc_sounds_abrams.Treads" );
		m_pTreadsSP = CSoundEnvelopeController::GetController().SoundCreate( filter, GetOuter()->entindex(), "npc_sounds_abrams.Treads" );
		CSoundEnvelopeController::GetController().Play( m_pTreadsSP, 1.0f, 100.0f );
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::OnUpdateTurret( float flVolume )
{
	if ( !m_pTurretSP )
	{
		CPASAttenuationFilter filter( this, "npc_sounds_abrams.Turret" );
		m_pTurretSP = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "npc_sounds_abrams.Turret" );
		CSoundEnvelopeController::GetController().Play( m_pTurretSP, flVolume, 100.0f );
	}
	else
	{
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pTurretSP, flVolume, 0 );
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::Spawn()
{
	Precache();
	SetModel( ABRAMS_MODEL );

	m_iHealth = sk_abrams_health_stages.GetFloat();

	if ( !m_pEngineSP )
	{
		CPASAttenuationFilter filter( this, "npc_sounds_abrams.Idle" );
		m_pEngineSP = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "npc_sounds_abrams.Idle" );
		CSoundEnvelopeController::GetController().Play( m_pEngineSP, 0.0f, 100.0f );
	}

	m_HackedGunPos = Vector( 0, 0, 90 );

	BaseClass::Spawn();

	m_MiniTurret1Regulator.SetBurstShotCountRange( sk_abrams_miniturret_burst_shots.GetFloat(), sk_abrams_miniturret_burst_shots.GetFloat() );
	m_MiniTurret2Regulator.SetBurstShotCountRange( sk_abrams_miniturret_burst_shots.GetFloat(), sk_abrams_miniturret_burst_shots.GetFloat() );
	m_MiniTurret1Regulator.SetBurstInterval( sk_abrams_miniturret_burst_interval.GetFloat(), sk_abrams_miniturret_burst_interval.GetFloat() );
	m_MiniTurret2Regulator.SetBurstInterval( sk_abrams_miniturret_burst_interval.GetFloat(), sk_abrams_miniturret_burst_interval.GetFloat() );
	m_MiniTurret1Regulator.SetRestInterval( sk_abrams_miniturret_rest_interval.GetFloat(), sk_abrams_miniturret_rest_interval.GetFloat() * 1.1f );
	m_MiniTurret2Regulator.SetRestInterval( sk_abrams_miniturret_rest_interval.GetFloat(), sk_abrams_miniturret_rest_interval.GetFloat() * 1.1f );

	m_HackedGunPos = Vector( 0, 0, 60 );

	m_nDamageState = 0;
	m_hPlayersMissile = NULL;
}

//-----------------------------------------------------------------------------
float CNPC_Abrams::AimTurretPose( int iYawPose, int iPitchPose, int iAttachment, const QAngle &angTarget, float flTurnSpeed, float flScale )
{
	matrix3x4_t attachMatrix;
	GetAttachment( iAttachment, attachMatrix );

	Vector vecForward, vecLocal;
	AngleVectors( angTarget, &vecForward );
	VectorIRotate( vecForward, attachMatrix, vecLocal );

	QAngle angLocal;
	VectorAngles( vecLocal, angLocal );

	float flYaw = AngleNormalize( ApproachAngle( angLocal.y, 0, flTurnSpeed ) );
	float flOldYaw = GetPoseParameter( iYawPose );
	SetPoseParameter( iYawPose, flOldYaw + flYaw * ( 1.0f / flScale ) );

	float flNewYaw = GetPoseParameter( iYawPose );
	float flYawDelta = AngleDiff( flNewYaw, flOldYaw );
	float flYawRemain = fabs( AngleDiff( angLocal.y, 0 ) );

	if ( iPitchPose == -1 )
	{
		InvalidateBoneCache();
		// Not an angle. Both miniguns come here, so their check for 5 degrees always passes and they fire at the enemy
		// even while the gun still points somewhere else.
		return ( fabs( flYawDelta ) > 0.1f ) ? 1 : 0;
	}

	float flPitch = AngleNormalize( ApproachAngle( angLocal.x, 0, flTurnSpeed ) );
	SetPoseParameter( iPitchPose, GetPoseParameter( iPitchPose ) + flPitch * ( 1.0f / flScale ) );

	InvalidateBoneCache();
	return flYawRemain;
}

//-----------------------------------------------------------------------------
void CNPC_Abrams::FireMiniTurret( const Vector &vecTarget, int iAttachment )
{
	Vector vecMuzzle;
	if ( GetAttachment( iAttachment, vecMuzzle ) )
	{
		Vector vecDir = vecTarget - vecMuzzle;
		VectorNormalize( vecDir );

		CShotManipulator manipulator( vecDir );
		manipulator.ApplySpread( GetAttackSpread( NULL, GetEnemy() ) );

		FireBulletsInfo_t info;
		info.m_vecSrc = vecMuzzle;
		info.m_vecSpread = vec3_origin;
		info.m_flDistance = MAX_TRACE_LENGTH;
		info.m_iAmmoType = GetAmmoDef()->Index( "9mm" );
		info.m_iTracerFreq = 1;
		info.m_iShots = random->RandomInt( 3, 4 );
		info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;
		info.m_pAttacker = this;
		info.m_flDamage = sk_abrams_miniturret_damage.GetFloat();
		info.m_vecDirShooting = manipulator.GetResult();
		FireBullets( info );

		EmitSound( "npc_sounds_abrams.MiniFire" );
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::AimMiniTurret1()
{
	matrix3x4_t gunMatrix;
	GetAttachment( LookupAttachment( "minigun1" ), gunMatrix );

	Vector vecGunPos;
	MatrixGetColumn( gunMatrix, 3, vecGunPos );

	Vector vecTarget = GetEnemy()->BodyTarget( vecGunPos, false );
	Vector vecToTarget = vecTarget - vecGunPos;
	VectorNormalize( vecToTarget );

	QAngle angToTarget;
	VectorAngles( vecToTarget, angToTarget );

	float flTurnSpeed = sk_abrams_miniturret_turn_speed.GetFloat();
	float flDiff = AimTurretPose( LookupPoseParameter( "gun1_yaw" ), -1, LookupAttachment( "minigun1" ), angToTarget, flTurnSpeed, 1.0f );

	if ( m_MiniTurret1Regulator.IsInRestInterval() )
		return;

	if ( flDiff <= 5.0f )
	{
		if ( !m_MiniTurret1Regulator.ShouldShoot() )
			return;

		DispatchParticleEffect( "npc_abrams_sentry_muzzleflash", PATTACH_POINT_FOLLOW, this, "minigun1_muzzle" );

		FireMiniTurret( vecTarget, LookupAttachment( "minigun1_muzzle" ) );

		m_MiniTurret1Regulator.OnFiredWeapon();
	}
}

//-----------------------------------------------------------------------------
inline void CNPC_Abrams::AimMiniTurret2()
{
	matrix3x4_t gunMatrix;
	GetAttachment( LookupAttachment( "minigun2" ), gunMatrix );

	Vector vecGunPos;
	MatrixGetColumn( gunMatrix, 3, vecGunPos );

	Vector vecTarget = GetEnemy()->BodyTarget( vecGunPos, false );
	Vector vecToTarget = vecTarget - vecGunPos;
	VectorNormalize( vecToTarget );

	QAngle angToTarget;
	VectorAngles( vecToTarget, angToTarget );

	float flTurnSpeed = sk_abrams_miniturret_turn_speed.GetFloat();
	float flDiff = AimTurretPose( LookupPoseParameter( "gun2_yaw" ), -1, LookupAttachment( "minigun2" ), angToTarget, flTurnSpeed, 1.0f );

	if ( m_MiniTurret2Regulator.IsInRestInterval() )
		return;

	if ( flDiff <= 5.0f )
	{
		if ( !m_MiniTurret2Regulator.ShouldShoot() )
			return;

		DispatchParticleEffect( "npc_abrams_sentry_muzzleflash", PATTACH_POINT_FOLLOW, this, "minigun2_muzzle" );

		FireMiniTurret( vecTarget, LookupAttachment( "minigun2_muzzle" ) );

		m_MiniTurret2Regulator.OnFiredWeapon();
	}
}

//-----------------------------------------------------------------------------
// Miniguns stop 1 s after the enemy was last seen.
inline void CNPC_Abrams::UpdateMiniguns()
{
	if ( !m_bEnableMiniguns )
		return;

	if ( !IsAlive() )
		return;

	if ( !GetEnemy() )
		return;

	if ( !GetEnemy()->IsAlive() )
		return;

	GetEnemyLKP();
	CBaseEntity *pEnemy = GetEnemy();

	if ( m_hPlayersMissile != NULL )
	{
		SetEnemy( m_hPlayersMissile );
	}
	else if ( gpGlobals->curtime - GetEnemyLastTimeSeen() > 1.0f )
	{
		return;
	}

	switch ( m_nDamageState )
	{
	case 0:
		AimMiniTurret1();
		AimMiniTurret2();
		break;

	case 1:
		AimMiniTurret2();
		break;
	}

	if ( m_hPlayersMissile != NULL )
	{
		SetEnemy( pEnemy );
	}
}

inline void CNPC_Abrams::RunAI()
{
	if ( m_pEngineSP )
	{
		const Vector &vecVel = GetAbsVelocity();
		float flVelSqr = vecVel.LengthSqr();
		float flS1 = GetIdealSpeed();
		float flS2 = GetIdealSpeed();
		float flVol = std::max( 0.5f, flVelSqr / ( flS1 * flS2 ) );
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pEngineSP, flVol, 0 );
	}

	UpdateMiniguns();

	m_BoneFollowerManager.UpdateBoneFollowers( this );

	BaseClass::RunAI();
}

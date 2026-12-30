//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the gun turrets, npc_sentry_ground and npc_sentry_ceiling
//
// "Deployed" means switched on. A deployed sentry waits folded up until it sees an enemy or is hurt, opens half a second
// later and fires. Without an enemy it sweeps the area, folds up and waits again. A retired sentry does nothing.
// Bullets do 4 damage (sk_dmg_sentry in skill.cfg). The fire rate is set in OnUpdateShotRegulator below.
// The model needs attachments "muzzle", "laser" and "smoke" and pose parameters "aim_pitch" and "aim_yaw". The range of
// these two is also the area the sentry can see.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basesentry.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_interactions.h"
#include "ammodef.h"
#include "smoke_trail.h"
#include "vstdlib/random.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

Activity ACT_SENTRY_CLOSE;
Activity ACT_SENTRY_CLOSED_IDLE;
Activity ACT_SENTRY_FIRE;
Activity ACT_SENTRY_OPEN;
Activity ACT_SENTRY_OPEN_IDLE;

BEGIN_DATADESC( CAI_BaseSentry )
	DEFINE_FIELD( m_angDelta, FIELD_VECTOR ),
	DEFINE_FIELD( m_angLocalTarget, FIELD_VECTOR ),
	DEFINE_FIELD( m_angWorldTarget, FIELD_VECTOR ),
	DEFINE_FIELD( m_bDeployed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bAimingGun, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flMinPitch, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxPitch, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMinYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTargetExpiry, FIELD_FLOAT ),
	DEFINE_FIELD( m_hSmoke, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iMuzzle, FIELD_INTEGER ),
	DEFINE_FIELD( m_iTargetingLaser, FIELD_INTEGER ),
	DEFINE_FIELD( m_iPitch, FIELD_INTEGER ),
	DEFINE_FIELD( m_iYaw, FIELD_INTEGER ),
	DEFINE_FIELD( m_iAmmoType, FIELD_INTEGER ),
	DEFINE_FIELD( m_vecMuzzle, FIELD_VECTOR ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Deploy", InputDeploy ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Retire", InputRetire ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableShooting", InputDisableShooting ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableShooting", InputEnableShooting ),
	DEFINE_OUTPUT( m_OnDeploy, "OnDeploy" ),
	DEFINE_OUTPUT( m_OnRetire, "OnRetire" ),
END_DATADESC()

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
Class_T CAI_BaseSentry::Classify()
{
	// Other NPCs ignore a retired sentry.
	return IsDeployed() ? CLASS_MACHINE : CLASS_NONE;
}

Vector CAI_BaseSentry::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	return VECTOR_CONE_6DEGREES;
}

Vector CAI_BaseSentry::EyeDirection2D()
{
	Vector vecForward;
	AngleVectors( m_angWorldTarget, &vecForward );
	return vecForward;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::MakeTracer( const Vector &vecTracerSrc, const trace_t &tr, int iTracerType )
{
	UTIL_ParticleTracer( "weapon_tracer", vecTracerSrc, tr.endpos, entindex(), m_iMuzzle, true );
}

void CAI_BaseSentry::OnUpdateShotRegulator()
{
	// Bursts of 8-16 shots, 10 shots a second, 0.15-0.3 seconds between bursts. Each shot is two bullets.
	GetShotRegulator()->SetBurstInterval( 0.1, 0.1 );
	GetShotRegulator()->SetBurstShotCountRange( 8, 16 );
	GetShotRegulator()->SetRestInterval( 0.15, 0.3 );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// REDEPLOY waits 0.5 seconds before the gun opens.
int CAI_BaseSentry::SelectSchedule()
{
	if ( m_lifeState == LIFE_ALIVE && m_bDeployed )
	{
		if ( HasCondition( COND_SEE_ENEMY ) || HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
			return IsClosed() ? SCHED_SENTRY_REDEPLOY : SCHED_SENTRY_TARGET;

		return HasSpawnFlags( SF_SENTRY_NEVER_RETIRE ) ? SCHED_SENTRY_SCAN : SCHED_SENTRY_SCAN_AND_CLOSE;
	}

	return SCHED_SENTRY_WAIT_RETIRED;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::InputRetire( inputdata_t &inputdata )
{
#ifdef _MSC_VER
	if ( m_bDeployed && m_lifeState == LIFE_ALIVE )
	{
		InputToggle( inputdata );
	}
#else
	if ( !m_bDeployed || m_lifeState != LIFE_ALIVE )
		return;

	m_bDeployed = false;
	SetSchedule( SCHED_SENTRY_RETIRE );
#endif
}

void CAI_BaseSentry::InputToggle( inputdata_t &inputdata )
{
	if ( m_lifeState == LIFE_ALIVE )
	{
		m_bDeployed = !m_bDeployed;
		SetSchedule( m_bDeployed ? SCHED_SENTRY_DEPLOY : SCHED_SENTRY_RETIRE );
	}
}

void CAI_BaseSentry::InputDeploy( inputdata_t &inputdata )
{
#ifdef _MSC_VER
	if ( !m_bDeployed && m_lifeState == LIFE_ALIVE )
	{
		InputToggle( inputdata );
	}
#else
	if ( m_bDeployed || m_lifeState != LIFE_ALIVE )
		return;

	m_bDeployed = true;
	SetSchedule( SCHED_SENTRY_DEPLOY );
#endif
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::Spawn()
{
	Precache();

	CapabilitiesAdd( bits_CAP_AIM_GUN | bits_CAP_USE_SHOT_REGULATOR );

	NPCInit();

	SetActivity( ACT_SENTRY_CLOSED_IDLE );

	// All around: FInViewCone limits the view to the range of the aim pose parameters instead.
	m_flFieldOfView = -1.0f;

	SetState( NPC_STATE_IDLE );

	if ( HasSpawnFlags( SF_SENTRY_START_RETIRED ) )
	{
		SetSchedule( SCHED_SENTRY_WAIT_RETIRED );
		m_bDeployed = false;
	}
	else
	{
		SetSchedule( SCHED_SENTRY_WAIT_DEPLOYED );
		m_bDeployed = true;
	}

	m_iMuzzle = LookupAttachment( "muzzle" );
	m_iTargetingLaser = LookupAttachment( "laser" );
	m_iPitch = LookupPoseParameter( "aim_pitch" );
	m_iYaw = LookupPoseParameter( "aim_yaw" );
	m_iAmmoType = GetAmmoDef()->Index( "sentry" );

	GetPoseParameterRange( m_iPitch, m_flMinPitch, m_flMaxPitch );
	GetPoseParameterRange( m_iYaw, m_flMinYaw, m_flMaxYaw );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::InputEnableShooting( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_SENTRY_NO_SHOOTING );
}

void CAI_BaseSentry::InputDisableShooting( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_SENTRY_NO_SHOOTING );
}

//-----------------------------------------------------------------------------
// Purpose: turn the gun towards m_angLocalTarget at the motor speed
//-----------------------------------------------------------------------------
void CAI_BaseSentry::AimGun( float flInterval )
{
	if ( !m_angLocalTarget.IsValid() )
	{
		SetAimingGun( false );
		return;
	}

	float flPitch = GetPoseParameter( m_iPitch );
	float flYaw = GetPoseParameter( m_iYaw );
	// GetMotorSpeed is in degrees per second.
	float flSpeed = GetMotorSpeed() * flInterval;

	m_angDelta.x = AngleDistance( clamp( m_angLocalTarget.x, m_flMinPitch, m_flMaxPitch ), flPitch );
	m_angDelta.y = AngleDistance( clamp( m_angLocalTarget.y, m_flMinYaw, m_flMaxYaw ), flYaw );
	m_angDelta.z = 0;

	if ( !IsAimGunFinished() )
	{
		SetAimingGun( true );

		SetPoseParameter( m_iPitch, flPitch + clamp( m_angDelta.x, -flSpeed, flSpeed ) );
		SetPoseParameter( m_iYaw, flYaw + clamp( m_angDelta.y, -flSpeed, flSpeed ) );

		GetAttachment( m_iMuzzle, m_vecMuzzle );
	}
	else
	{
		SetAimingGun( false );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseSentry::IsDeployed() const
{
	return m_lifeState == LIFE_ALIVE && m_bDeployed;
}

bool CAI_BaseSentry::IsRetired() const
{
	return ( m_lifeState == LIFE_ALIVE ) ? !m_bDeployed : true;
}

bool CAI_BaseSentry::IsClosed()
{
	return GetActivity() == ACT_SENTRY_CLOSED_IDLE;
}

bool CAI_BaseSentry::IsAimGunFinished() const
{
	return m_angDelta.Length() < 0.01;
}

Vector CAI_BaseSentry::GetTargetPos( int iAttachment )
{
	Vector vecOrigin, vecForward;
	GetAttachment( iAttachment, vecOrigin, &vecForward );

	trace_t tr;
	UTIL_TraceLine( vecOrigin, vecOrigin + vecForward * MAX_TRACE_LENGTH, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
	return tr.endpos;
}

void CAI_BaseSentry::SetAimingGun( bool bAiming )
{
	if ( m_bAimingGun != bAiming )
	{
		m_bAimingGun = bAiming;
		if ( bAiming )
			MotorSound();
		else
			MotorStopSound();
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseSentry::FInViewCone( const Vector &vecSpot )
{
	QAngle angles;
	VectorAngles( vecSpot - EyePosition(), angles );
	angles = TransformAnglesToLocalSpace( angles, EntityToWorldTransform() );

	if ( angles.x < m_flMinPitch || angles.x > m_flMaxPitch || angles.y < m_flMinYaw || angles.y > m_flMaxYaw )
		return false;

	return BaseClass::FInViewCone( vecSpot );
}

bool CAI_BaseSentry::HandleInteraction( int interactionType, void *data, CBaseCombatCharacter *sourceEnt )
{
	if ( interactionType == g_interactionBarnacleVictimGrab )
		return false;

	return BaseClass::HandleInteraction( interactionType, data, sourceEnt );
}

bool CAI_BaseSentry::IsValidEnemy( CBaseEntity *pEnemy )
{
	// Sees and shoots at enemies behind glass.
	if ( !BaseClass::FInViewCone( pEnemy ) || !FVisible( pEnemy, MASK_SHOT & ~CONTENTS_WINDOW ) )
		return false;

	return BaseClass::IsValidEnemy( pEnemy );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::Event_Killed( const CTakeDamageInfo &info )
{
	if ( !m_hSmoke )
	{
		m_hSmoke = SmokeTrail::CreateSmokeTrail();
		if ( m_hSmoke )
		{
			m_hSmoke->FollowEntity( this, "smoke" );
			m_hSmoke->SetLifetime( -1 );
			m_hSmoke->m_SpawnRate = 10;
			m_hSmoke->m_ParticleLifetime = 4;
			m_hSmoke->m_StartSize = 6;
			m_hSmoke->m_EndSize = 22;
			m_hSmoke->m_SpawnRadius = 19;
			m_hSmoke->m_MinSpeed = 9;
			m_hSmoke->m_MaxSpeed = 10;
			m_hSmoke->m_Opacity = 0.7;
			m_hSmoke->m_StartColor = Vector( 0.5, 0.5, 0.5 );
			m_hSmoke->m_EndColor = Vector( 0.5, 0.5, 0.5 );
		}
	}

	m_angDelta.Init();
	m_angLocalTarget.Invalidate();

	BaseClass::Event_Killed( info );
}

void CAI_BaseSentry::Activate()
{
	BaseClass::Activate();

	OnUpdateShotRegulator();
}

void CAI_BaseSentry::RemoveIgnoredConditions()
{
	// Can't notice enemies while it folds up.
	if ( m_lifeState != LIFE_ALIVE || !m_bDeployed || GetActivity() == ACT_SENTRY_CLOSE )
	{
		ClearCondition( COND_NEW_ENEMY );
		ClearCondition( COND_SEE_ENEMY );
	}

	BaseClass::RemoveIgnoredConditions();
}

//-----------------------------------------------------------------------------
// Purpose: a dead sentry leaks oil from its smoke attachment
//-----------------------------------------------------------------------------
void CAI_BaseSentry::RunAI()
{
	if ( HasCondition( COND_IN_PVS ) )
	if ( !IsAlive() )
	if ( RandomInt( 0, 10 ) == 0 )
	{
		Vector vecSmoke;
		if ( GetAttachment( "smoke", vecSmoke ) )
		{
			UTIL_BloodDrips( RandomVector( -7, 7 ) + vecSmoke, RandomVector( -1, 1 ), BLOOD_COLOR_MECH, 4 );
		}
	}

	BaseClass::RunAI();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SENTRY_RETRACT:
	case TASK_SENTRY_DEPLOY:
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_SENTRY_SCAN:
		if ( IsAimGunFinished() )
		{
			PingSound();
			TaskComplete();
		}
		break;

	case TASK_SENTRY_RESET:
		if ( IsAimGunFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_SENTRY_TARGET:
		{
			CBaseEntity *pEnemy = GetEnemy();
			if ( pEnemy )
			{
				Vector vecPredicted;
				// Aims where the enemy will be in 0.15 seconds.
				UTIL_PredictedPosition( pEnemy, 0.15, &vecPredicted );

				Vector vecOffset = pEnemy->BodyTarget( EyePosition(), false ) - pEnemy->GetAbsOrigin();
				Vector vecTarget = vecPredicted + vecOffset - EyePosition();
				VectorAngles( vecTarget, m_angWorldTarget );
				m_angLocalTarget = TransformAnglesToLocalSpace( m_angWorldTarget, EntityToWorldTransform() );

				// Keeps firing at the last position for 1-2.5 seconds after the enemy is gone.
				m_flTargetExpiry = gpGlobals->curtime + RandomFloat( 1.0, 2.5 );
			}
			else if ( gpGlobals->curtime > m_flTargetExpiry )
			{
				SetActivity( ACT_SENTRY_OPEN_IDLE );
				SetState( NPC_STATE_ALERT );
				TaskComplete();
			}
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SENTRY_RETRACT:
		if ( GetActivity() != ACT_SENTRY_CLOSED_IDLE )
		{
			m_OnRetire.FireOutput( this, this );
			SetState( NPC_STATE_IDLE );
			SetIdealActivity( ACT_SENTRY_CLOSE );
			RetractSound();
		}
		else
		{
			TaskComplete();
		}
		break;

	case TASK_SENTRY_DEPLOY:
		m_OnDeploy.FireOutput( this, this );
		SetState( NPC_STATE_COMBAT );
		SetIdealActivity( ACT_SENTRY_OPEN );
		DeploySound();
		break;

	case TASK_SENTRY_RESET:
		m_angDelta.Invalidate();
		m_angLocalTarget.Init();
		break;

	case TASK_SENTRY_SCAN:
		m_angDelta.Invalidate();
		// flTaskData is the yaw to turn to: the scan schedules use 90 and -90 degrees.
		m_angLocalTarget.Init( GetScanPitch(), pTask->flTaskData, 0 );
		break;

	case TASK_SENTRY_TARGET:
		m_angDelta.Invalidate();
		m_angLocalTarget.Invalidate();
		SetActivity( ACT_SENTRY_FIRE );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::UpdateEfficiency( bool bInPVS )
{
	if ( GetSleepState() == AISS_AWAKE && ( m_NPCState == NPC_STATE_ALERT || m_NPCState == NPC_STATE_COMBAT ) )
	{
		SetEfficiency( AIE_NORMAL );
		SetMoveEfficiency( AIME_NORMAL );
		return;
	}

	BaseClass::UpdateEfficiency( bInPVS );
}

void CAI_BaseSentry::UpdateOnRemove()
{
	UTIL_Remove( m_hSmoke );

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseSentry::NPCThink()
{
	BaseClass::NPCThink();

	if ( GetTask() && GetTask()->iTask == TASK_SENTRY_TARGET )
	if ( !HasSpawnFlags( SF_SENTRY_NO_SHOOTING ) && GetShotRegulator()->ShouldShoot() )
	// Fires once the barrel is within 8 degrees of the target. The bullets leave towards the target itself, not where the
	// barrel points.
	if ( m_angDelta.Length() < 8 )
	{
		DoMuzzleFlash();
		ShootSound();

		m_flLastAttackTime = gpGlobals->curtime;

		FireBulletsInfo_t info;
		AngleVectors( m_angWorldTarget, &info.m_vecDirShooting );
		info.m_iAmmoType = m_iAmmoType;
		info.m_pAttacker = this;
		info.m_flDamageForceScale = 1.0f;
		info.m_flDistance = MAX_TRACE_LENGTH;
		info.m_iShots = 2;
		info.m_iTracerFreq = 1;
		info.m_vecSrc = EyePosition();
		info.m_vecSpread = GetAttackSpread( NULL, NULL );
		FireBullets( info );

		// Only a hacked npc_sentry_ground can run out of ammo.
		RemoveAmmo( 1, m_iAmmoType );
		GetShotRegulator()->OnFiredWeapon();
	}
}

#ifndef BMS_WIN32_SERVER
bool CAI_BaseSentry::CanBecomeServerRagdoll()
{
	return false;
}

void CAI_BaseSentry::DeploySound()
{
}

void CAI_BaseSentry::RetractSound()
{
}

void CAI_BaseSentry::MotorSound()
{
}

void CAI_BaseSentry::MotorStopSound()
{
}

void CAI_BaseSentry::PingSound()
{
}

void CAI_BaseSentry::ShootSound()
{
}

float CAI_BaseSentry::GetMotorSpeed()
{
	return 1250.0f;
}

float CAI_BaseSentry::GetScanPitch()
{
	return 0;
}
#endif

AI_BEGIN_CUSTOM_NPC( npc_cai_basesentry, CAI_BaseSentry )

	DECLARE_ACTIVITY( ACT_SENTRY_CLOSE )
	DECLARE_ACTIVITY( ACT_SENTRY_CLOSED_IDLE )
	DECLARE_ACTIVITY( ACT_SENTRY_FIRE )
	DECLARE_ACTIVITY( ACT_SENTRY_OPEN )
	DECLARE_ACTIVITY( ACT_SENTRY_OPEN_IDLE )

	DECLARE_TASK( TASK_SENTRY_RETRACT )
	DECLARE_TASK( TASK_SENTRY_DEPLOY )
	DECLARE_TASK( TASK_SENTRY_RESET )
	DECLARE_TASK( TASK_SENTRY_SCAN )
	DECLARE_TASK( TASK_SENTRY_TARGET )

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_DEPLOY,

		"	Tasks"
		"		TASK_SENTRY_DEPLOY		0"
		"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_SENTRY_SCAN"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_REDEPLOY,

		"	Tasks"
		"		TASK_WAIT				0.5"
		"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_SENTRY_DEPLOY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_SCAN,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_SENTRY_OPEN_IDLE"
		"		TASK_SENTRY_SCAN		90"
		"		TASK_SENTRY_SCAN		-90"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_SCAN_AND_CLOSE,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_SENTRY_OPEN_IDLE"
		"		TASK_SENTRY_SCAN		90"
		"		TASK_SENTRY_SCAN		-90"
		"		TASK_SENTRY_RESET		0"
		"		TASK_SENTRY_RETRACT		0"
		"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_SENTRY_WAIT_DEPLOYED"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_TARGET,

		"	Tasks"
		"		TASK_SENTRY_TARGET		0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_RETIRE,

		"	Tasks"
		"		TASK_SENTRY_RESET		0"
		"		TASK_SENTRY_RETRACT		0"
		"		TASK_SET_SCHEDULE		SCHEDULE:SCHED_SENTRY_WAIT_RETIRED"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_WAIT_DEPLOYED,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_SENTRY_CLOSED_IDLE"
		"		TASK_WAIT_INDEFINITE	0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_SEE_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_SENTRY_WAIT_RETIRED,

		"	Tasks"
		"		TASK_SET_ACTIVITY		ACTIVITY:ACT_SENTRY_CLOSED_IDLE"
		"		TASK_WAIT_INDEFINITE	0"
	)

AI_END_CUSTOM_NPC()

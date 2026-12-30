//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: npc_lav, the HECU LAV-25. Drives along paths and fires its autocannon (ai_baselandvehicle.cpp has the
//			turret and what can damage it).
//
// It doesn't drive by itself in combat: every schedule except walking a path and scripts becomes standing still.
// It hates rockets most (grenade_rpg, priority 99) and tries to shoot them down.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_motor.h"
#include "ai_baselandvehicle.h"
#include "physics_bone_follower.h"
#include "soundenvelope.h"
#include "shot_manipulator.h"
#include "ammodef.h"
#include "particle_parse.h"
#include "props.h"
#include "npcevent.h"
#include "eventlist.h"
#include "activitylist.h"
#include "vstdlib/random.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define LAV_MODEL	"models/props_vehicles/lav.mdl"

// All 0 here, the values are in skill.cfg: health 300, 12 damage per bullet plus an explosion of 25 damage within 128
// units, a shot every 0.25 s, turret 25 and hull 90 degrees/s, 128 units/s.
ConVar sk_lav_health( "sk_lav_health", "0", 0 );
ConVar sk_lav_cal_radius( "sk_lav_cal_radius", "0", 0 );
ConVar sk_lav_cal_base_damage( "sk_lav_cal_base_damage", "0", 0 );
ConVar sk_lav_cal_radius_damage( "sk_lav_cal_radius_damage", "0", 0 );
ConVar sk_lav_cal_fire_rate( "sk_lav_cal_fire_rate", "0", 0 );
ConVar sk_lav_aim_speed( "sk_lav_aim_speed", "0", 0 );
ConVar sk_lav_ground_speed( "sk_lav_ground_speed", "0", 0 );
ConVar sk_lav_turn_speed( "sk_lav_turn_speed", "0", 0 );

static int ACT_DRIVE;
static int AE_LAV_FIRE;

//-----------------------------------------------------------------------------
// Motor: steers with the front tires and plays the driving layer.
//-----------------------------------------------------------------------------
class CAI_MotorTires : public CAI_Motor
{
	DECLARE_CLASS( CAI_MotorTires, CAI_Motor );
	DECLARE_DATADESC();

public:
	CAI_MotorTires( CAI_BaseNPC *pOuter ) : CAI_Motor( pOuter ) {}

	~CAI_MotorTires()
	{
		if ( m_pTiresSP )
		{
			CSoundEnvelopeController::GetController().SoundDestroy( m_pTiresSP );
			m_pTiresSP = NULL;
		}
	}

	virtual void MoveStop();
	virtual void UpdateYaw( int speed );
	virtual float GetSequenceGroundSpeed( int iSequence ) { return GetIdealSpeed(); }
	virtual AIMotorMoveResult_t MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult );

private:
	CSoundPatch *m_pTiresSP;
};

BEGIN_DATADESC( CAI_MotorTires )
END_DATADESC()

//-----------------------------------------------------------------------------
class CNPC_Lav : public CAI_BaseLandVehicle
{
public:
	DECLARE_CLASS( CNPC_Lav, CAI_BaseLandVehicle );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

	virtual void Spawn();
	virtual void Precache();
	virtual void UpdateOnRemove();
	virtual void DoImpactEffect( trace_t &tr, float flDamage, int nDamageType );
	virtual bool CreateVPhysics();
	virtual float GetIdealSpeed() const;
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t *pEvent );
	virtual Vector GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget );
	virtual CAI_Motor *CreateMotor();
	virtual void RunAI();
#ifdef _MSC_VER
	void UpdateTurret();
#endif
	virtual int TranslateSchedule( int scheduleType );
	virtual bool IsValidEnemy( CBaseEntity *pEnemy );
	virtual float MaxYawSpeed();
	virtual int RangeAttack1Conditions( float flDot, float flDist );
	virtual float GetGunSpeed() const;

private:
	CBoneFollowerManager	m_BoneFollowerManager;
	CSoundPatch				*m_pEngineSP;
};

BEGIN_DATADESC( CNPC_Lav )
	DEFINE_EMBEDDED( m_BoneFollowerManager ),
	DEFINE_SOUNDPATCH( m_pEngineSP ),
END_DATADESC()

#line 114
AI_BEGIN_CUSTOM_NPC( npc_lav, CNPC_Lav )

	DECLARE_ACTIVITY( ACT_DRIVE )
	DECLARE_ANIMEVENT( AE_LAV_FIRE )

AI_END_CUSTOM_NPC()
#line 112
LINK_ENTITY_TO_CLASS( npc_lav, CNPC_Lav );
#line 120

//-----------------------------------------------------------------------------
float CNPC_Lav::GetIdealSpeed() const
{
	return sk_lav_ground_speed.GetFloat();
}

//-----------------------------------------------------------------------------
float CNPC_Lav::GetIdealAccel() const
{
	return GetIdealSpeed() * 0.25f;
}

//-----------------------------------------------------------------------------
float CNPC_Lav::MaxYawSpeed()
{
	return sk_lav_turn_speed.GetFloat();
}

//-----------------------------------------------------------------------------
float CNPC_Lav::GetGunSpeed() const
{
	return sk_lav_aim_speed.GetFloat();
}

//-----------------------------------------------------------------------------
// No limit on range or angle here.
int CNPC_Lav::RangeAttack1Conditions( float flDot, float flDist )
{
	if ( m_flNextAttack > gpGlobals->curtime )
		return COND_NONE;

	return COND_CAN_RANGE_ATTACK1;
}

//-----------------------------------------------------------------------------
void CNPC_Lav::Precache()
{
	PrecacheScriptSound( "npc_sounds_lav.Drive" );
	PrecacheScriptSound( "npc_sounds_lav.Fire" );
	PrecacheScriptSound( "npc_sounds_lav.Idle" );

	PropBreakablePrecacheAll( MAKE_STRING( LAV_MODEL ) );

	PrecacheParticleSystem( "npc_lav_cal_detonate" );
	PrecacheParticleSystem( "npc_lav_muzzleflash" );

	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
void CNPC_Lav::DoImpactEffect( trace_t &tr, float flDamage, int nDamageType )
{
	UTIL_ImpactTrace( &tr, flDamage, nDamageType, "ImpactLav" );
}

//-----------------------------------------------------------------------------
#ifdef _MSC_VER
void CNPC_Lav::UpdateTurret()
{
	if ( IsAlive() && GetEnemy() && GetEnemy()->IsAlive() )
	{
		// Fires at the last known place for 4 s after losing sight, only when the gun points there exactly. The bullets
		// come from the animation event, see HandleAnimEvent.
		if ( gpGlobals->curtime - GetEnemyLastTimeSeen() <= 4.0f )
		{
			SetTargetPosition( GetEnemyLKP() );

			if ( GetShotRegulator()->ShouldShoot() && m_angAimDelta.IsValid() && m_angAimDelta.Length() <= 0.25f )
			{
				if ( FInViewCone( GetEnemyLKP() ) )
				{
					m_flLastAttackTime = gpGlobals->curtime;
					AddGesture( ACT_GESTURE_RANGE_ATTACK1 );
					GetShotRegulator()->OnFiredWeapon();
				}
			}
		}
	}
}

void CNPC_Lav::RunAI()
{
	if ( m_pEngineSP )
	{
		const Vector &vecVel = GetAbsVelocity();
		float flVelSqr = vecVel.Length2DSqr() + vecVel.z * vecVel.z;
		float flS1 = GetIdealSpeed();
		float flS2 = GetIdealSpeed();
		float flVol = std::max( 0.5f, flVelSqr / ( flS1 * flS2 ) );
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pEngineSP, flVol, 0 );
	}

	UpdateTurret();

	m_BoneFollowerManager.UpdateBoneFollowers( this );

	BaseClass::RunAI();
}
#else
void CNPC_Lav::RunAI()
{
	if ( m_pEngineSP )
	{
		const Vector &vecVel = GetAbsVelocity();
		float flVelSqr = vecVel.Length2DSqr() + vecVel.z * vecVel.z;
		float flS1 = GetIdealSpeed();
		float flS2 = GetIdealSpeed();
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pEngineSP, fpmax( flVelSqr / ( flS1 * flS2 ), 0.5f ), 0 );
	}

	if ( IsAlive() && GetEnemy() && GetEnemy()->IsAlive() )
	{
		// Fires at the last known place for 4 s after losing sight, only when the gun points there exactly. The bullets
		// come from the animation event, see HandleAnimEvent.
		if ( gpGlobals->curtime - GetEnemyLastTimeSeen() > 4.0f )
		{
		}
		else
		{
			SetTargetPosition( GetEnemyLKP() );

			if ( GetShotRegulator()->ShouldShoot() && m_angAimDelta.IsValid() && Vector( m_angAimDelta.x, m_angAimDelta.y, m_angAimDelta.z ).Length() <= 0.25f )
			{
				if ( FInViewCone( GetEnemyLKP() ) )
				{
					m_flLastAttackTime = gpGlobals->curtime;
					AddGesture( ACT_GESTURE_RANGE_ATTACK1 );
					GetShotRegulator()->OnFiredWeapon();
				}
			}
		}
	}

	m_BoneFollowerManager.UpdateBoneFollowers( this );

	BaseClass::RunAI();
}
#endif

//-----------------------------------------------------------------------------
void CNPC_Lav::UpdateOnRemove()
{
	if ( m_pEngineSP )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pEngineSP );
		m_pEngineSP = NULL;
	}

	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

//-----------------------------------------------------------------------------
int CNPC_Lav::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_IDLE_WALK ||
		 scheduleType == SCHED_WAIT_FOR_SCRIPT ||
		 scheduleType == SCHED_AISCRIPT ||
		 scheduleType == SCHED_SCRIPTED_WALK ||
		 scheduleType == SCHED_SCRIPTED_RUN ||
		 scheduleType == SCHED_SCRIPTED_CUSTOM_MOVE ||
		 scheduleType == SCHED_SCRIPTED_WAIT ||
		 scheduleType == SCHED_SCRIPTED_FACE )
		return BaseClass::TranslateSchedule( scheduleType );

	return SCHED_IDLE_STAND;
}

//-----------------------------------------------------------------------------
Vector CNPC_Lav::GetAttackSpread( CBaseCombatWeapon *pWeapon, CBaseEntity *pTarget )
{
	if ( pTarget && pTarget->Classify() == CLASS_MISSILE )
		return VECTOR_CONE_2DEGREES;

	return VECTOR_CONE_5DEGREES;
}

//-----------------------------------------------------------------------------
void CNPC_Lav::HandleAnimEvent( animevent_t *pEvent )
{
	if ( pEvent->Event() == AE_LAV_FIRE )
	{
		Vector vecMuzzle, vecForward;
		if ( !GetAttachment( "muzzle", vecMuzzle, &vecForward ) )
			return;

		CShotManipulator manipulator( vecForward );
		manipulator.ApplySpread( GetAttackSpread( NULL, GetEnemy() ) );

		FireBulletsInfo_t info;
		info.m_vecSrc = vecMuzzle;
		info.m_vecSpread = vec3_origin;
		info.m_flDistance = MAX_TRACE_LENGTH;
		info.m_iAmmoType = GetAmmoDef()->Index( "9mm" );
		info.m_iTracerFreq = 1;
		// 1 to 3 bullets in exactly the same direction.
		info.m_iShots = random->RandomInt( 1, 3 );
		info.m_nFlags = FIRE_BULLETS_TEMPORARY_DANGER_SOUND;
		info.m_pAttacker = this;
		info.m_vecDirShooting = manipulator.GetResult();
		info.m_flDamage = sk_lav_cal_base_damage.GetFloat();
		FireBullets( info );

		trace_t tr;
		UTIL_TraceLine( vecMuzzle, vecMuzzle + info.m_vecDirShooting * MAX_TRACE_LENGTH, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );

		// The shell explodes on everything but a player hit directly, who only gets the bullet damage. The explosion
		// spares other machines.
		if ( tr.DidHit() && tr.m_pEnt && !tr.m_pEnt->IsPlayer() )
		{
			QAngle angles;
			VectorAngles( tr.plane.normal, angles );
			DispatchParticleEffect( "npc_lav_cal_detonate", tr.endpos, angles );

			RadiusDamage( CTakeDamageInfo( this, this, sk_lav_cal_radius_damage.GetFloat(), DMG_BLAST ), tr.endpos, sk_lav_cal_radius.GetFloat(), CLASS_MACHINE, this );
		}

		DispatchParticleEffect( "npc_lav_muzzleflash", PATTACH_POINT_FOLLOW, this, "muzzle" );
		EmitSound( "npc_sounds_lav.Fire" );
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
}

//-----------------------------------------------------------------------------
bool CNPC_Lav::CreateVPhysics()
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		static const char *pFollowerBoneNames[] =
		{
			"body.center",
			"turret.pitch",
		};

		m_BoneFollowerManager.InitBoneFollowers( this, ARRAYSIZE( pFollowerBoneNames ), pFollowerBoneNames );
	}

	return true;
}

//-----------------------------------------------------------------------------
void CAI_MotorTires::UpdateYaw( int speed )
{
	if ( IsYawLocked() )
		return;

	GetOuter()->SetUpdatedYaw();

	float flYawSpeed = ( speed < 0 ) ? GetYawSpeed() : speed;

#ifdef _MSC_VER
	float flLastThink = GetOuter()->GetLastThink();
	float dt = gpGlobals->curtime - flLastThink;

	float flIdeal = GetIdealYaw();
	float flCur = GetLocalAngles().y;
	float flTurn = clamp( AngleDiff( flCur, flIdeal ), -30.0f, 30.0f );
	SetPoseParameter( "turn_tires", flTurn );

	float flNewYaw = AI_ClampYaw( flYawSpeed, GetLocalAngles().y, GetIdealYaw(), dt );
	QAngle angles( 0, flNewYaw, 0 );
	SetLocalAngles( angles );
#else
	float dt = gpGlobals->curtime - GetOuter()->GetLastThink();

	float flTurn = clamp( AngleDiff( GetLocalAngles().y, GetIdealYaw() ), -30.0f, 30.0f );
	SetPoseParameter( "turn_tires", flTurn );

	float flNewYaw = AI_ClampYaw( flYawSpeed, GetLocalAngles().y, GetIdealYaw(), dt );
	SetLocalAngles( QAngle( 0, flNewYaw, 0 ) );
#endif
}

//-----------------------------------------------------------------------------
bool CNPC_Lav::IsValidEnemy( CBaseEntity *pEnemy )
{
	if ( pEnemy->IsAlive() && FClassnameIs( pEnemy, "grenade_rpg" ) )
		return true;

	// Sticks to its enemy until that one has been out of sight for 4 s, except for rockets.
	if ( GetEnemy() && GetEnemy() != pEnemy && gpGlobals->curtime - GetEnemyLastTimeSeen() <= 4.0f )
		return false;

	return BaseClass::IsValidEnemy( pEnemy );
}

//-----------------------------------------------------------------------------
CAI_Motor *CNPC_Lav::CreateMotor()
{
	return new CAI_MotorTires( this );
}

//-----------------------------------------------------------------------------
void CNPC_Lav::Spawn()
{
	Precache();
	SetModel( LAV_MODEL );

	m_iHealth = sk_lav_health.GetFloat();
	m_HackedGunPos = Vector( 0, 0, 90 );

	if ( !m_pEngineSP )
	{
		CPASAttenuationFilter filter( this, "npc_sounds_lav.Idle" );
		m_pEngineSP = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "npc_sounds_lav.Idle" );
		CSoundEnvelopeController::GetController().Play( m_pEngineSP, 0.0f, 100.0f );
	}

	BaseClass::Spawn();

	GetShotRegulator()->SetRestInterval( sk_lav_cal_fire_rate.GetFloat(), sk_lav_cal_fire_rate.GetFloat() );
	m_HackedGunPos = Vector( 0, 0, 55 );

	AddRelationship( "grenade_rpg D_HT 99", NULL );
}

//-----------------------------------------------------------------------------
AIMotorMoveResult_t CAI_MotorTires::MoveGroundExecute( const AILocalMoveGoal_t &move, AIMoveTrace_t *pTraceResult )
{
	AIMotorMoveResult_t result = BaseClass::MoveGroundExecute( move, pTraceResult );

	int iLayer = GetOuter()->FindGestureLayer( (Activity)ACT_DRIVE );
	if ( iLayer == -1 )
	{
		iLayer = GetOuter()->AddGesture( (Activity)ACT_DRIVE, false );
		GetOuter()->SetLayerDuration( iLayer, FLT_MAX );
		GetOuter()->SetLayerLooping( iLayer, true );
	}

	if ( iLayer != -1 )
	{
		float flPlaybackRate = VectorLength( GetCurVel() ) / sk_lav_ground_speed.GetFloat();
		GetOuter()->SetLayerPriority( iLayer, 100 );
		GetOuter()->SetLayerPlaybackRate( iLayer, flPlaybackRate );
	}

	return result;
}

//-----------------------------------------------------------------------------
void CAI_MotorTires::MoveStop()
{
	BaseClass::MoveStop();

	int iLayer = GetOuter()->FindGestureLayer( (Activity)ACT_DRIVE );
	if ( iLayer != -1 )
	{
		GetOuter()->SetLayerPlaybackRate( iLayer, 0 );
	}
}

//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseswimmer.h"
#include "dopplereffecthelper.h"
#include "ai_utils.h"
#include "npcevent.h"
#include "shake.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Swims at its enemy and bites within 128 units, then swims on at full speed until the 5 s bite delay is over.
// It can only reach enemies that are in water. Steering is shared: ai_baseswimmer.cpp for water, ai_baseaviator.h
// for flight.

ConVar sk_ichthyosaur_health( "sk_ichthyosaur_health", "0", 0 );	// 295 shipped (skill.cfg)
ConVar sk_ichthyosaur_melee_dmg( "sk_ichthyosaur_melee_dmg", "0", 0 );	// 20 shipped, tripled per bite = 60
ConVar sk_ichthyosaur_max_linear_speed( "sk_ichthyosaur_max_linear_speed", "0", 0 );	// 600 units/s shipped
// Acceleration forward, sideways and up: 512, 256 and 256 units/s^2 shipped
ConVar sk_ichthyosaur_max_linear_accel_f( "sk_ichthyosaur_max_linear_accel_f", "0", 0 );
ConVar sk_ichthyosaur_max_linear_accel_r( "sk_ichthyosaur_max_linear_accel_r", "0", 0 );
ConVar sk_ichthyosaur_max_linear_accel_u( "sk_ichthyosaur_max_linear_accel_u", "0", 0 );

#define ICH_AE_BITE			11							// Deals the bite damage
#define ICH_AE_BITE_START	12							// Growl only

static int ACT_ICH_THRASH;
static int ACT_ICH_BITE_HIT;
static int ACT_ICH_BITE_MISS;

enum
{
	// Neither schedule has a definition, and nothing selects them. Biting uses the standard SCHED_MELEE_ATTACK1.
	SCHED_ICH_CIRCLE_ENEMY = LAST_SHARED_SCHEDULE,	// 88
	SCHED_ICH_MELEE_ATTACK1,	// 89
};

class CNPC_Ichthyosaur : public CAI_BaseSwimmer
{
public:
	CNPC_Ichthyosaur() :
		m_SwimSound( "NPC_Ichthyosaur.SwimLoop", 1.0f, 100.0f, 8016.0f )
	{
		m_flNearAttackDistance = 128.0f;
		m_flFarAttackDistance = 128.0f;
	}

	DECLARE_CLASS( CNPC_Ichthyosaur, CAI_BaseSwimmer );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual void PopulatePoseParameters();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual float GetGroundDistance();
	virtual void ComputeIdealAcceleration( Vector& a0 );
	virtual void ApplyVelocity( Vector& a0 );
	virtual void SetPoses( float const& a0 );
	virtual float GetMaxSpeed();
	virtual Vector GetLinearAccel();
	virtual Vector2D GetThetaPitchLimit();
	virtual Vector2D GetThetaRollLimit();
	virtual Vector2D GetVelPitchLimit();
	virtual Vector2D GetVelYawLimit();
	virtual Vector2D GetVelRollLimit();
	virtual Vector GetMaxAngularAccel();
	virtual Activity TranslateActivity( Activity a0 );

	DEFINE_CUSTOM_AI;

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[3696 - sizeof( CAI_BaseSwimmer ) - 1];
#endif
	int	m_poseMove[2];	// 0xe70
	CDopplerEffectHelper	m_SwimSound;	// 0xe78
	// sizeof 3724 (0xe8c)
};

void CNPC_Ichthyosaur::Spawn()
{
	Precache();

	BaseClass::Spawn();

	SetModel( "models/xenians/ichthyosaur.mdl" );

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetHullType( HULL_LARGE_CENTERED );
	SetHullSizeNormal();

	SetDefaultEyeOffset();
	SetBloodColor( BLOOD_COLOR_RED );

	m_iHealth = sk_ichthyosaur_health.GetFloat();
	m_flFieldOfView = -1.0f;							// Sees all round
	SetState( NPC_STATE_NONE );

	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 );

	m_flNextAttack = gpGlobals->curtime;

	NPCInit();

	m_SwimSound.AttachTo( this );
	m_SwimSound.TurnOn();
}

void CNPC_Ichthyosaur::Precache()
{
	PrecacheScriptSound( "NPC_Ichthyosaur.Pain" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Death" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Idle" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Alert" );
	PrecacheScriptSound( "NPC_Ichthyosaur.AttackGrowl" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Bite" );
	PrecacheScriptSound( "NPC_Ichthyosaur.BiteMiss" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Swoosh" );
	PrecacheScriptSound( "NPC_Ichthyosaur.Splash" );

	PrecacheModel( "models/xenians/ichthyosaur.mdl" );

	m_SwimSound.Precache();

	BaseClass::Precache();
}

Class_T CNPC_Ichthyosaur::Classify()
{
	return CLASS_ICHTHYOSAUR;
}

void CNPC_Ichthyosaur::HandleAnimEvent( animevent_t *pEvent )
{
	switch ( pEvent->Event() )
	{
	case ICH_AE_BITE:
		{
			if ( !GetEnemy() )
			{
				EmitSound( "NPC_Ichthyosaur.BiteMiss" );
				SetActivity( (Activity)ACT_ICH_BITE_MISS );
				return;
			}

			Vector vecDir = GetEnemy()->EyePosition() - GetAbsOrigin();
			VectorNormalize( vecDir );

			CBaseEntity *pHurt = CheckTraceHullAttack( GetAbsOrigin(), GetAbsOrigin() + vecDir * m_flFarAttackDistance, Vector( -32, -32, -32 ), Vector( 32, 32, 32 ), 0, DMG_CLUB );
			// A miss sets no delay, so it can try again at once
			if ( !pHurt )
				return;

			CTakeDamageInfo info( this, this, sk_ichthyosaur_melee_dmg.GetFloat(), DMG_CLUB );
			// The real bite damage: three times the cvar
			info.SetDamage( sk_ichthyosaur_melee_dmg.GetFloat() * 3.0f );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), pHurt->GetAbsOrigin() );
			pHurt->TakeDamage( info );

			if ( pHurt->IsPlayer() )
			{
				CBasePlayer *pPlayer = ToBasePlayer( pHurt );
				if ( pPlayer )
				{
					Vector vecPush = pPlayer->GetAbsOrigin() - GetAbsOrigin();
					VectorNormalize( vecPush );

					float flScale = ( 1.0f - DotProduct( pPlayer->BodyDirection3D(), BodyDirection3D() ) ) * 150.0f;
					vecPush *= flScale;
					// Shoves the player down, deeper into the water
					vecPush.z -= 300.0f;
					pPlayer->ApplyAbsVelocityImpulse( vecPush );

					color32 red = { 64, 0, 0, 255 };
					UTIL_ScreenFade( pPlayer, red, 1.0f, 0.1f, FFADE_IN );

					QAngle angPunch( random->RandomInt( 60, 25 ), random->RandomInt( 60, 25 ), 0 );
					pPlayer->ViewPunch( angPunch );
				}
			}

// 5 s until the next bite
#ifdef BMS_WIN32_SERVER
			m_flNextAttack = gpGlobals->curtime + 5.0f;
#else
			SetNextAttack( gpGlobals->curtime + 5.0f );
#endif

			UTIL_Bubbles( pHurt->GetAbsOrigin() - Vector( 32, 32, 32 ), pHurt->GetAbsOrigin() + Vector( 32, 32, 0 ), random->RandomInt( 16, 32 ) );

			EmitSound( "NPC_Ichthyosaur.Bite" );
			SetActivity( (Activity)ACT_ICH_BITE_HIT );
		}
		break;

	case ICH_AE_BITE_START:
		EmitSound( "NPC_Ichthyosaur.AttackGrowl" );
		break;
	}
}

void CNPC_Ichthyosaur::PopulatePoseParameters()
{
	m_poseMove[0] = LookupPoseParameter( "upanddown" );
	m_poseMove[1] = LookupPoseParameter( "sidetoside" );

	BaseClass::PopulatePoseParameters();
}

int CNPC_Ichthyosaur::SelectFailSchedule( int failedSchedule, int failedTask, int taskFailCode )
{
	if ( failedSchedule == SCHED_ICH_MELEE_ATTACK1 )
		return SCHED_ICH_CIRCLE_ENEMY;

	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

int CNPC_Ichthyosaur::TranslateSchedule( int scheduleType )
{
	if ( GetNextAttack() > gpGlobals->curtime )
	{
		if ( scheduleType == SCHED_ICH_MELEE_ATTACK1 )
			return SCHED_ICH_CIRCLE_ENEMY;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_Ichthyosaur::DeathSound( const CTakeDamageInfo &info )
{
	EmitSound( "NPC_Ichthyosaur.Death" );
}

void CNPC_Ichthyosaur::AlertSound()
{
	EmitSound( "NPC_Ichthyosaur.Alert" );
}

void CNPC_Ichthyosaur::IdleSound()
{
	if ( m_NPCState == NPC_STATE_IDLE )
	{
		EmitSound( "NPC_Ichthyosaur.Idle" );
	}
	else
	{
		CBasePlayer *pPlayer = AI_GetSinglePlayer();
		if ( pPlayer->GetWaterLevel() == WL_Eyes )
		{
			EmitSound( "NPC_Ichthyosaur.Swoosh" );
		}
		else
		{
			EmitSound( "NPC_Ichthyosaur.Splash" );
		}
	}

	UTIL_Bubbles( GetAbsOrigin() - Vector( 32, 32, 32 ), GetAbsOrigin() + Vector( 32, 32, 0 ), random->RandomInt( 16, 32 ) );
}

void CNPC_Ichthyosaur::PainSound( const CTakeDamageInfo &info )
{
	EmitSound( "NPC_Ichthyosaur.Pain" );
}

bool CNPC_Ichthyosaur::ShouldPlayIdleSound()
{
	if ( random->RandomInt( 0, 99 ) == 0 && !HasSpawnFlags( SF_NPC_GAG ) )
		return true;

	return false;
}

int CNPC_Ichthyosaur::MeleeAttack1Conditions( float flDot, float flDist )
{
	if ( gpGlobals->curtime < m_flNextAttack )
		return COND_NONE;

	if ( flDist > m_flFarAttackDistance )
		return COND_TOO_FAR_TO_ATTACK;

	// About 41 degrees either side
	if ( flDot < 0.75f )
		return COND_NONE;

	if ( !GetEnemy() )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
}

float CNPC_Ichthyosaur::GetGroundDistance()
{
	return 32.0f;
}

void CNPC_Ichthyosaur::ComputeIdealAcceleration( Vector& vecAccel )
{
	// While waiting for the next bite it doesn't slow down near its goal, so it overshoots and circles back
	if ( !CanMeleeAttack() )
	{
		SetSpeed( GetMaxSpeed() );
		VectorScale( m_vecIdealDirection, GetSpeed(), vecAccel );
		vecAccel -= GetAbsVelocity();
	}
	else
	{
		BaseClass::ComputeIdealAcceleration( vecAccel );
	}
}

void CNPC_Ichthyosaur::ApplyVelocity( Vector& vecVelocity )
{
	Vector vecForward;
	GetVectors( &vecForward, NULL, NULL );

	float flFactor = clamp( DotProduct2D( m_vecIdealDirection.AsVector2D(), vecForward.AsVector2D() ) + 0.2f, 0.4f, 1.0f );

	float flSpeed = VectorNormalize( vecVelocity );
	VectorScale( vecVelocity, flFactor * flSpeed, vecVelocity );

	Vector vecCurrent = GetAbsVelocity();
	float flCurrentSpeed = VectorNormalize( vecCurrent );
	VectorMA( vecVelocity, ( 1.0f - flFactor ) * flCurrentSpeed, vecCurrent, vecVelocity );

	BaseClass::ApplyVelocity( vecVelocity );
}

void CNPC_Ichthyosaur::SetPoses( const float &flInterval )
{
	Vector vecVelocity;
	vecVelocity = GetAbsVelocity();
	vecVelocity.NormalizeInPlace();

	float flSide = GetPoseParameter( m_poseMove[1] ) * 0.8f;
	float flUp = GetPoseParameter( m_poseMove[0] ) * 0.8f;

	Vector vecForward, vecUp, vecRight;
	GetVectors( &vecForward, &vecRight, &vecUp );

	if ( vecVelocity.IsValid() )
	{
		flSide += ( vecVelocity.Dot( vecRight ) / GetLinearAccel().y - m_vecUnknown18.y / GetMaxAngularAccel().y ) * -20.0f;
		flUp += ( vecVelocity.Dot( vecUp ) / GetLinearAccel().z - m_vecUnknown18.x / GetMaxAngularAccel().x ) * -20.0f;
	}

	SetPoseParameter( m_poseMove[1], clamp( flSide, -90.0f, 90.0f ) );
	SetPoseParameter( m_poseMove[0], clamp( flUp, -90.0f, 90.0f ) );

	if ( GetIdealActivity() == ACT_RUN )
	{
		SetPlaybackRate( clamp( DotProduct( vecForward, vecVelocity ), max( GetMaxSpeedRatio(), 0.05f ), 1.0f ) );
	}
	else
	{
		SetPlaybackRate( 1.0f );
	}
}

float CNPC_Ichthyosaur::GetMaxSpeed()
{
	return sk_ichthyosaur_max_linear_speed.GetFloat();
}

Vector CNPC_Ichthyosaur::GetLinearAccel()
{
	return Vector( sk_ichthyosaur_max_linear_accel_f.GetFloat(), sk_ichthyosaur_max_linear_accel_r.GetFloat(), sk_ichthyosaur_max_linear_accel_u.GetFloat() );
}

Vector2D CNPC_Ichthyosaur::GetThetaPitchLimit()
{
	return Vector2D( -180, 180 );
}

Vector2D CNPC_Ichthyosaur::GetThetaRollLimit()
{
	return Vector2D( -60, 60 );
}

Vector2D CNPC_Ichthyosaur::GetVelPitchLimit()
{
	return Vector2D( -90, 90 );
}

Vector2D CNPC_Ichthyosaur::GetVelYawLimit()
{
	return Vector2D( -135, 135 );
}

Vector2D CNPC_Ichthyosaur::GetVelRollLimit()
{
	return Vector2D( -30, 30 );
}

Vector CNPC_Ichthyosaur::GetMaxAngularAccel()
{
// deg/s^2 (pitch, yaw, roll). Turns four times as hard when it is ready to bite.
#ifdef _MSC_VER
	float flScale = CanMeleeAttack() ? 4.0f : 1.0f;
	return Vector( 270.0f * flScale, 270.0f * flScale, 180.0f * flScale );
#else
	float flYawPitch = 1080;
	float flRoll = 720;
	if ( !CanMeleeAttack() )
	{
		flYawPitch = 270;
		flRoll = 180;
	}

	return Vector( flYawPitch, flYawPitch, flRoll );
#endif
}

Activity CNPC_Ichthyosaur::TranslateActivity( Activity baseAct )
{
	// One swim loop for everything. SetPoses changes its playback speed.
	if ( baseAct == ACT_FLY || baseAct == ACT_IDLE || baseAct == ACT_WALK )
		return ACT_RUN;

	return BaseClass::TranslateActivity( baseAct );
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_ichthyosaur, CNPC_Ichthyosaur )

	DECLARE_ACTIVITY( ACT_ICH_THRASH )
	DECLARE_ACTIVITY( ACT_ICH_BITE_HIT )
	DECLARE_ACTIVITY( ACT_ICH_BITE_MISS )

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Ichthyosaur )	// base CAI_BaseSwimmer
	DEFINE_ARRAY( m_poseMove, FIELD_INTEGER, 2 ),	// +0xe70
	DEFINE_EMBEDDED( m_SwimSound ),	// +0xe78 td=CDopplerEffectHelper
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_ichthyosaur, CNPC_Ichthyosaur );	// sizeof 3724



//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseswimmer.h"
#include "dopplereffecthelper.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_ichthyosaur_health( "sk_ichthyosaur_health", "0", 0 );
ConVar sk_ichthyosaur_melee_dmg( "sk_ichthyosaur_melee_dmg", "0", 0 );
ConVar sk_ichthyosaur_max_linear_speed( "sk_ichthyosaur_max_linear_speed", "0", 0 );
ConVar sk_ichthyosaur_max_linear_accel_f( "sk_ichthyosaur_max_linear_accel_f", "0", 0 );
ConVar sk_ichthyosaur_max_linear_accel_r( "sk_ichthyosaur_max_linear_accel_r", "0", 0 );
ConVar sk_ichthyosaur_max_linear_accel_u( "sk_ichthyosaur_max_linear_accel_u", "0", 0 );

static int ACT_ICH_THRASH;
static int ACT_ICH_BITE_HIT;
static int ACT_ICH_BITE_MISS;

enum
{
	SCHED_ICH_CIRCLE_ENEMY = LAST_SHARED_SCHEDULE,	// 88
	SCHED_ICH_MELEE_ATTACK1,	// 89
};

class CNPC_Ichthyosaur : public CAI_BaseSwimmer
{
public:
	CNPC_Ichthyosaur() :
		m_SwimSound( "NPC_Ichthyosaur.SwimLoop", 1.0f, 100.0f, 8016.0f )
	{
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
	char	m_pad_lead[3696 - sizeof( CAI_BaseSwimmer ) - 1];
	int	m_poseMove[2];	// 0xe70
	CDopplerEffectHelper	m_SwimSound;	// 0xe78
	// sizeof 3724 (0xe8c)
};

void CNPC_Ichthyosaur::Spawn()
{
	BaseClass::Spawn();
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

void CNPC_Ichthyosaur::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

void CNPC_Ichthyosaur::PopulatePoseParameters()
{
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
	return ( gpGlobals->curtime < GetNextAttack() && scheduleType == SCHED_ICH_MELEE_ATTACK1 ) ? SCHED_ICH_CIRCLE_ENEMY : BaseClass::TranslateSchedule( scheduleType );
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
	BaseClass::IdleSound();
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

int CNPC_Ichthyosaur::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

float CNPC_Ichthyosaur::GetGroundDistance()
{
	return BaseClass::GetGroundDistance();
}

void CNPC_Ichthyosaur::ComputeIdealAcceleration( Vector& a0 )
{
	BaseClass::ComputeIdealAcceleration( a0 );
}

void CNPC_Ichthyosaur::ApplyVelocity( Vector& a0 )
{
	BaseClass::ApplyVelocity( a0 );
}

void CNPC_Ichthyosaur::SetPoses( float const& a0 )
{
	BaseClass::SetPoses( a0 );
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
	return BaseClass::GetMaxAngularAccel();
}

Activity CNPC_Ichthyosaur::TranslateActivity( Activity baseAct )
{
	if ( baseAct == ACT_FLY || baseAct == ACT_IDLE || baseAct == ACT_WALK )
		return ACT_RUN;

	return BaseClass::TranslateActivity( baseAct );
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_ichthyosaur, CNPC_Ichthyosaur )

	DECLARE_ACTIVITY( ACT_ICH_THRASH )
	DECLARE_ACTIVITY( ACT_ICH_BITE_HIT )
	DECLARE_ACTIVITY( ACT_ICH_BITE_MISS )

AI_END_CUSTOM_NPC()

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Ichthyosaur )	// base CAI_BaseSwimmer
	DEFINE_ARRAY( m_poseMove, FIELD_INTEGER, 2 ),	// +0xe70
	DEFINE_EMBEDDED( m_SwimSound ),	// +0xe78 td=CDopplerEffectHelper
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_ichthyosaur, CNPC_Ichthyosaur );	// sizeof 3724



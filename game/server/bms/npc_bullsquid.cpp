//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_behavior.h"
#include "ai_blended_movement.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
extern const char *DetenatorIDToClassname( int iDetonatorID );

ConVar sk_bullsquid_health( "sk_bullsquid_health", "0", 0 );
ConVar sk_bullsquid_whip_dmg( "sk_bullsquid_whip_dmg", "0", 0 );
ConVar sk_bullsquid_whip_range( "sk_bullsquid_whip_range", "0", 0 );
ConVar sk_bullsquid_whip_force( "sk_bullsquid_whip_force", "0", 0 );
ConVar sk_bullsquid_viewpunch_whip( "sk_bullsquid_viewpunch_whip", "0", 0 );
ConVar sk_bullsquid_bite_dmg( "sk_bullsquid_bite_dmg", "0", 0 );
ConVar sk_bullsquid_bite_range( "sk_bullsquid_bite_range", "0", 0 );
ConVar sk_bullsquid_viewpunch_bite( "sk_bullsquid_viewpunch_bite", "0", 0 );
ConVar sk_bullsquid_spit_amount( "sk_bullsquid_spit_amount", "0", 0 );
ConVar sk_bullsquid_spit_range( "sk_bullsquid_spit_range", "0", 0 );
ConVar sk_bullsquid_spit_speed( "sk_bullsquid_spit_speed", "0", 0 );
ConVar sk_bullsquid_bullet_dmg_scale( "sk_bullsquid_bullet_dmg_scale", "0", 0 );
ConVar sk_bullsquid_357_dmg_scale( "sk_bullsquid_357_dmg_scale", "0", 0 );
ConVar sk_bullsquid_buckshot_dmg_scale( "sk_bullsquid_buckshot_dmg_scale", "0", 0 );
ConVar sk_bullsquid_turn_rate( "sk_bullsquid_turn_rate", "0", 0 );
ConVar sk_bullsquid_spit_cone( "sk_bullsquid_spit_cone", "10 10", 0x8000000 );

class CNPC_Bullsquid : public CAI_BehaviorHost<CAI_BlendedNPC>
{
public:
	DECLARE_CLASS( CNPC_Bullsquid, CAI_BehaviorHost<CAI_BlendedNPC> );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldKnowOfVictimsDeath( CBaseEntity* a0 );
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual bool OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 );
	virtual void RemoveIgnoredConditions();
	virtual int GetSoundInterests();
	virtual float HearingSensitivity();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual void SetTurnActivity();
	virtual bool UpdateTurnGesture();
	virtual bool InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 );
	virtual bool CreateBehaviors();
	virtual bool OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 );
	void InputAssault( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	char	m_pad_lead[3772 - sizeof( CAI_BehaviorHost<CAI_BlendedNPC> ) - 1];
	int	m_eBullsquidType;	// 0xebc
	float	m_flNextForceBash;	// 0xec0
	EHANDLE	m_hBlocker;	// 0xec4
	// sizeof 3784 (0xec8)
};

void CNPC_Bullsquid::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_Bullsquid::Precache()
{
	UTIL_PrecacheOther( DetenatorIDToClassname( 7 ) );

	PrecacheModel( "models/spitball_large.mdl" );
	PrecacheModel( "models/spitball_small.mdl" );

	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/bullsquid.mdl" ) );

	PrecacheScriptSound( "npc_bullsquid.Alert" );
	PrecacheScriptSound( "npc_bullsquid.Idle" );
	PrecacheScriptSound( "npc_bullsquid.Die" );
	PrecacheScriptSound( "npc_bullsquid.Pain" );

	BaseClass::Precache();
}

Class_T CNPC_Bullsquid::Classify()
{
	return CLASS_ALIEN_PREDATOR;
}

bool CNPC_Bullsquid::PassesDamageFilter( CTakeDamageInfo const& a0 )
{
	if ( a0.GetAttacker() == this )
		return false;

	return BaseClass::PassesDamageFilter( a0 );
}

float CNPC_Bullsquid::GetIdealAccel() const
{
	return GetIdealSpeed();
}

void CNPC_Bullsquid::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

int CNPC_Bullsquid::OnTakeDamage_Alive( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage_Alive( a0 );
}

bool CNPC_Bullsquid::ShouldKnowOfVictimsDeath( CBaseEntity* a0 )
{
	return IRelationType( a0 ) == D_HT;
}

int CNPC_Bullsquid::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

int CNPC_Bullsquid::SelectFailSchedule( int a0, int a1, int a2 )
{
	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Bullsquid::TranslateSchedule( int a0 )
{
	return BaseClass::TranslateSchedule( a0 );
}

bool CNPC_Bullsquid::OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 )
{
	return BaseClass::OnBehaviorChangeStatus( a0, a1 );
}

void CNPC_Bullsquid::RemoveIgnoredConditions()
{
	BaseClass::RemoveIgnoredConditions();
}

int CNPC_Bullsquid::GetSoundInterests()
{
	return BaseClass::GetSoundInterests() | SOUND_CARCASS | SOUND_MEAT | SOUND_GARBAGE;
}

float CNPC_Bullsquid::HearingSensitivity()
{
	return 2.0f;
}

void CNPC_Bullsquid::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_bullsquid.Die" );
}

void CNPC_Bullsquid::AlertSound()
{
	EmitSound( "npc_bullsquid.Alert" );
}

void CNPC_Bullsquid::IdleSound()
{
	EmitSound( "npc_bullsquid.Idle" );
}

void CNPC_Bullsquid::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_bullsquid.Pain" );
}

float CNPC_Bullsquid::MaxYawSpeed()
{
	return sk_bullsquid_turn_rate.GetFloat() * ( m_NPCState == NPC_STATE_COMBAT ? 2.0f : 1.0f );
}

bool CNPC_Bullsquid::OnObstructionPreSteer( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return BaseClass::OnObstructionPreSteer( a0, a1, a2 );
}

int CNPC_Bullsquid::RangeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack1Conditions( a0, a1 );
}

int CNPC_Bullsquid::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_Bullsquid::MeleeAttack2Conditions( float a0, float a1 )
{
	if ( a1 <= sk_bullsquid_bite_range.GetFloat() && a0 >= 0.3f )
		return COND_CAN_MELEE_ATTACK2;

	return COND_NONE;
}

float CNPC_Bullsquid::InnateRange1MinRange()
{
	if ( m_eBullsquidType == 1 )
		return 1;

	return sk_bullsquid_whip_range.GetFloat();
}

float CNPC_Bullsquid::InnateRange1MaxRange()
{
	if ( m_eBullsquidType == 1 )
		return 5.0f;

	return sk_bullsquid_spit_range.GetFloat();
}

void CNPC_Bullsquid::SetTurnActivity()
{
}

bool CNPC_Bullsquid::UpdateTurnGesture()
{
	return BaseClass::UpdateTurnGesture();
}

bool CNPC_Bullsquid::InnateWeaponLOSCondition( Vector const& a0, Vector const& a1, bool a2 )
{
	return BaseClass::InnateWeaponLOSCondition( a0, a1, a2 );
}

bool CNPC_Bullsquid::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

bool CNPC_Bullsquid::OnInsufficientStopDist( AILocalMoveGoal_t* a0, float a1, AIMoveResult_t* a2 )
{
	if ( a0->directTrace.fStatus == AIMR_BLOCKED_ENTITY && a0->directTrace.pObstruction )
	{
		CPhysicsProp *pProp = dynamic_cast<CPhysicsProp *>( a0->directTrace.pObstruction );
		if ( pProp )
		{
			m_hBlocker = pProp->GetRefEHandle();
		}
	}

	return false;
}

void CNPC_Bullsquid::InputAssault( inputdata_t &inputdata )
{
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Bullsquid )	// base CAI_BaseNPC
	DEFINE_FIELD( m_flNextForceBash, FIELD_FLOAT ),	// +0xec0
	DEFINE_FIELD( m_hBlocker, FIELD_EHANDLE ),	// +0xec4
	DEFINE_FIELD( m_eBullsquidType, FIELD_INTEGER ),	// +0xebc
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_bullsquid, CNPC_Bullsquid );	// sizeof 3784

LINK_ENTITY_TO_CLASS( npc_bullsquid_melee, CNPC_Bullsquid );	// sizeof 3784

AI_BEGIN_CUSTOM_NPC( npc_cnpc_bullsquid, CNPC_Bullsquid )
AI_END_CUSTOM_NPC()


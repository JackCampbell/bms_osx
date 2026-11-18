//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseactor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_mgrunt_health( "sk_mgrunt_health", "120", 0 );
ConVar sk_mgrunt_melee_range( "sk_mgrunt_melee_range", "128", 0 );
ConVar sk_mgrunt_melee_jump_range( "sk_mgrunt_melee_jump_range", "192", 0 );
ConVar sk_mgrunt_melee_dmg( "sk_mgrunt_melee_dmg", "30", 0 );
ConVar sk_mgrunt_front_dmg_scale( "sk_mgrunt_front_dmg_scale", "0.8", 0 );
ConVar sk_mgrunt_turn_speed( "sk_mgrunt_turn_speed", "30", 0 );
ConVar sk_mgrunt_rage_threshold( "sk_mgrunt_rage_threshold", "0", 0 );
ConVar sk_mgrunt_rage_reset_delay( "sk_mgrunt_rage_reset_delay", "0", 0 );
ConVar g_debug_mgrunt_charge( "g_debug_mgrunt_charge", "0", 0 );
ConVar sk_mgrunt_charge_dmg( "sk_mgrunt_charge_dmg", "50", 0 );
ConVar sk_mgrunt_charge_cooldown( "sk_mgrunt_charge_cooldown", "5", 0 );
ConVar sk_mgrunt_charge_chance( "sk_mgrunt_charge_chance", "90", FCVAR_CHEAT, "Percentage 0-100" );
ConVar sk_mgrunt_charge_push_vel( "sk_mgrunt_charge_push_vel", "100", 0 );
ConVar sk_mgrunt_charge_push_vel_vert( "sk_mgrunt_charge_push_vel_vert", "50", 0 );

class CTraceFilterCharge : public CTraceFilterEntitiesOnly
{
public:
	DECLARE_CLASS( CTraceFilterCharge, CTraceFilterEntitiesOnly );

	virtual bool ShouldHitEntity( IHandleEntity* a0, int a1 );

private:
};

class CTraceFilterSkipPhysics : public CTraceFilter
{
public:
	DECLARE_CLASS( CTraceFilterSkipPhysics, CTraceFilter );

	virtual bool ShouldHitEntity( IHandleEntity* a0, int a1 );

private:
};

class CNPC_AlienGrunt_Melee : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CNPC_AlienGrunt_Melee, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual float GetIdealAccel() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMove( float a0 );
	virtual void OnUpdateShotRegulator();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack2Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual const char* GetSquadSlotDebugName( int a0 );
	virtual bool CreateBehaviors();

	DEFINE_CUSTOM_AI;

private:
	char	m_pad[4672 - sizeof( CAI_BaseActor )];
	// sizeof 4672 (0x1240)
};

bool CTraceFilterCharge::ShouldHitEntity( IHandleEntity* a0, int a1 )
{
	return BaseClass::ShouldHitEntity( a0, a1 );
}

bool CTraceFilterSkipPhysics::ShouldHitEntity( IHandleEntity* a0, int a1 )
{
	return BaseClass::ShouldHitEntity( a0, a1 );
}

void CNPC_AlienGrunt_Melee::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienGrunt_Melee::Precache()
{
	BaseClass::Precache();
}

Class_T CNPC_AlienGrunt_Melee::Classify()
{
	return BaseClass::Classify();
}

float CNPC_AlienGrunt_Melee::GetIdealAccel() const
{
	return BaseClass::GetIdealAccel();
}

void CNPC_AlienGrunt_Melee::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGrunt_Melee::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return BaseClass::GetAttackSpread( a0, a1 );
}

void CNPC_AlienGrunt_Melee::GatherConditions()
{
	BaseClass::GatherConditions();
}

int CNPC_AlienGrunt_Melee::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt_Melee::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienGrunt_Melee::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

bool CNPC_AlienGrunt_Melee::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt_Melee::DeathSound( CTakeDamageInfo const& a0 )
{
	BaseClass::DeathSound( a0 );
}

void CNPC_AlienGrunt_Melee::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_AlienGrunt_Melee::IdleSound()
{
	BaseClass::IdleSound();
}

void CNPC_AlienGrunt_Melee::PainSound( CTakeDamageInfo const& a0 )
{
	BaseClass::PainSound( a0 );
}

float CNPC_AlienGrunt_Melee::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

bool CNPC_AlienGrunt_Melee::OverrideMove( float a0 )
{
	return BaseClass::OverrideMove( a0 );
}

void CNPC_AlienGrunt_Melee::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();
}

int CNPC_AlienGrunt_Melee::RangeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt_Melee::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt_Melee::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

float CNPC_AlienGrunt_Melee::InnateRange1MinRange()
{
	return BaseClass::InnateRange1MinRange();
}

float CNPC_AlienGrunt_Melee::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

const char* CNPC_AlienGrunt_Melee::GetSquadSlotDebugName( int a0 )
{
	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt_Melee::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienGrunt_Melee )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_melee, CNPC_AlienGrunt_Melee );	// sizeof 4672

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt_melee, CNPC_AlienGrunt_Melee )
AI_END_CUSTOM_NPC()


//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_baseactor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_alien_grunt_health( "sk_alien_grunt_health", "0", 0 );
ConVar sk_alien_grunt_hornet_min_range( "sk_alien_grunt_hornet_min_range", "0", 0 );
ConVar sk_alien_grunt_hornet_max_range( "sk_alien_grunt_hornet_max_range", "0", 0 );
ConVar sk_alien_grunt_melee_range( "sk_alien_grunt_melee_range", "0", 0 );
ConVar sk_alien_grunt_melee_jump_range( "sk_alien_grunt_melee_jump_range", "0", 0 );
ConVar sk_alien_grunt_melee_dmg( "sk_alien_grunt_melee_dmg", "0", 0 );
ConVar sk_alien_grunt_melee_viewpunch( "sk_alien_grunt_melee_viewpunch", "0", 0 );
ConVar sk_alien_grunt_melee_viewpunch_lowattack( "sk_alien_grunt_melee_viewpunch_lowattack", "0", 0 );
ConVar sk_alien_grunt_front_dmg_scale( "sk_alien_grunt_front_dmg_scale", "0", 0 );
ConVar sk_alien_grunt_turn_speed( "sk_alien_grunt_turn_speed", "50", 0 );
ConVar sk_alien_grunt_rage_threshold( "sk_alien_grunt_rage_threshold", "0", 0 );
ConVar sk_alien_grunt_rage_reset_delay( "sk_alien_grunt_rage_reset_delay", "0", 0 );
ConVar sk_alien_grunt_burst_interval_min( "sk_alien_grunt_burst_interval_min", "0.0625", 0 );
ConVar sk_alien_grunt_burst_interval_max( "sk_alien_grunt_burst_interval_max", "0.25", 0 );
ConVar sk_alien_grunt_burst_shot_count_min( "sk_alien_grunt_burst_shot_count_min", "8", 0 );
ConVar sk_alien_grunt_burst_shot_count_max( "sk_alien_grunt_burst_shot_count_max", "12", 0 );
ConVar sk_alien_grunt_shot_rest_interval_min( "sk_alien_grunt_shot_rest_interval_min", "0.25", 0 );
ConVar sk_alien_grunt_shot_rest_interval_max( "sk_alien_grunt_shot_rest_interval_max", "0.75", 0 );

class CNPC_AlienGrunt : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CNPC_AlienGrunt, CAI_BaseActor );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 );
	virtual int SelectSchedule();
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool QueryHearSound( CSound* a0 );
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual float MaxYawSpeed();
	virtual bool OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 );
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
	char	m_pad[4644 - sizeof( CAI_BaseActor )];
	// sizeof 4644 (0x1224)
};

void CNPC_AlienGrunt::Spawn()
{
	BaseClass::Spawn();
}

void CNPC_AlienGrunt::Precache()
{
	BaseClass::Precache();
}

Class_T CNPC_AlienGrunt::Classify()
{
	return BaseClass::Classify();
}

void CNPC_AlienGrunt::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGrunt::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return BaseClass::GetAttackSpread( a0, a1 );
}

int CNPC_AlienGrunt::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

void CNPC_AlienGrunt::StartTask( Task_t const* a0 )
{
	BaseClass::StartTask( a0 );
}

void CNPC_AlienGrunt::RunTask( Task_t const* a0 )
{
	BaseClass::RunTask( a0 );
}

bool CNPC_AlienGrunt::QueryHearSound( CSound* a0 )
{
	return BaseClass::QueryHearSound( a0 );
}

void CNPC_AlienGrunt::DeathSound( CTakeDamageInfo const& a0 )
{
	BaseClass::DeathSound( a0 );
}

void CNPC_AlienGrunt::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_AlienGrunt::IdleSound()
{
	BaseClass::IdleSound();
}

void CNPC_AlienGrunt::PainSound( CTakeDamageInfo const& a0 )
{
	BaseClass::PainSound( a0 );
}

float CNPC_AlienGrunt::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

bool CNPC_AlienGrunt::OverrideMoveFacing( AILocalMoveGoal_t const& a0, float a1 )
{
	return BaseClass::OverrideMoveFacing( a0, a1 );
}

void CNPC_AlienGrunt::OnUpdateShotRegulator()
{
	BaseClass::OnUpdateShotRegulator();
}

int CNPC_AlienGrunt::RangeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::RangeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt::MeleeAttack1Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack1Conditions( a0, a1 );
}

int CNPC_AlienGrunt::MeleeAttack2Conditions( float a0, float a1 )
{
	return BaseClass::MeleeAttack2Conditions( a0, a1 );
}

float CNPC_AlienGrunt::InnateRange1MinRange()
{
	return BaseClass::InnateRange1MinRange();
}

float CNPC_AlienGrunt::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

const char* CNPC_AlienGrunt::GetSquadSlotDebugName( int a0 )
{
	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt::CreateBehaviors()
{
	return BaseClass::CreateBehaviors();
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienGrunt )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt, CNPC_AlienGrunt );	// sizeof 4644

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt, CNPC_AlienGrunt )
AI_END_CUSTOM_NPC()


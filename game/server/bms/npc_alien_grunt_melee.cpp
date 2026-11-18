//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_standoff.h"
#include "ai_behavior_force_leap.h"
#include "ai_squadslot.h"
#include "ai_default.h"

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
	static const char *AGRUNT_UNARMORED_MDL;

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

	enum
	{
		SQUAD_SLOT_CHARGE = LAST_SHARED_SQUADSLOT,
	};

	enum
	{
		SCHED_MGRUNT_CHARGE = LAST_SHARED_SCHEDULE,
	};

	void RangeAttack();
	float InnateMelee1MaxRange() const;
	float InnateMelee2MaxRange() const;
	void ThrowSnark();
	void AnnounceAttack();
	void ShoveHitWorldSound();
	void ShoveHitEntitySound();
	void RangeAttackSound();

	DEFINE_CUSTOM_AI;

private:
	int		m_nUnknown1064;	// 0x1064
	float	m_flUnknown1068;	// 0x1068
	int		m_nUnknown106c;	// 0x106c
	int		m_nUnknown1070;	// 0x1070
	EHANDLE	m_hUnknown1074;	// 0x1074
	EHANDLE	m_hUnknown1078;	// 0x1078
	EHANDLE	m_hUnknown107c;	// 0x107c
	CAI_ActBusyBehavior		m_ActBusyBehavior;	// 0x1080
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x10f8
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x112c
	CAI_ForceLeapBehavior	m_ForceLeapBehavior;	// 0x11f8
	CountdownTimer	m_Timer121c;	// 0x121c
	CountdownTimer	m_Timer1228;	// 0x1228
	CountdownTimer	m_Timer1234;	// 0x1234
	// sizeof 4672 (0x1240)
};

const char *CNPC_AlienGrunt_Melee::AGRUNT_UNARMORED_MDL = "models/xenians/agrunt_unarmored.mdl";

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
	if ( !GetModelName() )
	{
		SetModelName( MAKE_STRING( AGRUNT_UNARMORED_MDL ) );
	}
	PrecacheModel( STRING( GetModelName() ) );

	UTIL_PrecacheOther( "grenade_hornet" );
	UTIL_PrecacheOther( "npc_snark" );

	PrecacheScriptSound( "npc_sounds_alien_grunt.Idle" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Alert" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Pain" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Die" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeAttack" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.ShoveHit" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Jump" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Land" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeHigh" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.MeleeLow" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.Step" );
	PrecacheScriptSound( "npc_sounds_alien_grunt.AnnounceAttack" );
	PrecacheScriptSound( "weapon_hivehand.Single_NPC" );

	PrecacheParticleSystem( "agrunt_spineglow" );

	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

Class_T CNPC_AlienGrunt_Melee::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

float CNPC_AlienGrunt_Melee::GetIdealAccel() const
{
	return GetIdealSpeed() * 2;
}

void CNPC_AlienGrunt_Melee::HandleAnimEvent( animevent_t* a0 )
{
	BaseClass::HandleAnimEvent( a0 );
}

Vector CNPC_AlienGrunt_Melee::GetAttackSpread( CBaseCombatWeapon* a0, CBaseEntity* a1 )
{
	return VECTOR_CONE_5DEGREES;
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
	EmitSound( "npc_sounds_alien_grunt.Die" );
}

void CNPC_AlienGrunt_Melee::AlertSound()
{
	EmitSound( "npc_sounds_alien_grunt.Alert" );
}

void CNPC_AlienGrunt_Melee::IdleSound()
{
	EmitSound( "npc_sounds_alien_grunt.Idle" );
}

void CNPC_AlienGrunt_Melee::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_alien_grunt.Pain" );
}

float CNPC_AlienGrunt_Melee::MaxYawSpeed()
{
	return BaseClass::MaxYawSpeed();
}

bool CNPC_AlienGrunt_Melee::OverrideMove( float a0 )
{
	if ( IsCurSchedule( SCHED_MGRUNT_CHARGE ) )
		return false;

	return BaseClass::OverrideMove( a0 );
}

void CNPC_AlienGrunt_Melee::OnUpdateShotRegulator()
{
}

int CNPC_AlienGrunt_Melee::RangeAttack1Conditions( float a0, float a1 )
{
	return COND_NONE;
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
	return FLT_MAX;
}

float CNPC_AlienGrunt_Melee::InnateRange1MaxRange()
{
	return BaseClass::InnateRange1MaxRange();
}

const char* CNPC_AlienGrunt_Melee::GetSquadSlotDebugName( int a0 )
{
	if ( a0 == SQUAD_SLOT_CHARGE )
		return "SQUAD_SLOT_CHARGE";

	return BaseClass::GetSquadSlotDebugName( a0 );
}

bool CNPC_AlienGrunt_Melee::CreateBehaviors()
{
	AddBehavior( &m_ForceLeapBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_AlienGrunt_Melee )	// base CAI_BaseActor
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_alien_grunt_melee, CNPC_AlienGrunt_Melee );	// sizeof 4672

AI_BEGIN_CUSTOM_NPC( npc_cnpc_aliengrunt_melee, CNPC_AlienGrunt_Melee )
AI_END_CUSTOM_NPC()

void CNPC_AlienGrunt_Melee::RangeAttack()
{
}

float CNPC_AlienGrunt_Melee::InnateMelee1MaxRange() const
{
	return sk_mgrunt_melee_range.GetFloat();
}

float CNPC_AlienGrunt_Melee::InnateMelee2MaxRange() const
{
	return sk_mgrunt_melee_jump_range.GetFloat();
}

void CNPC_AlienGrunt_Melee::ThrowSnark()
{
}

void CNPC_AlienGrunt_Melee::AnnounceAttack()
{
	EmitSound( "npc_sounds_alien_grunt.AnnounceAttack" );
}

void CNPC_AlienGrunt_Melee::ShoveHitWorldSound()
{
	EmitSound( "npc_sounds_alien_grunt.ShoveHit" );
}

void CNPC_AlienGrunt_Melee::ShoveHitEntitySound()
{
	EmitSound( "Player.FallGib" );
}

void CNPC_AlienGrunt_Melee::RangeAttackSound()
{
}

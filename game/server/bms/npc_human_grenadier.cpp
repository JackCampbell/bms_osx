//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "ai_basemarine.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_grenadier_health( "sk_human_grenadier_health", "0", 0 );

enum
{
	TASK_SWITCH_WEAPON = LAST_SHARED_TASK + 28,	// 178
	TASK_SELECT_RPG,	// 179
	TASK_SHOOT_RPG_AT_TARGET,	// 180
};

enum
{
	SCHED_SWITCH_WEAPON = LAST_SHARED_SCHEDULE + 41,	// 129
	SCHED_FIRE_RPG,	// 130
};

class CNPC_Human_Grenadier : public CAI_BaseMarine
{
public:
	DECLARE_CLASS( CNPC_Human_Grenadier, CAI_BaseMarine );
	DECLARE_DATADESC();

	CNPC_Human_Grenadier()
	{
		m_bForceFireRPG = false;
	}

	virtual void Spawn();
	virtual void Weapon_Drop( CBaseCombatWeapon* a0, Vector const* a1, Vector const* a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual bool Crouch();
	virtual bool ShouldBehaviorSelectSchedule( CAI_BehaviorBase* a0 );
	virtual bool IsGrenadier();
	virtual bool CanThrowGrenade( Vector const& a0 );
	virtual void SelectWeapon();
	void InputForceFireRPGAtEnemy( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[5285 - sizeof( CAI_BaseMarine ) - 1];
#endif
	bool	m_bForceFireRPG;	// 0x14a5
	char	m_pad_14a6[2];
	// sizeof 5288 (0x14a8)
};

void CNPC_Human_Grenadier::Spawn()
{
	BaseClass::Spawn();

	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && !strcmp( pWeapon->GetClassname(), "weapon_rpg" ) )
	{
		CapabilitiesRemove( bits_CAP_MOVE_SHOOT | bits_CAP_USE_SHOT_REGULATOR );
	}

	SetHealth( sk_human_grenadier_health.GetInt() );
	SetMaxHealth( sk_human_grenadier_health.GetInt() );
}

void CNPC_Human_Grenadier::Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget, const Vector *pVelocity )
{
	BaseClass::Weapon_Drop( pWeapon, pvecTarget, pVelocity );

	if ( pWeapon && !strcmp( pWeapon->GetClassname(), "weapon_rpg" ) )
	{
		UTIL_Remove( pWeapon );
	}
}

int CNPC_Human_Grenadier::TranslateSchedule( int scheduleType )
{
	if ( m_bForceFireRPG )
		return SCHED_FIRE_RPG;

	if ( scheduleType == SCHED_HIDE_AND_RELOAD || scheduleType == SCHED_RELOAD ||
		 scheduleType == SCHED_MARINE_HIDE_AND_RELOAD || scheduleType == SCHED_MARINE_BACK_AWAY_AND_RELOAD || scheduleType == SCHED_MARINE_MOVE_AWAY_AND_RELOAD )
	{
		if ( FClassnameIs( GetActiveWeapon(), "weapon_rpg" ) )
			return SCHED_SWITCH_WEAPON;
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

void CNPC_Human_Grenadier::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SWITCH_WEAPON:
		{
			GiveWeapon( !strcmp( STRING( m_iszWeaponChoice ), "weapon_rpg" ) ? AllocPooledString( "weapon_mp5" ) : m_iszWeaponChoice );

			GetActiveWeapon()->m_iClip1 = GetActiveWeapon()->GetMaxClip1();

			ClearCondition( COND_LOW_PRIMARY_AMMO );
			ClearCondition( COND_NO_PRIMARY_AMMO );
			ClearCondition( COND_NO_SECONDARY_AMMO );

			CapabilitiesAdd( bits_CAP_MOVE_SHOOT | bits_CAP_USE_SHOT_REGULATOR );
			TaskComplete();
		}
		break;

	case TASK_SELECT_RPG:
		if ( !FClassnameIs( GetActiveWeapon(), "weapon_rpg" ) )
			SelectWeapon();

		TaskComplete();
		break;

	case TASK_SHOOT_RPG_AT_TARGET:
		m_bForceFireRPG = false;
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

bool CNPC_Human_Grenadier::Crouch()
{
	return false;
}

bool CNPC_Human_Grenadier::ShouldBehaviorSelectSchedule( CAI_BehaviorBase *pBehavior )
{
	if ( m_bForceFireRPG )
		return false;

	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && !strcmp( pWeapon->GetClassname(), "weapon_rpg" ) )
		return true;

	return true;
}

bool CNPC_Human_Grenadier::IsGrenadier()
{
	return true;
}

bool CNPC_Human_Grenadier::CanThrowGrenade( const Vector &vecTarget )
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( m_bForceFireRPG || ( pWeapon && !strcmp( pWeapon->GetClassname(), "weapon_rpg" ) ) )
		return false;

	return BaseClass::CanThrowGrenade( vecTarget );
}

void CNPC_Human_Grenadier::SelectWeapon()
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		Weapon_Drop( pWeapon, NULL, NULL );
		UTIL_Remove( pWeapon );
	}

	GiveWeapon( AllocPooledString( "weapon_rpg" ) );

	pWeapon = GetActiveWeapon();
	if ( pWeapon && !strcmp( pWeapon->GetClassname(), "weapon_rpg" ) )
	{
		SetAmmoCount( 1, GetActiveWeapon()->GetPrimaryAmmoType() );
		CapabilitiesRemove( bits_CAP_MOVE_SHOOT | bits_CAP_USE_SHOT_REGULATOR );
	}
}

void CNPC_Human_Grenadier::InputForceFireRPGAtEnemy( inputdata_t &inputdata )
{
	m_bForceFireRPG = true;
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_grenadier, CNPC_Human_Grenadier )

	DECLARE_TASK( TASK_SWITCH_WEAPON )
	DECLARE_TASK( TASK_SELECT_RPG )
	DECLARE_TASK( TASK_SHOOT_RPG_AT_TARGET )

	DEFINE_SCHEDULE
	(
		SCHED_SWITCH_WEAPON,

		"	Tasks"
		"		TASK_STOP_MOVING		0"
		"		TASK_SWITCH_WEAPON		0"
	)


	DEFINE_SCHEDULE
	(
		SCHED_FIRE_RPG,

		"	Tasks"
		"		TASK_SELECT_RPG		0"
		"		TASK_STOP_MOVING		0"
		"		TASK_FACE_ENEMY				0"
		"		TASK_WAIT				1"
		"		TASK_ANNOUNCE_ATTACK	1"
		"		TASK_RANGE_ATTACK1		0"
		"		TASK_SHOOT_RPG_AT_TARGET		0"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_ENEMY_DEAD"
	)

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Grenadier )	// base CAI_BaseMarine
	DEFINE_FIELD( m_bForceFireRPG, FIELD_BOOLEAN ),	// +0x14a5
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceFireRPGAtEnemy", InputForceFireRPGAtEnemy ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( npc_human_grenadier, CNPC_Human_Grenadier );	// sizeof 5288

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen puffball fungus. Poisons players that come too close.
//
//=============================================================================//

#include "cbase.h"
#include "ai_default.h"
#include "ai_task.h"
#include "ai_schedule.h"
#include "ai_basenpc.h"
#include "npcevent.h"
#include "activitylist.h"
#include "eventlist.h"
#include "props.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Alert while a player is inside RangeOuter, attacks when one is inside RangeInner. Set both keys, they default to 0
// in code. The attack leaves every player inside RangeInner with 1 health and hurts nobody else.
// Killing it sets off the same attack once more.

#define PUFFBALL_MODEL		"models/props_xen/xen_puffballfungus.mdl"

ConVar sk_xen_puffballfungus_attack_time( "sk_xen_puffballfungus_attack_time", "10", 0, "Seconds until we can attack again." );
ConVar sk_xen_puffballfungus_hp( "sk_xen_puffballfungus_hp", "5", FCVAR_REPLICATED );

Activity ACT_PUFFBALL_ALERT;
Activity ACT_PUFFBALL_FLINCH;
Activity ACT_PUFFBALL_ATTACK;
Activity ACT_PUFFBALL_EXPLODE;

int AE_PUFFBALL_ATTACK;
int AE_PUFFBALL_EXPLODE;
int AE_PUFFBALL_FLINCH_OVER;

enum
{
	COND_PUFFBALL_ATTACK = LAST_SHARED_CONDITION,
	COND_PUFFBALL_ALERT,
};

enum
{
	SCHED_PUFFBALL_IDLE = LAST_SHARED_SCHEDULE,
	SCHED_PUFFBALL_ATTACK,
	SCHED_PUFFBALL_FLINCH,
	SCHED_PUFFBALL_ANNOYED,
	SCHED_PUFFBALL_EXPLODE,
};

enum
{
	PUFFBALL_STATE_ALIVE = 0,
	PUFFBALL_STATE_DYING,
	PUFFBALL_STATE_EXPLODED,
};

//=============================================================================
class CNPCPuffballFungus final : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPCPuffballFungus, CAI_BaseNPC );
	DECLARE_DATADESC();
	DEFINE_CUSTOM_AI;

public:
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	Think( void );
	virtual void	PopulatePoseParameters( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual int		OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual void	HandleAnimEvent( animevent_t *pEvent );
	virtual void	GatherConditions( void );
	virtual int		SelectSchedule( void );
	virtual void	StartTask( const Task_t *pTask );
	virtual void	RunTask( const Task_t *pTask );
	virtual bool	QueryHearSound( CSound *pSound );

private:
	inline void		DamagePlayersInRadius( void )
	{
		CBaseEntity *pList[33];
		memset( pList, 0, sizeof( pList ) );
		int nCount = UTIL_EntitiesInSphere( pList, ARRAYSIZE( pList ), GetAbsOrigin(), m_fInnerRadius, FL_CLIENT );
		for ( int i = 0; i < nCount; i++ )
		{
			// Never kills. Lost health comes back over time, as with all poison damage. Walls don't protect.
			pList[i]->TakeDamage( CTakeDamageInfo( this, this, pList[i]->GetHealth() - 1, DMG_POISON ) );
		}
	}

	float			m_flUnknown;						// Set to 0 at spawn, never read
	float			m_fOuterRadius;
	float			m_fInnerRadius;
	int				m_iPuffState;
};

#line 96

BEGIN_DATADESC( CNPCPuffballFungus )
	DEFINE_KEYFIELD( m_fOuterRadius, FIELD_FLOAT, "RangeOuter" ),
	DEFINE_KEYFIELD( m_fInnerRadius, FIELD_FLOAT, "RangeInner" ),
END_DATADESC()

#line 95
LINK_ENTITY_TO_CLASS( npc_puffballfungus, CNPCPuffballFungus );
#line 101

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::Precache( void )
{
	BaseClass::Precache();
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::Spawn( void )
{
	PrecacheModel( PUFFBALL_MODEL );
	PropBreakablePrecacheAll( MAKE_STRING( PUFFBALL_MODEL ) );
	BaseClass::Precache();

	SetDistLook( m_fOuterRadius );
	m_flFieldOfView = -1.0f;

	SetModel( PUFFBALL_MODEL );

	BaseClass::Spawn();

	CapabilitiesClear();
	ClearAllSchedules();
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 );

	SetHealth( sk_xen_puffballfungus_hp.GetFloat() );
	// No effect, NPCInit below turns damage on again
	m_takedamage = DAMAGE_NO;

	NPCInit();

	SetHullType( HULL_MEDIUM );
	SetHullSizeNormal();

	Vector vecMaxs = GetCollideable()->OBBMaxs();
	Vector vecMins = GetCollideable()->OBBMins();
	SetSize( vecMins, vecMaxs );

	CollisionProp()->SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );
	SetCollisionGroup( COLLISION_GROUP_NPC );
	SetBloodColor( BLOOD_COLOR_YELLOW );

	SetActivity( ACT_IDLE );

	SetNextAttack( gpGlobals->curtime );
	m_flUnknown = 0.0f;
	m_iPuffState = PUFFBALL_STATE_ALIVE;
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::Think( void )
{
	CBaseEntity::Think();
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::PopulatePoseParameters( void )
{
	BaseClass::PopulatePoseParameters();
}

//-----------------------------------------------------------------------------
inline bool CNPCPuffballFungus::QueryHearSound( CSound *pSound )
{
	return false;
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::GatherConditions( void )
{
	BaseClass::GatherConditions();

#ifdef _MSC_VER
	BaseClass::ClearCondition( COND_PUFFBALL_ATTACK );
	BaseClass::ClearCondition( COND_PUFFBALL_ALERT );

	CBaseEntity *pList[33];
	V_memset( pList, 0, sizeof( pList ) );
	int nCount = UTIL_EntitiesInSphere( pList, ARRAYSIZE( pList ), GetAbsOrigin(), m_fOuterRadius, FL_CLIENT );
	if ( nCount > 0 )
	{
		BaseClass::SetCondition( COND_PUFFBALL_ALERT );
	}

	if ( gpGlobals->curtime > m_flNextAttack )
	{
		float flRadiusSqr = m_fInnerRadius * m_fInnerRadius + 1e-5f;
		for ( int i = 0; i < nCount; i++ )
		{
			if ( pList[i]->WorldSpaceCenter().DistToSqr( BaseClass::WorldSpaceCenter() ) < flRadiusSqr )
			{
				BaseClass::SetCondition( COND_PUFFBALL_ATTACK );
			}
		}
	}
#else
	ClearCondition( COND_PUFFBALL_ATTACK );
	ClearCondition( COND_PUFFBALL_ALERT );

	CBaseEntity *pList[33] = { NULL };
	int nCount = UTIL_EntitiesInSphere( pList, ARRAYSIZE( pList ), GetAbsOrigin(), m_fOuterRadius, FL_CLIENT );
	if ( nCount > 0 )
	{
		SetCondition( COND_PUFFBALL_ALERT );
	}

	if ( gpGlobals->curtime > m_flNextAttack )
	{
		float flRadiusSqr = m_fInnerRadius * m_fInnerRadius + 1e-5f;
		for ( int i = 0; i < nCount; i++ )
		{
			if ( pList[i]->WorldSpaceCenter().DistToSqr( WorldSpaceCenter() ) < flRadiusSqr )
			{
				SetCondition( COND_PUFFBALL_ATTACK );
			}
		}
	}
#endif
}

//-----------------------------------------------------------------------------
inline int CNPCPuffballFungus::SelectSchedule( void )
{
	if ( m_iPuffState >= PUFFBALL_STATE_DYING )
		return SCHED_PUFFBALL_EXPLODE;

#ifdef _MSC_VER
	if ( BaseClass::HasCondition( COND_PUFFBALL_ATTACK ) )
		return SCHED_PUFFBALL_ATTACK;

	if ( BaseClass::HasCondition( COND_LIGHT_DAMAGE ) || BaseClass::HasCondition( COND_HEAVY_DAMAGE ) )
	{
		if ( !IsCurSchedule( SCHED_PUFFBALL_FLINCH ) )
			return SCHED_PUFFBALL_FLINCH;
	}

	if ( BaseClass::HasCondition( COND_PUFFBALL_ALERT ) )
		return SCHED_PUFFBALL_ANNOYED;
#else
	if ( HasCondition( COND_PUFFBALL_ATTACK ) )
		return SCHED_PUFFBALL_ATTACK;

	if ( HasCondition( COND_LIGHT_DAMAGE ) || HasCondition( COND_HEAVY_DAMAGE ) )
	{
		if ( !IsCurSchedule( SCHED_PUFFBALL_FLINCH ) )
			return SCHED_PUFFBALL_FLINCH;
	}

	if ( HasCondition( COND_PUFFBALL_ALERT ) )
		return SCHED_PUFFBALL_ANNOYED;
#endif

	return SCHED_PUFFBALL_IDLE;
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::StartTask( const Task_t *pTask )
{
	VPROF_BUDGET( "CNPCPuffballFungus::StartTask", VPROF_BUDGETGROUP_NPCS );
	BaseClass::StartTask( pTask );
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::RunTask( const Task_t *pTask )
{
	VPROF_BUDGET( "CNPCPuffballFungus::RunTask", VPROF_BUDGETGROUP_NPCS );
	BaseClass::RunTask( pTask );
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( m_NPCState == NPC_STATE_DEAD )
	{
		BaseClass::HandleAnimEvent( pEvent );
		return;
	}

	if ( nEvent == AE_PUFFBALL_FLINCH_OVER )
	{
		return;
	}
	else if ( nEvent == AE_PUFFBALL_EXPLODE )
	{
		DamagePlayersInRadius();

		m_iPuffState = PUFFBALL_STATE_EXPLODED;

		CTakeDamageInfo killInfo;
		killInfo.SetDamage( 1000 );
		// The player gets the kill, whoever shot it
		killInfo.SetAttacker( UTIL_GetLocalPlayer() );
		TakeDamage( killInfo );
	}
	else if ( nEvent == AE_PUFFBALL_ATTACK )
	{
		SetNextAttack( gpGlobals->curtime + sk_xen_puffballfungus_attack_time.GetFloat() );
		DamagePlayersInRadius();
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

//-----------------------------------------------------------------------------
inline int CNPCPuffballFungus::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	int nRet = BaseClass::OnTakeDamage_Alive( info );

#ifdef _MSC_VER
	if ( m_iPuffState == PUFFBALL_STATE_DYING )
	{
		m_iHealth = 1;
		return 0;
	}
	else if ( m_iPuffState == PUFFBALL_STATE_ALIVE )
	{
		if ( m_iHealth <= 1 )
		{
			m_iHealth = 1;
			nRet = 0;
			SetSchedule( SCHED_PUFFBALL_EXPLODE );
		}
	}
#else
	if ( m_iPuffState == PUFFBALL_STATE_DYING )
	{
		SetHealth( 1 );
		return 0;
	}

	if ( m_iPuffState == PUFFBALL_STATE_ALIVE && GetHealth() < 2 )
	{
		SetHealth( 1 );
		SetSchedule( SCHED_PUFFBALL_EXPLODE );
		return 0;
	}
#endif

	return nRet;
}

//-----------------------------------------------------------------------------
inline void CNPCPuffballFungus::Event_Killed( const CTakeDamageInfo &info )
{
	switch ( m_iPuffState )
	{
	case PUFFBALL_STATE_EXPLODED:
		Break( this );
		BaseClass::Event_Killed( info );
		break;
	}
}

//-----------------------------------------------------------------------------
// Schedules
//-----------------------------------------------------------------------------
AI_BEGIN_CUSTOM_NPC( npc_puffballfungus, CNPCPuffballFungus )

	DECLARE_ACTIVITY( ACT_PUFFBALL_ALERT )
	DECLARE_ACTIVITY( ACT_PUFFBALL_FLINCH )
	DECLARE_ACTIVITY( ACT_PUFFBALL_ATTACK )
	DECLARE_ACTIVITY( ACT_PUFFBALL_EXPLODE )

	DECLARE_ANIMEVENT( AE_PUFFBALL_ATTACK )
	DECLARE_ANIMEVENT( AE_PUFFBALL_EXPLODE )
	DECLARE_ANIMEVENT( AE_PUFFBALL_FLINCH_OVER )

	DECLARE_CONDITION( COND_PUFFBALL_ATTACK )
	DECLARE_CONDITION( COND_PUFFBALL_ALERT )

	DEFINE_SCHEDULE
	(
		SCHED_PUFFBALL_IDLE,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_IDLE"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
		"		COND_NEW_ENEMY"
		"		COND_PUFFBALL_ATTACK"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PUFFBALL_ANNOYED,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_PUFFBALL_ALERT"
		"	Interrupts"
		"		COND_HEAVY_DAMAGE"
		"		COND_LIGHT_DAMAGE"
		"		COND_LOST_ENEMY"
		"		COND_ENEMY_DEAD"
		"		COND_PUFFBALL_ATTACK"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PUFFBALL_FLINCH,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_PUFFBALL_FLINCH "
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PUFFBALL_ATTACK,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_PUFFBALL_ATTACK "
		"	Interrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_PUFFBALL_EXPLODE,

		"	Tasks"
		"		TASK_PLAY_SEQUENCE							ACTIVITY:ACT_PUFFBALL_EXPLODE  "
		"	Interrupts"
	)

AI_END_CUSTOM_NPC()

//========= Copyright Valve Corporation, All rights reserved. ============//

// npc_human_security: security guard. Following and the shared rules are in ai_basecolleague.cpp.
// Shipped values (skill.cfg):
// - Health 40 (sk_human_security_health).
// - Shooting: bursts of 3 to 6 shots with 0.5 to 1 s between shots, then 0.1 to 0.3 s rest (the glock's own .dmx file
//   settings for bursts are replaced). Backs away from enemies within 128 units instead of standing still.
// - A guard without a weapon in "additionalequipment" still has a holstered glock and draws it when an enemy shows up.
//   Spawnflag 32768 stops the drawing.
// - Turns on the player for 2 s (inf_provoked_time) when hit again after 30 damage (inf_max_continous_damage) in hits
//   less than 2 s apart (inf_continous_time), or when all damage from the player reaches 50 (inf_max_total_damage).
//   Turns on the player for good after seeing a colleague killed, see CAI_BaseColleague::Event_Killed().
#include "cbase.h"
#include "ai_basecolleague.h"
#include "npcevent.h"
#include "props.h"
#include "bms_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_security_health( "sk_human_security_health", "0", 0 );
ConVar sk_human_security_inf_continous_time( "sk_human_security_inf_continous_time", "3", 0 );
ConVar sk_human_security_inf_max_total_damage( "sk_human_security_inf_max_total_damage", "25", 0 );
ConVar sk_human_security_inf_max_continous_damage( "sk_human_security_inf_max_continous_damage", "10", 0 );
ConVar sk_human_security_inf_provoked_time( "sk_human_security_inf_provoked_time", "2", 0 );
// burst_interval = seconds between shots, burst_shot_count = shots per burst, shot_rest_interval = seconds between bursts.
ConVar sk_human_security_burst_interval_min( "sk_human_security_burst_interval_min", "0", 0 );
ConVar sk_human_security_burst_interval_max( "sk_human_security_burst_interval_max", "0", 0 );
ConVar sk_human_security_burst_shot_count_min( "sk_human_security_burst_shot_count_min", "0", 0 );
ConVar sk_human_security_burst_shot_count_max( "sk_human_security_burst_shot_count_max", "0", 0 );
ConVar sk_human_security_shot_rest_interval_min( "sk_human_security_shot_rest_interval_min", "0", 0 );
ConVar sk_human_security_shot_rest_interval_max( "sk_human_security_shot_rest_interval_max", "0", 0 );

static int AE_METROPOLICE_DRAW_PISTOL;
static int ACT_METROPOLICE_DRAW_PISTOL;

class CNPC_Human_Security : public CAI_BaseColleague
{
public:
	DECLARE_CLASS( CNPC_Human_Security, CAI_BaseColleague );
	DECLARE_DATADESC();

	virtual void Spawn()
	{
		CapabilitiesAdd( bits_CAP_MOVE_SHOOT );
		CapabilitiesAdd( bits_CAP_USE_SHOT_REGULATOR );

		BaseClass::Spawn();

		SetHealth( sk_human_security_health.GetFloat() );
		SetMaxHealth( sk_human_security_health.GetFloat() );

		OnUpdateShotRegulator();

		NPCInit();

		if ( !GetActiveWeapon() )
		{
			GiveWeapon( AllocPooledString( "weapon_glock" ) );

			if ( GetActiveWeapon() )
			{
				// Kept in the inventory but not in the hands, until AE_METROPOLICE_DRAW_PISTOL.
				GetActiveWeapon()->Holster();
				SetActiveWeapon( NULL );
				SetDesiredWeaponState( DESIREDWEAPONSTATE_HOLSTERED );
			}
		}

		m_flTotalDamage = 0;
		m_flContinuousDamage = 0;
		m_flLastInfractionTime = 0;
		m_flIgnoreNewEnemyTime = 0;
	}

	virtual void Precache()
	{
		PrecacheScriptSound( "NPC_Security.Death" );

		BaseClass::Precache();

		PropBreakablePrecacheAll( GetModelName() );
	}

	virtual void Activate()
	{
		bool bNoWeapon = ( GetActiveWeapon() == NULL );

		int iHolster = FindBodygroupByName( "holster" );
		if ( iHolster >= 0 )
		{
			SetBodygroup( iHolster, bNoWeapon ? 3 : 2 );	// 3 = pistol in the holster, 2 = empty holster
		}

		BaseClass::Activate();
	}

	virtual Class_T Classify();

	virtual void HandleAnimEvent( animevent_t *pEvent )
	{
		if ( pEvent->Event() == AE_METROPOLICE_DRAW_PISTOL )
		{
			for ( int i = 0; i < MAX_WEAPONS; i++ )
			{
				if ( m_hMyWeapons[i] )
				{
					SetActiveWeapon( m_hMyWeapons[i] );
					GetActiveWeapon()->RemoveEffects( EF_NODRAW );
					break;
				}
			}

			if ( GetActiveWeapon()->UsesClipsForAmmo1() )
			{
				GetActiveWeapon()->m_iClip1 = GetActiveWeapon()->GetMaxClip1();
			}

			ClearCondition( COND_LOW_PRIMARY_AMMO );
			ClearCondition( COND_NO_PRIMARY_AMMO );
			ClearCondition( COND_NO_SECONDARY_AMMO );

			SetDesiredWeaponState( DESIREDWEAPONSTATE_UNHOLSTERED );

			int iHolster = FindBodygroupByName( "holster" );
			if ( iHolster >= 0 )
			{
				SetBodygroup( iHolster, 2 );
			}
			return;
		}

		BaseClass::HandleAnimEvent( pEvent );
	}

	virtual void AddSceneEvent( CChoreoScene *scene, CChoreoEvent *event, CBaseEntity *pTarget );

	virtual Activity NPC_TranslateActivity( Activity activity )
	{
		if ( activity == ACT_ARM )
			return (Activity)ACT_METROPOLICE_DRAW_PISTOL;

		if ( m_NPCState != NPC_STATE_COMBAT && GetActiveWeapon() && GetActiveWeapon()->GetWeaponID() == WEAPON_GLOCK )
		{
			switch ( activity )
			{
			case ACT_RUN:
				return ACT_RUN_PISTOL;
			}
		}

		return BaseClass::NPC_TranslateActivity( activity );
	}
	virtual void GatherConditions()
	{
		BaseClass::GatherConditions();

		if ( !HasSpawnFlags( 0x8000 ) )					// 32768: don't draw the weapon automatically
		{
			if ( HasCondition( COND_NEW_ENEMY ) || HasCondition( COND_SEE_ENEMY ) )
			{
				SetDesiredWeaponState( DESIREDWEAPONSTATE_UNHOLSTERED );
			}
		}

		if ( HasCondition( COND_NEW_ENEMY ) && gpGlobals->curtime > m_flIgnoreNewEnemyTime )
		{
			m_flIgnoreNewEnemyTime = gpGlobals->curtime + 3.0f;
		}
	}

	virtual int SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
	{
		if ( failedSchedule == SCHED_MOVE_AWAY )
		if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
			return SCHED_RANGE_ATTACK1;

		return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
	}

#ifndef _MSC_VER
	inline
#endif
	bool ShouldBackAwayFromEnemy();

	virtual int TranslateSchedule( int scheduleType )
	{
		switch ( scheduleType )
		{
		case SCHED_RANGE_ATTACK1:
			if ( ShouldBackAwayFromEnemy() )
				return GetEnemy() ? SCHED_BACK_AWAY_FROM_ENEMY : SCHED_MOVE_AWAY;
			return SCHED_RANGE_ATTACK1;

		case SCHED_HIDE_AND_RELOAD:
		case SCHED_RELOAD:
			if ( ShouldBackAwayFromEnemy() )
				return SCHED_BACK_AWAY_AND_RELOAD;
			return BaseClass::TranslateSchedule( scheduleType );
		}

		return BaseClass::TranslateSchedule( scheduleType );
	}
	virtual void DeathSound( const CTakeDamageInfo &info )
	{
		if ( IsEFlagSet( EFL_IS_BEING_LIFTED_BY_BARNACLE ) )
			return;

		EmitSound( "NPC_Security.Death" );
	}

	virtual void OnUpdateShotRegulator()
	{
		BaseClass::OnUpdateShotRegulator();

		CAI_ShotRegulator *pRegulator = GetShotRegulator();

		float flBurstMin = sk_human_security_burst_interval_min.GetFloat();
		float flBurstMax = sk_human_security_burst_interval_max.GetFloat();
		pRegulator->SetBurstInterval( flBurstMin, flBurstMax );

		float flShotsMin = sk_human_security_burst_shot_count_min.GetFloat();
		float flShotsMax = sk_human_security_burst_shot_count_max.GetFloat();
		pRegulator->SetBurstShotCountRange( flShotsMin, flShotsMax );

		float flRestMin = sk_human_security_shot_rest_interval_min.GetFloat();
		float flRestMax = sk_human_security_shot_rest_interval_max.GetFloat();
		pRegulator->SetRestInterval( flRestMin, flRestMax );
	}
	// Never called: only behaviors get this call. So m_flIgnoreNewEnemyTime has no effect.
	virtual void BuildScheduleTestBitsNotActive()
	{
		if ( m_flIgnoreNewEnemyTime > gpGlobals->curtime )
		{
			DevMsg( "Ignoring new enemy!\n" );
			ClearCustomInterruptCondition( COND_NEW_ENEMY );
		}
	}

	virtual void SelectModel()
	{
		if ( GetModelName() == NULL_STRING )
		{
			SetModelName( AllocPooledString( "models/humans/guard.mdl" ) );
		}
	}

	virtual void PlayerInfractionAnyalizer( const CTakeDamageInfo &info )
	{
		if ( IsScripting() || !info.GetAttacker() || !info.GetAttacker()->IsPlayer() )
			return;

		if ( GetEnemy() && !GetEnemy()->IsPlayer() )
			return;

		if ( IsProvokedForever() )
			return;

		if ( IsOkToSpeak( SPEECH_PRIORITY ) )
		{
			SetSpeechTarget( info.GetAttacker() );
			Speak( "TLK_NOSHOOT" );
		}

		if ( IsGameEndAlly() || m_FollowBehavior.GetFollowTarget() )
			return;

		if ( info.GetDamageType() & DMG_BLAST )
			return;

		// The total is never reset, so once it reaches the limit every further hit makes the guard hostile.
		m_flTotalDamage += info.GetDamage();
		if ( m_flTotalDamage >= sk_human_security_inf_max_total_damage.GetFloat() )
		{
			m_flContinuousDamage = sk_human_security_inf_max_total_damage.GetFloat();
		}
		else if ( gpGlobals->curtime - m_flLastInfractionTime > sk_human_security_inf_continous_time.GetFloat() )
		{
			// First hit after a pause: starts a new count.
			if ( info.GetDamage() < sk_human_security_inf_max_continous_damage.GetFloat() )
			{
				m_flContinuousDamage = info.GetDamage();
				m_flLastInfractionTime = gpGlobals->curtime;
				return;
			}
		}

		if ( m_flContinuousDamage >= sk_human_security_inf_max_continous_damage.GetFloat() )
		{
			BecomeProvoked( info.GetAttacker(), sk_human_security_inf_provoked_time.GetFloat() );
		}

		// Added after the test above, so the hit that crosses the limit is still forgiven.
		m_flContinuousDamage += info.GetDamage();
		m_flLastInfractionTime = gpGlobals->curtime;
	}

	enum
	{
		SCHED_BACK_AWAY_AND_RELOAD = BaseClass::NEXT_SCHEDULE,
	};

	DEFINE_CUSTOM_AI;

private:
	float	m_flLastInfractionTime;		// 0x1544
	float	m_flTotalDamage;			// 0x1548
	float	m_flContinuousDamage;		// 0x154c
	float	m_flIgnoreNewEnemyTime;		// 0x1550
	// sizeof 5460 (0x1554)
};



// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Security )	// base CAI_BaseColleague
	DEFINE_USEFUNC( Use ),
END_DATADESC()

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_security, CNPC_Human_Security )

	DECLARE_ANIMEVENT( AE_METROPOLICE_DRAW_PISTOL )

	DECLARE_ACTIVITY( ACT_METROPOLICE_DRAW_PISTOL )

	DEFINE_SCHEDULE
	(
		SCHED_BACK_AWAY_AND_RELOAD,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE						SCHEDULE:SCHED_RELOAD"
		"		TASK_STOP_MOVING							0"
		"		TASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION	0"
		"		TASK_FIND_BACKAWAY_FROM_SAVEPOSITION		0"
		"		TASK_WALK_PATH_TIMED						2.0"
		"		TASK_WAIT_FOR_MOVEMENT						0"
		"		TASK_STOP_MOVING							0"
		"		TASK_RELOAD									0"
		"	Interrupts"
		"		COND_ENEMY_DEAD"
	)

AI_END_CUSTOM_NPC()

LINK_ENTITY_TO_CLASS( npc_human_security, CNPC_Human_Security );	// sizeof 5460

inline Class_T CNPC_Human_Security::Classify()
{
	return IsGameEndAlly() ? CLASS_PLAYER_ALLY_VITAL : CLASS_PLAYER_ALLY;
}

inline void CNPC_Human_Security::AddSceneEvent( CChoreoScene *scene, CChoreoEvent *event, CBaseEntity *pTarget )
{
	BaseClass::AddSceneEvent( scene, event, pTarget );
}

#ifndef _MSC_VER
inline
#endif
bool CNPC_Human_Security::ShouldBackAwayFromEnemy()
{
	if ( GetEnemy() )
	{
		// Not when standing more than 16 units above the enemy.
		if ( GetAbsOrigin().z - GetEnemy()->GetAbsOrigin().z <= 16.0f )
			return ( GetAbsOrigin() - GetEnemy()->GetAbsOrigin() ).Length() <= 128.0f;
	}
	return false;
}

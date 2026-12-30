//========= Copyright Valve Corporation, All rights reserved. ============//

// npc_human_medic: a marine with an MP5 who heals wounded squadmates. The fighting is in ai_basemarine.cpp, the
// healing in ai_behavior_heal.cpp. Shipped values (skill.cfg):
// - Health 50 (sk_human_medic_health).
// - Heals members of the same squad only, when they are at or below 85 health (sk_human_medic_min_target_health) and
//   within 64 units (sk_human_medic_heal_distance), then waits 12 s (sk_human_medic_heal_recharge_time).
// - In single player, drops a health kit on death if the player is below 50 health.
#include "cbase.h"
#include "ai_basemarine.h"
#include "ai_behavior_heal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_human_medic_health( "sk_human_medic_health", "0", 0 );
ConVar sk_human_medic_heal_amount( "sk_human_medic_health_amount", "0", 0 );	// not used, see Spawn()
ConVar sk_human_medic_heal_recharge_time( "sk_human_medic_heal_recharge_time", "0", 0 );
ConVar sk_human_medic_min_target_health( "sk_human_medic_min_target_health", "0", 0 );
ConVar sk_human_medic_heal_distance( "sk_human_medic_heal_distance", "0", 0 );

extern Activity ACT_HEAL;

static int ACT_CIT_HEAL;

class CNPC_Human_Medic : public CAI_BaseMarine
{
public:
	DECLARE_CLASS( CNPC_Human_Medic, CAI_BaseMarine );

	virtual void Spawn()
	{
		BaseClass::Spawn();

		SetHealth( sk_human_medic_health.GetInt() );
		SetMaxHealth( sk_human_medic_health.GetInt() );

		// This passes the medic's own health, so each heal gives 50. sk_human_medic_health_amount (30 shipped) does nothing.
		m_HealBehavior.SetHealAmount( sk_human_medic_health.GetInt() );
		m_HealBehavior.SetHealthThreshold( sk_human_medic_min_target_health.GetFloat() );
		m_HealBehavior.SetHealRearmTime( sk_human_medic_heal_recharge_time.GetFloat() );
		m_HealBehavior.SetMaxHealDistance( sk_human_medic_heal_distance.GetFloat() );
	}

	virtual void Event_Killed( const CTakeDamageInfo &info )
	{
		if ( gpGlobals->maxClients <= 1 )
		{
			CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
			if ( pPlayer && pPlayer->m_iHealth < 50.0f )
			{
				CBaseEntity::Create( "item_healthkit", GetAbsOrigin(), GetAbsAngles() );
			}
		}

		BaseClass::Event_Killed( info );
	}

	virtual Activity NPC_TranslateActivity( Activity eNewActivity )
	{
		if ( eNewActivity == ACT_HEAL )
			return (Activity)ACT_CIT_HEAL;

		return BaseClass::NPC_TranslateActivity( eNewActivity );
	}

	virtual WeaponProficiency_t CalcWeaponProficiency( CBaseCombatWeapon *pWeapon );
	virtual bool IsMedic();

	virtual void SpeakSentence( int sentenceType )
	{
		switch ( sentenceType )
		{
		case 2:											// sent by CAI_BehaviorHeal when a heal starts
			Speak( "TLK_HEAL" );
			break;

		default:
			BaseClass::SpeakSentence( sentenceType );
			break;
		}
	}

	virtual bool ShouldMoveAndShoot()
	{
		if ( m_HealBehavior.IsHealing() )
			return false;

		return BaseClass::ShouldMoveAndShoot();
	}

	virtual bool CreateBehaviors();

	virtual bool ShouldBehaviorSelectSchedule( CAI_BehaviorBase *pBehavior )
	{
		if ( pBehavior == &m_HealBehavior )
		{
#ifdef _MSC_VER
			if ( !m_HealBehavior.IsAvailableToHeal() )
				return false;

			CBaseEntity *pTarget = m_HealBehavior.FindHealTarget();
			if ( !pTarget || !m_HealBehavior.ShouldHealTarget( pTarget ) )
				return false;

			return true;
#else
			CBaseEntity *pTarget;
			if ( m_HealBehavior.IsAvailableToHeal() && ( pTarget = m_HealBehavior.FindHealTarget() ) != NULL )
				return m_HealBehavior.ShouldHealTarget( pTarget );

			return false;
#endif
		}

		return BaseClass::ShouldBehaviorSelectSchedule( pBehavior );
	}

	DEFINE_CUSTOM_AI;

private:
	CAI_BehaviorHeal	m_HealBehavior;	// 0x14a8
	// sizeof 5328 (0x14d0)
};

WeaponProficiency_t CNPC_Human_Medic::CalcWeaponProficiency( CBaseCombatWeapon *pWeapon )
{
	return WEAPON_PROFICIENCY_POOR;
}

bool CNPC_Human_Medic::IsMedic()
{
	return true;
}

bool CNPC_Human_Medic::CreateBehaviors()
{
	AddBehavior( &m_HealBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_medic, CNPC_Human_Medic )

	DECLARE_ACTIVITY( ACT_CIT_HEAL )

AI_END_CUSTOM_NPC()

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

LINK_ENTITY_TO_CLASS( npc_human_medic, CNPC_Human_Medic );	// sizeof 5328



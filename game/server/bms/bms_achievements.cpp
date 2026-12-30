//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Achievements. Those with ACH_LISTEN_MAP_EVENTS are given by the maps through a logic_achievement
//			entity, those with ACH_LISTEN_KILL_EVENTS here in code. Misspelt names such as BMS_PROFILIC_POPPER
//			are the real IDs, so don't correct them.
//
//=============================================================================//

#include "cbase.h"
#include "baseachievement.h"
#include "ai_basenpc.h"
#include "AI_Criteria.h"
#include "ai_squad.h"
#include "npc_xontroller.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sk_ammo_energy_max;

//-----------------------------------------------------------------------------
class CAchievementFlavorTransformation : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementFlavorTransformation, 2, "BMS_FLAVOR_TRANSFORMATION", 1 );

//-----------------------------------------------------------------------------
class CAchievementPressTheirButtons : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementPressTheirButtons, 3, "BMS_PRESS_THEIR_BUTTONS", 1 );

//-----------------------------------------------------------------------------
class CAchievementBrownianMotion : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementBrownianMotion, 4, "BMS_BROWN_MOTION", 1 );

//-----------------------------------------------------------------------------
class CAchievementMegaHertz : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetInflictorFilter( "grenade_frag" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		AI_CriteriaSet set;
		pInflictor->AppendContextToCriteria( set );
		int iKills = atoi( set.GetValue( set.FindCriterionIndex( "kills" ) ) ) + 1;
		if ( iKills == 5 )
		{
			IncrementCount();
		}
		pInflictor->AddContext( UTIL_VarArgs( "kills:%i", iKills ) );
	}
};
DECLARE_ACHIEVEMENT( CAchievementMegaHertz, 5, "BMS_MEGA_HERTZ", 1 );

//-----------------------------------------------------------------------------
class CAchievementIndigestion : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_barnacle" );
		SetInflictorFilter( "grenade_satchel" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementIndigestion, 6, "BMS_INDIGESTION", 1 );

//-----------------------------------------------------------------------------
class CAchievementFriendsLikeThese : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL );
		SetInflictorFilter( "npc_snark" );
		SetVictimFilter( "player" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( pVictim == pAttacker )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementFriendsLikeThese, 7, "BMS_FRIENDS_LIKE_THESE", 1 );

//-----------------------------------------------------------------------------
class CAchievementNuclearFishin : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_ichthyosaur" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( pInflictor && ( FClassnameIs( pInflictor, "weapon_gluon" ) || FClassnameIs( pInflictor, "weapon_tau" ) ) )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementNuclearFishin, 8, "BMS_NUCLEAR_FISHIN", 1 );

//-----------------------------------------------------------------------------
class CAchievementResonanceProcrastinator : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementResonanceProcrastinator, 9, "BMS_RESONANCE_PROCRASTINATOR", 1 );

//-----------------------------------------------------------------------------
class CAchievementEthicallyQuestionable : public CBaseAchievement
{
	virtual void Init()
	{
		static const char *pszComponentNames[] =
		{
			"BMS_EQ_EHT_TEST",
			"BMS_EQ_SNARK_TEST",
			"BMS_EQ_ZAPPER_TEST",
			"BMS_EQ_CES_TEST",
			"BMS_EQ_PRIMELASER_TEST",
		};
		m_pszComponentNames = pszComponentNames;
		m_iNumComponents = ARRAYSIZE( pszComponentNames );
		SetFlags( ACH_LISTEN_COMPONENT_EVENTS | ACH_HAS_COMPONENTS | ACH_SAVE_GLOBAL );
		SetGoal( m_iNumComponents );
		SetComponentPrefix( "BMS_EQ_" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementEthicallyQuestionable, 10, "BMS_ETHICALLY_QUESTIONABLE", 1 );

//-----------------------------------------------------------------------------
class CAchievemenKillItWithFire : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL );
		SetVictimFilter( "npc_headcrab" );
		SetInflictorFilter( "entityflame" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		AI_CriteriaSet set;
		pVictim->AppendContextToCriteria( set );
		if ( FStrEq( "player", set.GetValue( set.FindCriterionIndex( "ignitedby" ) ) ) )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievemenKillItWithFire, 11, "BMS_KILL_IT_WITH_FIRE", 1 );

//-----------------------------------------------------------------------------
class CAchievementLittleFriend : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 10 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetInflictorFilter( "npc_snark" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementLittleFriend, 12, "BMS_LITTLE_FRIEND", 1 );

//-----------------------------------------------------------------------------
class CAchievementCaffeineFreak : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 20 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}

	virtual void ListenForEvents()
	{
		ListenForGameEvent( "player_soda_machine" );
	}

	virtual void FireGameEvent_Internal( IGameEvent *event )
	{
		if ( !Q_strcmp( event->GetName(), "player_soda_machine" ) )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementCaffeineFreak, 13, "BMS_CAFFEINE_FREAK", 1 );

//-----------------------------------------------------------------------------
class CAchievementKineticRepulsion : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_human_*" );
		SetInflictorFilter( "grenade_frag" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( pInflictor->GetOwnerEntity() == pVictim )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementKineticRepulsion, 14, "BMS_KINETIC_REPULSION", 1 );

//-----------------------------------------------------------------------------
class CAchievementPrematureExpulsion : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_SAVE_GLOBAL );
	}

	virtual void ListenForEvents()
	{
		ListenForGameEvent( "weapon_gluon_fired" );
	}

	virtual void FireGameEvent_Internal( IGameEvent *event )
	{
		if ( !FStrEq( "weapon_gluon_fired", event->GetName() ) )
			return;

		if ( event->GetFloat( "ammo_used" ) >= sk_ammo_energy_max.GetInt() )
		{
			CBaseEntity *pOwner = UTIL_EntityByIndex( event->GetInt( "owner" ) );
			if ( pOwner && pOwner->IsPlayer() )
			{
				IncrementCount();
			}
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementPrematureExpulsion, 15, "BMS_CHARGING_MY_LASER", 1 );

//-----------------------------------------------------------------------------
class CAchievementGrayMatterPropulsion : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 20 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetInflictorFilter( "weapon_357" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		CBaseCombatCharacter *pCombatCharacter = pVictim->MyCombatCharacterPointer();
		if ( pCombatCharacter && pCombatCharacter->LastHitGroup() == HITGROUP_HEAD )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementGrayMatterPropulsion, 16, "BMS_GRAY_MATTER_PROPULSION", 1 );

//-----------------------------------------------------------------------------
class CAchievementPermeableInfrastructure : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementPermeableInfrastructure, 17, "BMS_PERMEABLE_INFRASTRUCTURE", 1 );

//-----------------------------------------------------------------------------
class CAchievementCalculatedTrajectory : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 10 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_headcrab" );
		SetInflictorFilter( "weapon_shotgun" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( !( pVictim->GetFlags() & FL_ONGROUND ) )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementCalculatedTrajectory, 18, "BMS_CALCULATED_TRAJECTORY", 1 );

//-----------------------------------------------------------------------------
class CAchievementDeadReckoning : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_human_assassin" );
		SetInflictorFilter( "weapon_357" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementDeadReckoning, 19, "BMS_DEAD_RECKONING", 1 );

//-----------------------------------------------------------------------------
class CAchievementCentripetalAttraction : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 20 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetInflictorFilter( "grenade_hornet" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementCentripetalAttraction, 20, "BMS_CENTRIPETAL_ATTRACTION", 1 );

//-----------------------------------------------------------------------------
class CAchievementDigitalWizardry : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 10 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL );
		SetAttackerFilter( "npc_sentry_ground" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( !pVictim || pVictim->IsPlayer() )
			return;

		AI_CriteriaSet set;
		pAttacker->AppendContextToCriteria( set );
		if ( FStrEq( set.GetValue( set.FindCriterionIndex( "hackedby" ) ), "player" ) )
		{
			IncrementCount();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementDigitalWizardry, 21, "BMS_DIGITAL_WIZARDRY", 1 );

//-----------------------------------------------------------------------------
class CAchievementRareSpecimen : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementRareSpecimen, 22, "BMS_RARE_SPECIMEN", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementProphylacticSuggested : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL );
		SetVictimFilter( "player" );
		SetInflictorFilter( "npc_headcrab" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementProphylacticSuggested, 23, "BMS_PROPHYLACTIC_SUGGESTED", 1 );

//-----------------------------------------------------------------------------
class CAchievementQuantumCapacitance : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_SAVE_GLOBAL );
	}

	virtual void ListenForEvents()
	{
		ListenForGameEvent( "weapon_tau_overcharged" );
	}

	virtual void FireGameEvent_Internal( IGameEvent *event )
	{
		if ( FStrEq( "weapon_tau_overcharged", event->GetName() ) )
		{
			CBaseEntity *pOwner = UTIL_EntityByIndex( event->GetInt( "owner" ) );
			if ( pOwner && pOwner->IsPlayer() )
			{
				IncrementCount();
			}
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementQuantumCapacitance, 24, "BMS_QUANTUM_CAPACITANCE", 1 );

//-----------------------------------------------------------------------------
class CAchievementHyperSaturationConundrum : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( !pVictim || !pVictim->IsPlayer() )
			return;

		if ( !( event->GetInt( "damagebits" ) & DMG_DROWN ) )
			return;

		if ( V_strncmp( STRING( gpGlobals->mapname ), "bm_c3a2", 7 ) )
			return;

		IncrementCount();
	}
};
DECLARE_ACHIEVEMENT( CAchievementHyperSaturationConundrum, 25, "BMS_HYPER_SATURATION_CONUNDRUM", 1 );

//-----------------------------------------------------------------------------
class CAchievementUnifiedCouplingTheorum : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 10 );
		SetFlags( ACH_SAVE_GLOBAL );
	}

	virtual void ListenForEvents()
	{
		ListenForGameEvent( "npc_barnacle_grab_victim" );
	}

	virtual void FireGameEvent_Internal( IGameEvent *event )
	{
		if ( FStrEq( "npc_barnacle_grab_victim", event->GetName() ) )
		{
			CBaseEntity *pVictim = UTIL_EntityByIndex( event->GetInt( "victim" ) );
			if ( pVictim && FClassnameIs( pVictim, "npc_headcrab" ) )
			{
				IncrementCount();
			}
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementUnifiedCouplingTheorum, 26, "BMS_COUPLING_THEORUM", 1 );

//-----------------------------------------------------------------------------
class CAchievementProfilicPopper : public CBaseAchievement
{
	virtual void Init()
	{
		static const char *pszComponentNames[] =
		{
			"BMS_PROFILIC_0",
			"BMS_PROFILIC_1",
			"BMS_PROFILIC_2",
			"BMS_PROFILIC_3",
			"BMS_PROFILIC_4",
			"BMS_PROFILIC_5",
			"BMS_PROFILIC_6",
			"BMS_PROFILIC_7",
			"BMS_PROFILIC_8",
			"BMS_PROFILIC_9",
			"BMS_PROFILIC_10",
			"BMS_PROFILIC_11",
			"BMS_PROFILIC_12",
			"BMS_PROFILIC_13",
			"BMS_PROFILIC_14",
			"BMS_PROFILIC_15",
			"BMS_PROFILIC_16",
			"BMS_PROFILIC_17",
			"BMS_PROFILIC_18",
			"BMS_PROFILIC_19",
			"BMS_PROFILIC_20",
			"BMS_PROFILIC_21",
			"BMS_PROFILIC_22",
			"BMS_PROFILIC_23",
			"BMS_PROFILIC_24",
			"BMS_PROFILIC_25",
			"BMS_PROFILIC_26",
			"BMS_PROFILIC_27",
			"BMS_PROFILIC_28",
			"BMS_PROFILIC_29",
			"BMS_PROFILIC_30",
			"BMS_PROFILIC_31",
			"BMS_PROFILIC_32",
			"BMS_PROFILIC_33",
			"BMS_PROFILIC_34",
			"BMS_PROFILIC_35",
			"BMS_PROFILIC_36",
			"BMS_PROFILIC_37",
			"BMS_PROFILIC_38",
			"BMS_PROFILIC_39",
			"BMS_PROFILIC_40",
			"BMS_PROFILIC_41",
			"BMS_PROFILIC_42",
			"BMS_PROFILIC_43",
			"BMS_PROFILIC_44",
			"BMS_PROFILIC_45",
			"BMS_PROFILIC_46",
			"BMS_PROFILIC_47",
			"BMS_PROFILIC_48",
			"BMS_PROFILIC_49",
			"BMS_PROFILIC_50",
			"BMS_PROFILIC_51",
			"BMS_PROFILIC_52",
			"BMS_PROFILIC_53",
			"BMS_PROFILIC_54",
			"BMS_PROFILIC_55",
			"BMS_PROFILIC_56",
			"BMS_PROFILIC_57",
			"BMS_PROFILIC_58",
			"BMS_PROFILIC_59",
			"BMS_PROFILIC_60",
			"BMS_PROFILIC_61",
			"BMS_PROFILIC_62",
			"BMS_PROFILIC_63",
		};
		m_pszComponentNames = pszComponentNames;
		m_iNumComponents = ARRAYSIZE( pszComponentNames );
		SetFlags( ACH_LISTEN_COMPONENT_EVENTS | ACH_HAS_COMPONENTS | ACH_SAVE_GLOBAL );
		SetGoal( m_iNumComponents );
		SetComponentPrefix( "BMS_PROFILIC_" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementProfilicPopper, 27, "BMS_PROFILIC_POPPER", 1 );

//-----------------------------------------------------------------------------
class CAchievementPhdPacifism : public CBaseAchievement
{
	virtual void Init()
	{
		static const char *pszComponentNames[] =
		{
			"BMS_PHD_c4a3a",
			"BMS_PHD_c4a3b",
			"BMS_PHD_c4a3b1",
			"BMS_PHD_c4a3b2",
			"BMS_PHD_c4a3c",
			"BMS_PHD_c4a3c1",
			"BMS_PHD_c4a3c2",
		};
		m_pszComponentNames = pszComponentNames;
		m_iNumComponents = ARRAYSIZE( pszComponentNames );
		SetFlags( ACH_LISTEN_COMPONENT_EVENTS | ACH_HAS_COMPONENTS | ACH_SAVE_GLOBAL );
		SetGoal( m_iNumComponents );
		SetComponentPrefix( "BMS_PHD_" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementPhdPacifism, 28, "BMS_PHD_PACIFISM", 1 );

//-----------------------------------------------------------------------------
class CAchievementRarestSpecimen : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementRarestSpecimen, 29, "BMS_RAREREST_SPECIMEN", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementOneStepAhead : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 10 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetInflictorFilter( "grenade_tripmine" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementOneStepAhead, 30, "BMS_ONE_STEP_AHEAD", 1 );

//-----------------------------------------------------------------------------
class CAchievementStealthTech : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementStealthTech, 31, "BMS_STEALTH_TECH", 1 );

//-----------------------------------------------------------------------------
class CAchievementXenWen : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementXenWen, 32, "BMS_XEN_WEN", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementBrainsBrawn : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementBrainsBrawn, 33, "BMS_BRAIN_BRAWN", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementLessConseq : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementLessConseq, 34, "BMS_LESS_THAN_DES_CONSEQUENCES", 1 );

//-----------------------------------------------------------------------------
class CAchievementOrbitalTraj : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementOrbitalTraj, 35, "BMS_ORBITAL_TRAJ", 1 );

//-----------------------------------------------------------------------------
class CAchievementFollowingRules : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementFollowingRules, 36, "BMS_FOLLOWING_RULES", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementDocSign : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementDocSign, 37, "BMS_DOCTORS_SIGN", 1 );

//-----------------------------------------------------------------------------
class CAchievementGonGlider : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
		SetMapNameFilter( "bm_c4a2a" );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementGonGlider, 38, "BMS_GLIDER", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementPostMortem : public CBaseAchievement
{
	virtual void Init()
	{
		static const char *pszComponentNames[] =
		{
			"BMS_PM_1",
			"BMS_PM_2",
			"BMS_PM_3",
			"BMS_PM_4",
			"BMS_PM_5",
			"BMS_PM_6",
			"BMS_PM_7",
		};
		m_pszComponentNames = pszComponentNames;
		m_iNumComponents = ARRAYSIZE( pszComponentNames );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_LISTEN_COMPONENT_EVENTS | ACH_HAS_COMPONENTS | ACH_SAVE_GLOBAL );
		SetGoal( m_iNumComponents );
		SetComponentPrefix( "BMS_PM_" );
	}
};
DECLARE_ACHIEVEMENT( CAchievementPostMortem, 39, "BMS_POST_MORTEM", 1 );

//-----------------------------------------------------------------------------
class CAchievementThePlan : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementThePlan, 40, "BMS_THE_PLAN", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementUnquesEthical : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementUnquesEthical, 41, "BMS_UNQUES_ETHICAL", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementContestPropellant : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementContestPropellant, 42, "BMS_CONTEST_PROPELLENT", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementContestLaserImmune : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementContestLaserImmune, 43, "BMS_LASER_IMMUNIZATION", 1 );

//-----------------------------------------------------------------------------
class CAchievementDecathlonWin : public CFailableAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}

	virtual void ListenForEvents()
	{
		ListenForGameEvent( "npc_garg_damaged_player" );
	}

	virtual const char *GetActivationEventName() { return "BMS_DECATHLON_WIN_ACTIVATION"; }

	virtual const char *GetEvaluationEventName() { return "BMS_DECATHLON_WIN_EVALUATION"; }

	virtual void FireGameEvent_Internal( IGameEvent *event )
	{
		if ( FStrEq( "npc_garg_damaged_player", event->GetName() ) )
		{
			SetFailed();
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementDecathlonWin, 44, "BMS_DECATHLON_WIN", 1 );

//-----------------------------------------------------------------------------
class CAchievementAntiMatterOverMind : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_KILL_EVENTS | ACH_SAVE_GLOBAL | ACH_FILTER_ATTACKER_IS_PLAYER | ACH_FILTER_VICTIM_IS_PLAYER_ENEMY );
		SetVictimFilter( "npc_xontroller" );
	}

	virtual void Event_EntityKilled( CBaseEntity *pVictim, CBaseEntity *pAttacker, CBaseEntity *pInflictor, IGameEvent *event )
	{
		if ( pInflictor )
		{
			CNPC_Xontroller *pXontroller = dynamic_cast< CNPC_Xontroller * >( pVictim );
			if ( pXontroller )
			{
				if ( pXontroller->IsKillerPacifistic() )
					IncrementCount();
			}
		}
	}
};
DECLARE_ACHIEVEMENT( CAchievementAntiMatterOverMind, 45, "BMS_ANTI_MATTER_OVER_MIND", 1 );

//-----------------------------------------------------------------------------
class CAchievementSpecimenGG : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementSpecimenGG, 46, "BMS_SPECIMEN_GG", 1 );

//-----------------------------------------------------------------------------
class CAchievementLateForWork : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementLateForWork, 47, "BMS_LATE_FOR_WORK", 1 );

//-----------------------------------------------------------------------------
class CAchievementLimitlessPotential : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementLimitlessPotential, 48, "BMS_LIMITLES_POTENTIAL", 1 );

//-----------------------------------------------------------------------------
class CAchievementAntiClimax : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT( CAchievementAntiClimax, 49, "BMS_ANTICLIMAX", 1 );

//-----------------------------------------------------------------------------
class CAchievementPrecipitation : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementPrecipitation, 50, "BMS_PRECIPITATION", NULL, 1, true );

//-----------------------------------------------------------------------------
class CAchievementBMSWellDone : public CBaseAchievement
{
	virtual void Init()
	{
		SetGoal( 1 );
		SetFlags( ACH_LISTEN_MAP_EVENTS | ACH_SAVE_GLOBAL );
	}
};
DECLARE_ACHIEVEMENT_( CAchievementBMSWellDone, 51, "BMS_WELL_DONE", NULL, 1, true );

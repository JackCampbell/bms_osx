//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Everything the HECU marines share: npc_human_grunt, _grenadier, _medic and _commander.
//			Their own files hold little more than health. npc_hecu_marine.cpp is a different, unrelated NPC.
//
//			Gun		MP5 up to 2048 units, shotgun 24 to 512 (set in the weapon's constructor). Damage, spread
//					and burst size are "npc_attack" in the weapon's .dmx. Reloading is free: ammo never runs out.
//			Kick	within 56 units, up to 37.5 degrees off centre: npc_marines_melee_dmg, 20 shipped (skill.cfg)
//			Frag	within 1536 units, if no squadmate is within 250 of the target. 60 damage, 200 radius
//					(sk_detenator_frag_npc_*, skill.cfg)
//			MP5 grenade	commander only, 256 to 2048 units. Same damage as the player's (sk_detenator_mp5_plr_*)
//
//			SelectSchedule() decides what to do and TranslateSchedule() picks the variant, with a lot of dice
//			rolls. "Cat and mouse" is the usual fallback: step out of the enemy's sight, wait, shoot when lined up.
//
//=============================================================================//

#include "cbase.h"
#include "ai_hull.h"
#include "ai_navigator.h"
#include "ai_motor.h"
#include "ai_squadslot.h"
#include "ai_squad.h"
#include "ai_route.h"
#include "ai_interactions.h"
#include "ai_tacticalservices.h"
#include "soundent.h"
#include "game.h"
#include "npcevent.h"
#include "ai_basemarine.h"
#include "activitylist.h"
#include "player.h"
#include "basecombatweapon.h"
#include "basegrenade_shared.h"
#include "vstdlib/random.h"
#include "engine/IEngineSound.h"
#include "globals.h"
#include "ndebugoverlay.h"
#include "gamerules.h"
#include "sceneentity.h"
#include "props.h"
#include "ai_sentence.h"
#include "ai_network.h"
#include "ai_node.h"
#include "ai_hint.h"
#include "bms_basedetenator.h"
#include "bms_basegrenade.h"
#include "gamesystem_tacticalawareness.h"
#include "fmtstr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
FORCEINLINE bool IsValidPoint( const Vector &v ) { return v.IsValid(); }



















// cfg/skill.cfg sets the melee, crouch and movement values, so changing their defaults here does nothing
ConVar npc_marines_melee_dmg( "npc_marines_melee_dmg", "0", 0 );
ConVar npc_marines_melee_viewpunch( "npc_marines_melee_viewpunch", "0", 0 );
ConVar npc_marines_crouch( "npc_marines_crouch", "1", 0 );	// not read by any code
ConVar npc_marines_crouch_delay( "npc_marines_crouch_delay", "5", 0 );	// not read by any code
ConVar npc_marines_crouch_min_dist( "npc_marines_crouch_min_dist", "360", 0 );	// only crouches to shoot if the enemy is further than this
ConVar npc_marines_crouch_min_health( "npc_marines_crouch_min_health", "15", 0 );	// not read by any code
ConVar npc_marines_movement_speed( "npc_marines_movement_speed", "1.0", 0 );	// multiplies walk and run speed; 1.25 shipped (skill.cfg)
ConVar npc_marines_grenade_throw_speed( "npc_marines_grenade_throw_speed", "650", 0 );	// units/s; if that can't reach, a high toss is tried
ConVar npc_marines_grenade_throw_timer( "npc_marines_grenade_throw_timer", "3.5", 0 );	// fuse, seconds from the throw
ConVar npc_marines_grenade_flush_time( "npc_marines_grenade_flush_time", "3.0", 0 );	// flushes out an enemy lost from sight for at most this long...
ConVar npc_marines_grenade_throw_dist( "npc_marines_grenade_throw_dist", "256", 0 );	// ...who is still this close to where they were last seen. Not the throwing range.
ConVar npc_marines_min_grenade_clear_dist( "npc_marines_min_grenade_clear_dist", "250", 0 );	// no frag if a squadmate is this close to the target
ConVar npc_marines_detenator_mp5_airspeed( "npc_marines_detenator_mp5_airspeed", "650", 0 );	// units/s of the commander's MP5 grenade
ConVar npc_marines_limp_health( "npc_marines_limp_health", "20", 0 );	// not read by any code
ConVar npc_marines_max_concurrent_charges( "npc_marines_max_concurrent_charges", "2", 0 );	// not read by any code
ConVar npc_marines_time_between_charges( "npc_marines_time_between_charges", "5", 0 );	// not read by any code

//-----------------------------------------------------------------------------
// Meant to limit how many marines charge at once. Nothing ever adds a marine to the list, so it has no effect.
//-----------------------------------------------------------------------------
class CAI_MarineChargeManager : public CAutoGameSystem
{
public:
	virtual void LevelShutdownPostEntity()
	{
		m_ChargingMarines.Purge();
	}

#ifdef _MSC_VER
	bool IsMarineCharging( CAI_BaseMarine *pMarine );
	void RemoveChargingMarine( CAI_BaseMarine *pMarine );
#endif

	float m_flLastChargeTime;
	CUtlLinkedList< CAI_BaseMarine *, unsigned short > m_ChargingMarines;
};

CAI_MarineChargeManager g_AiMarineChargeManager;

int g_fCombineQuestion;				// true if an idle grunt asked a question. Cleared when someone answers. YUCK old global from grunt code

#define MARINE_EYE_STANDING_POSITION	Vector( 0, 0, 66 )
#define MARINE_EYE_CROUCHING_POSITION	Vector( 0, 0, 40 )

//-----------------------------------------------------------------------------
// Interactions
//-----------------------------------------------------------------------------
int	g_interactionCombineBash		= 0; // melee bash attack

//=========================================================
// Marine's Anim Events Go Here
//=========================================================
#define COMBINE_AE_RELOAD			( 2 )
#define COMBINE_AE_KICK				( 3 )
#define COMBINE_AE_AIM				( 4 )				// really the commander's MP5 grenade shot
#define COMBINE_AE_GREN_TOSS		( 7 )
#define COMBINE_AE_GREN_LAUNCH		( 8 )				// needs a "weapon_grenadelauncher", which the game doesn't have
#define COMBINE_AE_GREN_DROP		( 9 )
#define COMBINE_AE_CAUGHT_ENEMY		( 10) // grunt established sight with an enemy (player only) that had previously eluded the squad.

int COMBINE_AE_BEGIN_ALTFIRE;
int COMBINE_AE_ALTFIRE;

//=========================================================
// Marine activities
//=========================================================
Activity ACT_COMBINE_THROW_GRENADE;
Activity ACT_COMBINE_LAUNCH_GRENADE;
Activity ACT_COMBINE_BUGBAIT;
Activity ACT_COMBINE_AR2_ALTFIRE;
Activity ACT_WALK_EASY;
Activity ACT_WALK_MARCH;

// -----------------------------------------------
//	> Squad slots
// -----------------------------------------------
enum SquadSlot_T
{	
	SQUAD_SLOT_GRENADE1 = LAST_SHARED_SQUADSLOT,		// one frag thrower at a time per squad
	SQUAD_SLOT_GRENADE2,								// never taken
	SQUAD_SLOT_ATTACK_OCCLUDER,							// shooting at breakable cover
	SQUAD_SLOT_OVERWATCH,								// waiting for a turn while others hold the attack slots
};

// These change nothing: no code picks a schedule by variant, and Spawn() overwrites the map's "tacticalvariant" value
enum TacticalVariant_T
{
	TACTICAL_VARIANT_DEFAULT = 0,
	TACTICAL_VARIANT_PRESSURE_ENEMY,				// Always try to close in on the player.
	TACTICAL_VARIANT_PRESSURE_ENEMY_UNTIL_CLOSE,	// Act like VARIANT_PRESSURE_ENEMY, but go to VARIANT_DEFAULT once within 30 feet
};

#define bits_MEMORY_PAIN_LIGHT_SOUND		bits_MEMORY_CUSTOM1
#define bits_MEMORY_PAIN_HEAVY_SOUND		bits_MEMORY_CUSTOM2
#define bits_MEMORY_PLAYER_HURT				bits_MEMORY_CUSTOM3

#define SF_MARINE_NO_LOOK				( 1 << 16 )		// 65536: takes no enemies from squadmates, loses one that eluded the squad; LookOff/LookOn inputs
#define SF_MARINE_KEEP_SPAWN_WEAPON		( 1 << 15 )		// 32768: skips SelectWeapon(), which is what hands a grenadier the RPG
#define SF_MARINE_NO_FREEMAN_LINES		( 1 << 18 )		// 262144: sets response criterion "freemanlines" to 0

#define MARINE_EXPRESSIONS_PER_STATE	1				// so every state uses the first scene, the idle one

const char *MarineExpressions[] =
{
	"scenes/Expressions/colleague_normal_idle_01.vcd",
	"scenes/Expressions/colleague_angry_alert_01.vcd",
	"scenes/Expressions/colleague_angry_combat_01.vcd",
};

// Times are minimum/maximum seconds: for the category (all marines), the category (this marine), then the concept
// (all marines). For the concept only the minimum is used. What is said is in scripts/talker/npc_human_*.txt.
ConceptInfo_t HGRUNT_CONCEPT_INFO[] =
{
	{ "TLK_HG_GREN",		SPEECH_IMPORTANT,	-1, -1, -1, -1,  5,  7, AICF_DEFAULT,			},
	{ "TLK_HG_ALERT",		SPEECH_IMPORTANT,	-1, -1, -1, -1, 15, 30, AICF_PROPAGATE_SPOKEN,	},
	{ "TLK_HG_THROW",		SPEECH_PRIORITY,	-1, -1, -1, -1, -1, -1, AICF_DEFAULT,			},
	{ "TLK_HG_TAUNT",		SPEECH_IMPORTANT,	-1, -1, -1, -1, 15, 24, AICF_DEFAULT,			},
	{ "TLK_HG_IDLE",		SPEECH_IDLE,		-1, -1, -1, -1, 15, 30, AICF_PROPAGATE_SPOKEN,	},
	{ "TLK_HG_ANSWER",		SPEECH_IMPORTANT,	-1, -1, -1, -1, -1, -1, AICF_ANSWER,			},
	{ "TLK_HG_HURTARM",		SPEECH_PRIORITY,	-1, -1, -1, -1, 0.7, 1.5, AICF_DEFAULT,		},
	{ "TLK_HG_HURTLEG",		SPEECH_PRIORITY,	-1, -1, -1, -1, 0.7, 1.5, AICF_DEFAULT,		},
	{ "TLK_HG_MEDIC",		SPEECH_IMPORTANT,	-1, -1,  3,  5, 15, 30, AICF_DEFAULT,			},
	{ "TLK_HG_CHARGE",		SPEECH_PRIORITY,	-1, -1, -1, -1, 15, 45, AICF_DEFAULT,			},
	{ "TLK_HG_QUEST",		SPEECH_IDLE,		-1, -1, -1, -1, 15, 30, AICF_QUESTION,			},
	{ "TLK_HG_COVER",		SPEECH_PRIORITY,	-1, -1, -1, -1, 15, 45, AICF_DEFAULT,			},
	{ "TLK_HG_HEAR_COMBAT",	SPEECH_IMPORTANT,	-1, -1, -1, -1, -1, -1, AICF_DEFAULT,			},
};

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CAI_BaseMarine )	// base CAI_PlayerAlly
	DEFINE_FIELD( m_vecTossVelocity, FIELD_VECTOR ),	// +0x1148
	DEFINE_FIELD( m_hForcedGrenadeTarget, FIELD_EHANDLE ),	// +0x1154
	DEFINE_FIELD( m_bShouldPatrol, FIELD_BOOLEAN ),	// +0x1158
	DEFINE_FIELD( m_bFirstEncounter, FIELD_BOOLEAN ),	// +0x1159
	DEFINE_FIELD( m_flNextPainSoundTime, FIELD_TIME ),	// +0x115c
	DEFINE_FIELD( m_flNextAlertSoundTime, FIELD_TIME ),	// +0x1160
	DEFINE_FIELD( m_flNextGrenadeCheck, FIELD_TIME ),	// +0x1164
	DEFINE_FIELD( m_flNextLostSoundTime, FIELD_TIME ),	// +0x1168
	DEFINE_FIELD( m_flAlertPatrolTime, FIELD_TIME ),	// +0x116c
	DEFINE_FIELD( m_flNextAltFireTime, FIELD_TIME ),	// +0x1170
	DEFINE_FIELD( m_nShots, FIELD_INTEGER ),	// +0x1174
	DEFINE_FIELD( m_flShotDelay, FIELD_FLOAT ),	// +0x1178
	DEFINE_FIELD( m_flStopMoveShootTime, FIELD_TIME ),	// +0x117c
	DEFINE_FIELD( m_flStopAttackingTime, FIELD_TIME ),	// +0x1184
	DEFINE_KEYFIELD( m_iNumGrenades, FIELD_INTEGER, "NumGrenades" ),	// +0x1180	// below 0 = 32767; Spawn() may add 0 to 3
	DEFINE_FIELD( m_iLastAnimEventHandled, FIELD_INTEGER ),	// +0x1488
	DEFINE_FIELD( m_vecAlternativeFireTarget, FIELD_VECTOR ),	// +0x148c
	DEFINE_KEYFIELD( m_iTacticalVariant, FIELD_INTEGER, "tacticalvariant" ),	// +0x1498	// ignored, Spawn() overwrites it
	DEFINE_KEYFIELD( m_iPathfindingVariant, FIELD_INTEGER, "pathfindingvariant" ),	// +0x149c	// not used
	DEFINE_FIELD( m_flLastMovementTagTime, FIELD_TIME ),	// +0x1484
	DEFINE_INPUTFUNC( FIELD_VOID, "LookOff", InputLookOff ),
	DEFINE_INPUTFUNC( FIELD_VOID, "LookOn", InputLookOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StartPatrolling", InputStartPatrolling ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StopPatrolling", InputStopPatrolling ),
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
	DEFINE_INPUTFUNC( FIELD_VOID, "HitByBugbait", InputHitByBugbait ),
	DEFINE_INPUTFUNC( FIELD_STRING, "ThrowGrenadeAtTarget", InputThrowGrenadeAtTarget ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "RopeLength", InputRopeLength ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "RappelAttachment", InputRappelAttachment ),
	DEFINE_FIELD( m_vecSuppressionPoint, FIELD_VECTOR ),	// +0x1444
	DEFINE_FIELD( m_vecLastReasonableSuppressionPoint, FIELD_VECTOR ),	// +0x1450
	DEFINE_FIELD( m_flNextSuppressionPointUpdate, FIELD_TIME ),	// +0x145c
	DEFINE_FIELD( m_iSuppressionLastResortFailedExecutionsCount, FIELD_INTEGER ),	// +0x1460
	DEFINE_FIELD( m_flNextCowardiceActTime, FIELD_TIME ),	// +0x1464
	DEFINE_FIELD( m_flNextCareAboutIncomingDangerTime, FIELD_TIME ),	// +0x1468
	DEFINE_FIELD( m_bScaredButWillShoot, FIELD_BOOLEAN ),	// +0x146c
	DEFINE_FIELD( m_bShouldRunWhileAdvancing, FIELD_BOOLEAN ),	// +0x146d
	DEFINE_FIELD( m_flRestrainedAdvancePeriod, FIELD_FLOAT ),	// +0x1470
	DEFINE_FIELD( m_bSavedIsVisibleByEnemyWhileHiding, FIELD_BOOLEAN ),	// +0x1474
	DEFINE_FIELD( m_flLastTimeVisibleByEnemyWhileHiding, FIELD_TIME ),	// +0x1478
END_DATADESC()



//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CAI_BaseMarine::CAI_BaseMarine() : BaseClass()
{
	m_vecTossVelocity = vec3_origin;
}

void CAI_BaseMarine::InputRappelAttachment( inputdata_t &inputdata )
{
}

void CAI_BaseMarine::InputStartPatrolling( inputdata_t &inputdata )
{
	m_bShouldPatrol = true;
}

void CAI_BaseMarine::InputStopPatrolling( inputdata_t &inputdata )
{
	m_bShouldPatrol = false;
}

void CAI_BaseMarine::InputHitByBugbait( inputdata_t &inputdata )
{
	SetCondition( COND_MARINE_HIT_BY_BUGBAIT );
}

void CAI_BaseMarine::PostNPCInit()
{
}

float CAI_BaseMarine::MaxYawSpeed( void )
{
	switch( GetActivity() )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		return 45;
		break;
	case ACT_RUN:
	case ACT_RUN_HURT:
		return 15;
		break;
	case ACT_WALK:
	case ACT_WALK_CROUCH:
		return 25;
		break;
	case ACT_RANGE_ATTACK1:
	case ACT_RANGE_ATTACK2:
	case ACT_MELEE_ATTACK1:
	case ACT_MELEE_ATTACK2:
		return 35;
	default:
		return 35;
		break;
	}
}

Class_T CAI_BaseMarine::Classify( void )
{
	return CLASS_HUMAN_MILITARY;
}

int CAI_BaseMarine::GetSoundInterests( void )
{
	return	SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_PHYSICS_DANGER | SOUND_BULLET_IMPACT | SOUND_CARCASS | SOUND_MOVE_AWAY;
}

void CAI_BaseMarine::OnStartSchedule( int scheduleType ) 
{
}

void CAI_BaseMarine::PainSound( const CTakeDamageInfo &info )
{
}

void CAI_BaseMarine::LostEnemySound( void )
{
}

void CAI_BaseMarine::FoundEnemySound( void )
{
	SpeakIfAllowed( "TLK_STARTCOMBAT" );
}

void CAI_BaseMarine::NotifyDeadFriend( CBaseEntity *pFriend )
{
}

int CAI_BaseMarine::RangeAttack2Conditions( float flDot, float flDist ) 
{
	return COND_NONE;
}

Vector CAI_BaseMarine::GetCrouchEyeOffset( void )
{
	return MARINE_EYE_CROUCHING_POSITION;
}

bool CAI_BaseMarine::ShouldPickADeathPose( void ) 
{ 
	return !IsCrouching(); 
}

float CAI_BaseMarine::GetIdealAccel() const
{
	return GetIdealSpeed() * 2.0f;
}

// Seconds before reacting to an enemy: 0.375 to 0.75, half of that when already alert
float CAI_BaseMarine::GetReactionDelay( CBaseEntity *pEnemy )
{
	float flScale = ( m_NPCState == NPC_STATE_ALERT || m_NPCState == NPC_STATE_COMBAT ) ? 0.5f : 1.0f;
	return RandomFloat( 0.375f, 0.75f ) * flScale;
}

const char *CAI_BaseMarine::SelectRandomExpressionForState( NPC_STATE state )
{
	switch ( state )
	{
	case NPC_STATE_IDLE:
#ifdef _MSC_VER
		return MarineExpressions[ RandomInt( 0, MARINE_EXPRESSIONS_PER_STATE - 1 ) ];

	case NPC_STATE_ALERT:
		return MarineExpressions[ RandomInt( 0, MARINE_EXPRESSIONS_PER_STATE - 1 ) ];

	case NPC_STATE_COMBAT:
#else
	case NPC_STATE_ALERT:
	case NPC_STATE_COMBAT:
#endif
		return MarineExpressions[ RandomInt( 0, MARINE_EXPRESSIONS_PER_STATE - 1 ) ];

	default:
		return NULL;
	}
}

Vector CAI_BaseMarine::BodyTarget( const Vector &posSrc, bool bNoisy ) 
{
	Vector result = BaseClass::BodyTarget( posSrc, bNoisy );

	// @TODO (toml 02-02-04): this seems wrong. Isn't this already be accounted for 
	// with the eye position used in the base BodyTarget()
	if ( GetFlags() & FL_DUCKING )
		result -= Vector(0,0,24);

	return result;
}

NPC_STATE CAI_BaseMarine::SelectIdealState( void )
{
	switch ( m_NPCState )
	{
	case NPC_STATE_COMBAT:
		{
			if ( GetEnemy() == NULL )
			{
				if ( !HasCondition( COND_ENEMY_DEAD ) )
				{
					// Lost track of my enemy. Patrol.
					SetCondition( COND_MARINE_SHOULD_PATROL );
				}
				return NPC_STATE_ALERT;
			}
			else if ( HasCondition( COND_ENEMY_DEAD ) )
			{
				AnnounceEnemyKill(GetEnemy());
			}
		}

	default:
		{
			return BaseClass::SelectIdealState();
		}
	}

	return GetIdealState();
}

void CAI_BaseMarine::SetActivity( Activity NewActivity )
{
	BaseClass::SetActivity( NewActivity );

	m_iLastAnimEventHandled = -1;
}

bool CAI_BaseMarine::OverrideMoveFacing( const AILocalMoveGoal_t &move, float flInterval )
{
	return BaseClass::OverrideMoveFacing( move, flInterval );
}

bool CAI_BaseMarine::UpdateEnemyMemory( CBaseEntity *pEnemy, const Vector &position, CBaseEntity *pInformer )
{
	if ( GetSpawnFlags() & SF_MARINE_NO_LOOK )
	{
		// NO_LOOK marines are not supposed to get enemies from their squadmates
		return false;
	}

	return BaseClass::UpdateEnemyMemory( pEnemy, position, pInformer );
}

bool CAI_BaseMarine::WeaponLOSCondition( const Vector &ownerPos, const Vector &targetPos, bool bSetConditions )
{
	return BaseClass::WeaponLOSCondition( ownerPos, targetPos, bSetConditions );
}

const char* CAI_BaseMarine::GetSquadSlotDebugName( int iSquadSlot )
{
	switch( iSquadSlot )
	{
	case SQUAD_SLOT_GRENADE1:			return "SQUAD_SLOT_GRENADE1";	
		break;
	case SQUAD_SLOT_GRENADE2:			return "SQUAD_SLOT_GRENADE2";	
		break;
	case SQUAD_SLOT_ATTACK_OCCLUDER:	return "SQUAD_SLOT_ATTACK_OCCLUDER";	
		break;
	case SQUAD_SLOT_OVERWATCH:			return "SQUAD_SLOT_OVERWATCH";
		break;
	}

	return BaseClass::GetSquadSlotDebugName( iSquadSlot );
}

bool CAI_BaseMarine::HandleInteraction(int interactionType, void *data, CBaseCombatCharacter *sourceEnt)
{
	return BaseClass::HandleInteraction( interactionType, data, sourceEnt );
}

// Makes paths avoid open ground. A node costs up to 4096 units extra if the enemy is close and looking at it
// (0.375 of that for enemies other than the current one), and the worst nodes are often refused completely.
// Nodes in front of a squadmate within 512 units cost up to 512 more, which keeps them out of each other's fire.
bool CAI_BaseMarine::MovementCost( int moveType, const Vector &vecStart, const Vector &vecEnd, int iSrcNode, int iDestNode, float *pCost )
{
	BaseClass::MovementCost( moveType, vecStart, vecEnd, iSrcNode, iDestNode, pCost );

	float flCost = *pCost;

	if ( m_pSquad )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadmate = m_pSquad->GetFirstMember( &iter ); pSquadmate; pSquadmate = m_pSquad->GetNextMember( &iter ) )
		{
			if ( !pSquadmate || !pSquadmate->IsAlive() || pSquadmate == this )
				continue;

			int iEntry = GameSystemTacticalAwareness()->FindTacticalAwarenessEntryIndex( pSquadmate );
			const TacticalAwarenessEntry_t *pEntry = GameSystemTacticalAwareness()->GetTacticalAwarenessEntryByIndex( iDestNode, iEntry );
			if ( pEntry )
			{
				float flDistance = Clamp( pEntry->m_flDistance, 0.0f, 512.0f );
				float flFacing = 0.0f;
				if ( IsFinite( pEntry->m_flDot ) )
					flFacing = ( pEntry->m_flDot + 1.0f ) * 0.5f;

				float flPenalty = ( 512.0f - flDistance ) / 512.0f * flFacing;
				float flVisible = IsFinite( pEntry->m_flDot ) ? 1.0 : 0.0;
				flCost += flVisible * flPenalty * 512.0f;
			}
		}
	}

	CAI_Enemies *pEnemies = GetEnemies();
	AIEnemiesIter_t enemyIter;
	for ( AI_EnemyInfo_t *pEMemory = pEnemies->GetFirst( &enemyIter ); pEMemory; pEMemory = pEnemies->GetNext( &enemyIter ) )
	{
		CBaseCombatCharacter *pEnemy = pEMemory->hEnemy->MyCombatCharacterPointer();
		if ( !pEnemy )
			continue;

		const TacticalAwarenessEntry_t *pEntry = GameSystemTacticalAwareness()->GetTacticalAwarenessEntryByIndex( iDestNode, GameSystemTacticalAwareness()->FindTacticalAwarenessEntryIndex( pEnemy ) );
		if ( !pEntry )
			continue;

		float flDistance = Clamp( pEntry->m_flDistance, 0.0f, 4096.0f );
		float flFacing = IsFinite( pEntry->m_flDot ) ? powf( MAX( 0.0f, pEntry->m_flDot ), 0.5f ) : 0.0f;

		float flWeight = ( 4096.0f - flDistance ) / 4096.0f * flFacing;
		float flVisible = IsFinite( pEntry->m_flDot ) ? 1.0 : 0.0;
		float flPenalty = flVisible * flWeight * 4096.0f;
		flCost += ( pEnemy == GetEnemy() ? 1.0f : 0.375f ) * flPenalty;

		if ( flPenalty > 3072.0f )
		{
			if ( RandomFloat( 0.0f, 1.0f ) < 1.0f - ( 4096.0f - flPenalty + 1.0f ) / 1024.0f * 0.875f )
			{
				flCost = FLT_MAX;
				break;
			}
		}
	}

	*pCost = flCost;
	return true;
}

bool CAI_BaseMarine::AllowPathSimplification()
{
	if ( IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_ARC_TO_ENEMY_LOS ) )
		return false;

	if ( IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_RADIUS_TO_ENEMY_LOS ) )
		return false;

	if ( IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY ) )
		return false;

	if ( IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_IGNORE_LIGHT_PAIN ) )
		return false;

	if ( IsCurSchedule( SCHED_MARINE_PLAY_CAT_AND_MOUSE ) )
		return false;

	return BaseClass::AllowPathSimplification();
}

void CAI_BaseMarine::SetCondition( int iCondition )
{
	// For 3 to 7.5 seconds after dodging one grenade, the marine doesn't notice another
	if ( m_flNextCareAboutIncomingDangerTime > gpGlobals->curtime && iCondition == COND_HEAR_DANGER )
		return;

#ifdef _MSC_VER
	if ( ( iCondition == COND_LIGHT_DAMAGE || iCondition == COND_CAN_MELEE_ATTACK1 || iCondition == COND_CAN_MELEE_ATTACK2 ) && RandomFloat( 0.0f, 1.0f ) < 0.5f )
#else
	if ( ( iCondition == COND_CAN_MELEE_ATTACK1 || iCondition == COND_CAN_MELEE_ATTACK2 || iCondition == COND_LIGHT_DAMAGE ) && RandomFloat( 0.0f, 1.0f ) < 0.5f )
#endif
	{
		if ( IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_ARC_TO_ENEMY_LOS ) ||
			 IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_RADIUS_TO_ENEMY_LOS ) ||
			 IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LKP_LOS ) ||
			 IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LOS ) ||
			 IsCurSchedule( SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY ) ||
			 IsCurSchedule( SCHED_MARINE_PLAY_CAT_AND_MOUSE ) )
		{
			DevMsg( "%s, ignoring Condition for a reasons!\n", __FUNCTION__ );
			return;
		}
	}

	if ( iCondition == COND_REPEATED_DAMAGE )
		SetCondition( COND_HEAVY_DAMAGE );

	BaseClass::SetCondition( iCondition );
}

bool CAI_BaseMarine::ShouldMoveAndShoot()
{
	// Set this timer so that gpGlobals->curtime can't catch up to it. 
	// Essentially, we're saying that we're not going to interfere with 
	// what the AI wants to do with move and shoot. 
	//
	// If any code below changes this timer, the code is saying 
	// "It's OK to move and shoot until gpGlobals->curtime == m_flStopMoveShootTime"
	m_flStopMoveShootTime = FLT_MAX;

	if ( !m_bScaredButWillShoot )
	{
		if( IsCurSchedule( SCHED_TAKE_COVER_FROM_BEST_SOUND, false ) )
			return false;

		if( IsCurSchedule( SCHED_MARINE_TAKE_COVER_FROM_BEST_SOUND, false ) )
			return false;

		if( IsCurSchedule( SCHED_MARINE_RUN_AWAY_FROM_BEST_SOUND, false ) )
			return false;
	}

	return BaseClass::ShouldMoveAndShoot();
}

bool CAI_BaseMarine::CreateComponents()
{
#ifdef _MSC_VER
	if ( BaseClass::CreateComponents() )
		return true;
	return false;
#else
	return BaseClass::CreateComponents();
#endif
#line 607
}

void CAI_BaseMarine::InputRopeLength( inputdata_t &inputdata )
{
	m_RappelBehavior.SetRopeLength( inputdata.value.Float() );
}

void CAI_BaseMarine::InputAssault( inputdata_t &inputdata )
{
	m_AssaultBehavior.SetParameters( AllocPooledString(inputdata.value.String()), CUE_DONT_WAIT, RALLY_POINT_SELECT_DEFAULT );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::Precache()
{
	ChooseWeapon();

	UTIL_PrecacheOther( "weapon_mp5" );
	UTIL_PrecacheOther( "weapon_shotgun" );
	UTIL_PrecacheOther( "weapon_rpg" );
	UTIL_PrecacheOther( "weapon_frag" );

	for ( int i = 0; i < (int)ARRAYSIZE( MarineExpressions ); i++ )
	{
		PrecacheInstancedScene( MarineExpressions[i] );
	}

	PrecacheModel( "models/humans/charple01.mdl" );

	PrecacheScriptSound( "NPC_hgrunt.Death" );
	PrecacheScriptSound( "NPC_hgrunt.GibDeath" );
	PrecacheScriptSound( "NPC_hgrunt.GibDeathGluon" );
	PrecacheScriptSound( "NPC_hgrunt.Pain" );
	PrecacheScriptSound( "NPC_hgrunt.WeaponBash" );

	SelectModel();
	PropBreakablePrecacheAll( GetModelName() );

	BaseClass::Precache();
}

void CAI_BaseMarine::Activate()
{
	m_bInC2A2C = FStrEq( STRING( gpGlobals->mapname ), "bm_c2a2c" );
	m_bInC2A2CChaseSquad = FStrEq( STRING( m_SquadName ), "c2a2c_chase_squad" );

	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::GatherConditions()
{
	BaseClass::GatherConditions();

	ClearCondition( COND_MARINE_ATTACK_SLOT_AVAILABLE );

	if( GetState() == NPC_STATE_COMBAT )
	{
		if( IsCurSchedule( SCHED_MARINE_PLAY_CAT_AND_MOUSE, false ) )
		{
			// Marines that are standing around should check to see if they have become eligible to attack.
			if( OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
			{
				SetCondition( COND_MARINE_ATTACK_SLOT_AVAILABLE );
			}
		}

		if( IsUsingTacticalVariant(TACTICAL_VARIANT_PRESSURE_ENEMY_UNTIL_CLOSE) )
		{
			if( GetEnemy() != NULL && !HasCondition(COND_ENEMY_OCCLUDED) )
			{
				// Now we're close to our enemy, stop using the tactical variant.
				if( GetAbsOrigin().DistToSqr(GetEnemy()->GetAbsOrigin()) < Square(30.0f * 12.0f) )
					m_iTacticalVariant = TACTICAL_VARIANT_DEFAULT;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::PrescheduleThink()
{
	BaseClass::PrescheduleThink();

	if ( IsOnFire() )
	{
		SetCondition( COND_MARINE_ON_FIRE );
	}
	else
	{
		ClearCondition( COND_MARINE_ON_FIRE );
	}

	extern ConVar ai_debug_shoot_positions;
	if ( ai_debug_shoot_positions.GetBool() )
		NDebugOverlay::Cross3D( EyePosition(), 16, 0, 255, 0, false, 0.1 );

	if( gpGlobals->curtime >= m_flStopMoveShootTime )
	{
		// Time to stop move and shoot and start facing the way I'm running.
		// This makes the marines look attentive when disengaging, but prevents
		// them from always running around facing you.
		//
		// Only do this if it won't be immediately shut off again.
		if( GetNavigator()->GetPathTimeToGoal() > 1.0f )
		{
			m_MoveAndShootOverlay.SuspendMoveAndShoot( RandomFloat( 1.25f, 2.5f ) );
			m_flStopMoveShootTime = FLT_MAX;
		}
	}

	if( m_flGroundSpeed > 0 && GetState() == NPC_STATE_COMBAT && m_MoveAndShootOverlay.IsSuspended() )
	{
		// Return to move and shoot when near my goal so that I 'tuck into' the location facing my enemy.
		if( GetNavigator()->GetPathTimeToGoal() <= 1.0f )
		{
			m_MoveAndShootOverlay.SuspendMoveAndShoot( 0 );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::FVisible( CBaseEntity *pEntity, int traceMask, CBaseEntity **ppBlocker )
{
	if( m_spawnflags & SF_MARINE_NO_LOOK )
	{
		// When no look is set, if enemy has eluded the squad, 
		// he's always invisible to me
		if (GetEnemies()->HasEludedMe(pEntity))
		{
			return false;
		}
	}
	return BaseClass::FVisible(pEntity, traceMask, ppBlocker);
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseMarine::BuildScheduleTestBits( void )
{
	BaseClass::BuildScheduleTestBits();

	if (gpGlobals->curtime < m_flNextAttack)
	{
		ClearCustomInterruptCondition( COND_CAN_RANGE_ATTACK1 );
		ClearCustomInterruptCondition( COND_CAN_RANGE_ATTACK2 );
	}

	SetCustomInterruptCondition( COND_MARINE_HIT_BY_BUGBAIT );

	if ( !IsCurSchedule( SCHED_MARINE_BURNING_STAND ) )
	{
		SetCustomInterruptCondition( COND_MARINE_ON_FIRE );
	}
}

void CAI_BaseMarine::OnEndMoveAndShoot()
{
	VacateStrategySlot();
}

// Only "weapon_mp5" and "weapon_shotgun" are accepted as additionalequipment, plus "weapon_rpg" for a grenadier.
// Anything else gives one of the first two at random. Commanders and medics always get the MP5.
void CAI_BaseMarine::ChooseWeapon()
{
	m_iszWeaponChoice = AllocPooledString( RandomFloat( 0.0f, 1.0f ) < 0.5f ? "weapon_mp5" : "weapon_shotgun" );

	if ( IsCommander() || IsMedic() )
		m_iszWeaponChoice = AllocPooledString( "weapon_mp5" );

	if ( !strcmp( STRING( m_spawnEquipment ), "weapon_mp5" ) )
		m_iszWeaponChoice = m_spawnEquipment;
	if ( !strcmp( STRING( m_spawnEquipment ), "weapon_shotgun" ) && !IsCommander() && !IsMedic() )
		m_iszWeaponChoice = m_spawnEquipment;
	if ( !strcmp( STRING( m_spawnEquipment ), "weapon_rpg" ) && IsGrenadier() && !IsCommander() && !IsMedic() )
		m_iszWeaponChoice = m_spawnEquipment;

	m_spawnEquipment = m_iszWeaponChoice;
}

bool CAI_BaseMarine::OnBeginMoveAndShoot()
{
	if ( BaseClass::OnBeginMoveAndShoot() )
	{
		if( HasStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
			return true; // already have the slot I need

		if( !HasStrategySlotRange( SQUAD_SLOT_GRENADE1, SQUAD_SLOT_ATTACK_OCCLUDER ) && OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
			return true;
	}
	return false;
}

int CAI_BaseMarine::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	int nResult = BaseClass::OnTakeDamage_Alive( info );

	float flCurTime = gpGlobals->curtime;
	if ( nResult > 0 && flCurTime >= m_flLastMovementTagTime + 1.0f )
		m_flLastMovementTagTime = flCurTime;

	return nResult;
}

// Shotgun marines use the _sg version of the model. A custom model is left alone.
void CAI_BaseMarine::SelectModel()
{
	bool bShotgun = !strcmp( STRING( m_iszWeaponChoice ), "weapon_shotgun" );

	string_t iszMarine = AllocPooledString( "models/humans/marine.mdl" );
	string_t iszMarineShotgun = AllocPooledString( "models/humans/marine_sg.mdl" );
	string_t iszMarine02 = AllocPooledString( "models/humans/marine_02.mdl" );
	string_t iszMarine02Shotgun = AllocPooledString( "models/humans/marine_02_sg.mdl" );
	string_t iszMaskedMarine = AllocPooledString( "models/humans/masked_marine.mdl" );
	string_t iszMaskedMarineShotgun = AllocPooledString( "models/humans/masked_marine_sg.mdl" );
	string_t iszMaskedMarine02 = AllocPooledString( "models/humans/masked_marine_02.mdl" );
	string_t iszMaskedMarine02Shotgun = AllocPooledString( "models/humans/masked_marine_02_sg.mdl" );

	if ( GetModelName() == NULL_STRING )
		SetModelName( iszMarine );

	if ( bShotgun )
	{
		const char *pszModel = STRING( GetModelName() );
		if ( !Q_stricmp( pszModel, STRING( iszMarine ) ) )
			SetModelName( iszMarineShotgun );
		else if ( !Q_stricmp( pszModel, STRING( iszMarine02 ) ) )
			SetModelName( iszMarine02Shotgun );
		else if ( !Q_stricmp( pszModel, STRING( iszMaskedMarine ) ) )
			SetModelName( iszMaskedMarineShotgun );
		else if ( !Q_stricmp( pszModel, STRING( iszMaskedMarine02 ) ) )
			SetModelName( iszMaskedMarine02Shotgun );
	}
}

// Replaces the weapon NPCInit() already gave. Overridden by the grenadier.
void CAI_BaseMarine::SelectWeapon()
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon )
	{
		Weapon_Drop( pWeapon );
		UTIL_Remove( pWeapon );
	}

	GiveWeapon( m_iszWeaponChoice );
}

void CAI_BaseMarine::ModifyOrAppendCriteria( AI_CriteriaSet &set )
{
	BaseClass::ModifyOrAppendCriteria( set );

	set.AppendCriteria( "freemanlines", HasSpawnFlags( SF_MARINE_NO_FREEMAN_LINES ) ? "0" : "1" );
}

void CAI_BaseMarine::AlertSound( void )
{
	if ( gpGlobals->curtime > m_flNextAlertSoundTime )
	{
		SpeakIfAllowed( "TLK_STARTCOMBAT" );
		m_flNextAlertSoundTime = gpGlobals->curtime + RandomFloat( 5.0f, 7.5f );
	}
}

//=========================================================
// IdleSound 
//=========================================================
void CAI_BaseMarine::IdleSound( void )
{
	if (g_fCombineQuestion || random->RandomInt(0, 1))
	{
		if (!g_fCombineQuestion)
		{
			// ask question or make statement
			switch (random->RandomInt(0, 2))
			{
			case 0: // check in
				// scripts/talker has no TLK_HG_CHECK lines, so this case does nothing
				if ( SpeakIfAllowed( "TLK_HG_CHECK" ) )
				{
					g_fCombineQuestion = 1;
				}
				break;

			case 1: // question
				if ( SpeakIfAllowed( "TLK_HG_QUEST" ) )
				{
					g_fCombineQuestion = 2;
				}
				break;

			case 2: // statement
				SpeakIfAllowed( "TLK_HG_IDLE" );
				break;
			}
		}
		else
		{
			switch (g_fCombineQuestion)
			{
			case 1: // check in
				DevMsg( 1, "TODO: TLK_HG_CLEAR!\n" );
				g_fCombineQuestion = 0;
				break;
			case 2: // question 
				if ( SpeakIfAllowed( "TLK_HG_ANSWER" ) )
				{
					g_fCombineQuestion = 0;
				}
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Vector CAI_BaseMarine::EyeOffset( Activity nActivity )
{
	if (CapabilitiesGet() & bits_CAP_DUCK)
	{
		if ( IsCrouchedActivity( nActivity ) )
			return MARINE_EYE_CROUCHING_POSITION;
	}

	// if the hint doesn't tell anything, assume current state
	if ( !IsCrouching() )
		return MARINE_EYE_STANDING_POSITION;

	return MARINE_EYE_CROUCHING_POSITION;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Vector CAI_BaseMarine::EyePosition( void ) 
{
	if ( !IsCrouching() )
	{
		return GetAbsOrigin() + MARINE_EYE_STANDING_POSITION;
	}
	else
	{
		return GetAbsOrigin() + MARINE_EYE_CROUCHING_POSITION;
	}
}

bool CAI_BaseMarine::BecomeRagdoll( const CTakeDamageInfo &info, const Vector &forceVector )
{
	if ( !CanBecomeRagdoll() )
		return false;

	// A marine who dies burning leaves this charred corpse, whatever its model was
	if ( IsOnFire() )
	{
		SetModelName( AllocPooledString( "models/humans/charple01.mdl" ) );
		SetModel( STRING( GetModelName() ) );
		SetActivity( ACT_DIERAGDOLL );
	}

	return BaseClass::BecomeRagdoll( info, forceVector );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Works without any grenades left and at any distance, but not during a scripted sequence. A commander fires an
// MP5 grenade instead. If the target can't be hit from here, the marine first runs to a place that can see it.
void CAI_BaseMarine::InputThrowGrenadeAtTarget( inputdata_t &inputdata )
{
	// Ignore if we're inside a scripted sequence
	if ( m_NPCState == NPC_STATE_SCRIPT && m_hCine )
		return;

	CBaseEntity *pEntity = gEntList.FindEntityByName( NULL, inputdata.value.String(), NULL, inputdata.pActivator, inputdata.pCaller );
	if ( !pEntity )
	{
		DevMsg("%s (%s) received ThrowGrenadeAtTarget input, but couldn't find target entity '%s'\n", GetClassname(), GetDebugName(), inputdata.value.String() );
		return;
	}

	m_hForcedGrenadeTarget = pEntity;
	m_flNextGrenadeCheck = 0;

	ClearSchedule( "Told to throw grenade via input" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::InputLookOn( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_MARINE_NO_LOOK );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::InputLookOff( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_MARINE_NO_LOOK );
}

void CAI_BaseMarine::PlayFlinchGesture()
{
	if ( !CanFlinch() )
		return;

	Activity iFlinchActivity = ACT_INVALID;

	float flNextFlinch;

	// If I haven't flinched for a while, play the big flinch gesture
	if ( !HasMemory(bits_MEMORY_FLINCHED) )
	{
		iFlinchActivity = GetFlinchActivity( true, true );

		if ( HaveSequenceForActivity( iFlinchActivity ) )
		{
			RestartGesture( iFlinchActivity );
		}

		Remember(bits_MEMORY_FLINCHED);
		flNextFlinch = random->RandomFloat( 0.375f, 0.75f );
	}
	else
	{
		iFlinchActivity = GetFlinchActivity( false, true );
		if ( HaveSequenceForActivity( iFlinchActivity ) )
		{
			RestartGesture( iFlinchActivity );
		}
		flNextFlinch = random->RandomFloat( 0.25f, 0.5f );
	}

	if ( iFlinchActivity != ACT_INVALID )
	{
		//Get the duration of the flinch and delay the next one by that (plus a bit more)
		int iSequence = GetLayerSequence( FindGestureLayer( iFlinchActivity ) );
		if ( iSequence != ACT_INVALID )
		{
			flNextFlinch += SequenceDuration( iSequence );
		}

		m_flNextFlinchTime = gpGlobals->curtime + flNextFlinch;
	}
}

bool CAI_BaseMarine::PickTacticalLookTarget( AILookTargetArgs_t *pArgs )
{
	CBaseEntity *pEnemy = GetEnemy();
	Vector vecSuppressionPoint = GetSuppressionPoint();
	unsigned char bEnemyIsValidHeadTarget = ( pEnemy && ValidHeadTarget( pEnemy->EyePosition() ) );

	if ( bEnemyIsValidHeadTarget && FVisible( pEnemy ) )
	{
		pArgs->hTarget = pEnemy;
		pArgs->vTarget = vec3_invalid;
		pArgs->flInfluence = random->RandomFloat( 0.75, 1.0 );
		pArgs->flRamp = 0;
		return true;
	}

	if ( IsValidPoint( vecSuppressionPoint ) )
	{
		pArgs->hTarget = NULL;
		pArgs->vTarget = vecSuppressionPoint;
		pArgs->flInfluence = random->RandomFloat( 0.75, 1.0 );
		pArgs->flRamp = 0.125;
		return true;
	}

	if ( bEnemyIsValidHeadTarget )
	{
		pArgs->hTarget = pEnemy;
		pArgs->vTarget = vec3_invalid;
		pArgs->flInfluence = random->RandomFloat( 0.75, 1.0 );
		pArgs->flRamp = 0.375;
		return true;
	}

	return BaseClass::PickTacticalLookTarget( pArgs );
}

Vector CAI_BaseMarine::GetActualShootPosition( const Vector &shootOrigin )
{
	ConVarRef ai_lead_time( "ai_lead_time" );

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecSuppressionPoint = GetSuppressionPoint();
	Vector vecTarget = GetEnemyLKP();

	if ( !FVisible( pEnemy ) && IsValidPoint( vecSuppressionPoint ) )
		vecTarget = vecSuppressionPoint;

	Vector vecEnemyOffset = pEnemy->BodyTarget( shootOrigin ) - pEnemy->GetAbsOrigin();
	Vector vecTargetPosition = vecEnemyOffset + vecTarget;

	// lead for some fraction of a second.
	return (vecTargetPosition + ( pEnemy->GetSmoothedVelocity() * ai_lead_time.GetFloat() ));
}

int CAI_BaseMarine::SelectFlinchSchedule()
{
	if ( !CanFlinch() )
		return SCHED_NONE;

	bool bLightDamage = HasCondition( COND_LIGHT_DAMAGE );
	bool bHeavyDamage = HasCondition( COND_HEAVY_DAMAGE );
	bool bPhysicsDamage = HasCondition( COND_PHYSICS_DAMAGE );
	bool bRepeatedDamage = HasCondition( COND_REPEATED_DAMAGE );

	if ( !bLightDamage && !bHeavyDamage && !bPhysicsDamage && !bRepeatedDamage )
		return SCHED_NONE;

	if ( bHeavyDamage || ( bRepeatedDamage && !HasMemory( bits_MEMORY_FLINCHED ) ) )
	{
		// Heavy damage. Break out of my current schedule and flinch.
		Activity iFlinchActivity = GetFlinchActivity( true, false );
		if ( HaveSequenceForActivity( iFlinchActivity ) )
			return SCHED_BIG_FLINCH;
	}
	else
	{
		Activity iFlinchActivity = GetFlinchActivity( false, false );
		if ( HaveSequenceForActivity( iFlinchActivity ) )
			return SCHED_SMALL_FLINCH;
	}

	return SCHED_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::Spawn( void )
{
	Precache();
	SetModel( STRING( GetModelName() ) );

	SetHullType(HULL_HUMAN);
	SetHullSizeNormal();

	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_STEP );
	SetBloodColor( BLOOD_COLOR_RED );
	m_flFieldOfView			= 0.195090322f; // cos( 78.75 degrees )
	m_NPCState				= NPC_STATE_NONE;
	m_flNextGrenadeCheck	= gpGlobals->curtime + RandomFloat( 0.625f, 0.875f );
	m_flNextPainSoundTime	= 0;
	m_flNextAlertSoundTime	= 0;
	m_bShouldPatrol			= false;

	CapabilitiesAdd( bits_CAP_TURN_HEAD | bits_CAP_MOVE_GROUND );
	CapabilitiesAdd( bits_CAP_AIM_GUN );

	// Innate range attack for grenade
	CapabilitiesAdd( bits_CAP_INNATE_RANGE_ATTACK2 );

	// Innate range attack for kicking
	CapabilitiesAdd( bits_CAP_INNATE_MELEE_ATTACK1 );

	// Can be in a squad
	CapabilitiesAdd( bits_CAP_SQUAD );
	CapabilitiesAdd( bits_CAP_USE_WEAPONS );

	CapabilitiesAdd( bits_CAP_DUCK );				// In reloading and cover

	CapabilitiesAdd( bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_FRIENDLY_DMG_IMMUNE );
	CapabilitiesAdd( bits_CAP_ANIMATEDFACE );
	CapabilitiesAdd( bits_CAP_MOVE_SHOOT );
	CapabilitiesAdd( bits_CAP_DOORS_GROUP | bits_CAP_USE );

	m_bFirstEncounter	= true;// this is true when the grunt spawns, because he hasn't encountered an enemy yet.

	m_HackedGunPos = Vector ( 0, 0, 55 );

	m_flStopMoveShootTime = FLT_MAX; // Move and shoot defaults on.
	m_MoveAndShootOverlay.SetInitialDelay( 0.0625 ); // But with a bit of a delay.

	m_flNextLostSoundTime		= 0;
	m_flAlertPatrolTime			= 0;

	m_flNextAltFireTime = gpGlobals->curtime + RandomFloat( 0.9375f, 1.3125f );

	NPCInit();

	if ( !HasSpawnFlags( SF_MARINE_KEEP_SPAWN_WEAPON ) )
	{
		SelectWeapon();
	}

	SetupSpeechConcepts();

	m_iTacticalVariant = TACTICAL_VARIANT_PRESSURE_ENEMY_UNTIL_CLOSE;

	m_vecSuppressionPoint = vec3_invalid;
	m_flNextSuppressionPointUpdate = 0;
	m_iSuppressionLastResortFailedExecutionsCount = 0;
	m_flNextCowardiceActTime = 0;
	m_flNextCareAboutIncomingDangerTime = 0;
	m_flStopAttackingTime = 0;

	if ( m_iNumGrenades < 0 )
		m_iNumGrenades = 0x7fff;

	// 37.5% chance on easy, 50% on normal, 62.5% on hard of 0 to 3 extra frags. Commanders count as grenadiers too.
	if ( RandomFloat( 0.0f, 1.0f ) < ( g_pGameRules->GetSkillLevel() - 1 ) * 0.125f + 0.375f )
		m_iNumGrenades += RandomInt( 0, 3 );

	if ( IsGrenadier() )
		m_iNumGrenades *= 2;

	m_bSavedIsVisibleByEnemyWhileHiding = false;
	m_flLastTimeVisibleByEnemyWhileHiding = 0;
	m_bForceHidingUpdate = false;
	m_flLastBuddyAlertTime = 0;
	m_flLastMovementTagTime = 0;
}

void CAI_BaseMarine::TaskFail( AI_TaskFailureCode_t code )
{
	if ( ShouldIgnoreCurrentFailedTask() )
	{
		TaskComplete();
		return;
	}

	BaseClass::TaskFail( code );
}

void CAI_BaseMarine::TaskFail( const char *pszGeneralFailText )
{
	if ( ShouldIgnoreCurrentFailedTask() )
	{
		TaskComplete();
		return;
	}

	BaseClass::TaskFail( pszGeneralFailText );
}

//-----------------------------------------------------------------------------
// Purpose: For innate melee attack
// Input  : flDot - 0.793 = 37.5 degrees off centre. The enemy's feet must also be within 64 units of height.
// Output : COND_CAN_MELEE_ATTACK1; TranslateSchedule() then turns half the kicks into cat and mouse
//-----------------------------------------------------------------------------
int CAI_BaseMarine::MeleeAttack1Conditions ( float flDot, float flDist )
{
	if ( flDist > 56 )
	{
		return COND_NONE;
	}
	else if ( flDot < 0.7933533f )
	{
		return COND_NONE;
	}

	// Check Z
	if ( GetEnemy() && fabs(GetEnemy()->GetAbsOrigin().z - GetAbsOrigin().z) > 64 )
		return COND_NONE;

	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_UNKNOWN_22 )
	{
		return COND_NONE;
	}

	// Make sure not trying to kick through a window or something. 
	trace_t tr;
	Vector vecSrc, vecEnd;

	vecSrc = WorldSpaceCenter();
	vecEnd = GetEnemy()->WorldSpaceCenter();

	AI_TraceLine(vecSrc, vecEnd, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr);
	if( tr.m_pEnt != GetEnemy() )
	{
		return COND_NONE;
	}

	return COND_CAN_MELEE_ATTACK1;
}

WeaponProficiency_t CAI_BaseMarine::CalcWeaponProficiency( CBaseCombatWeapon *pWeapon )
{
	if( FClassnameIs( pWeapon, "weapon_mp5" ) )
	{
		return WEAPON_PROFICIENCY_AVERAGE;
	}
	else if( FClassnameIs( pWeapon, "weapon_shotgun" ) )
	{
		return WEAPON_PROFICIENCY_AVERAGE;
	}

	return BaseClass::CalcWeaponProficiency( pWeapon );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::Event_Killed( const CTakeDamageInfo &info )
{
	// if I was killed before I could finish throwing my grenade, drop
	// a grenade item that the player can retrieve.
	if ( GetActivity() == ACT_RANGE_ATTACK2 )
	{
		if ( m_iLastAnimEventHandled != COMBINE_AE_GREN_TOSS )
		{
			// Drop the grenade as an item.
			Vector vecStart;
			GetAttachment( "anim_attachment_LH", vecStart );

			CBaseEntity *pItem = DropItem( "weapon_frag", vecStart, RandomAngle(0,360) );

			if ( pItem )
			{
				IPhysicsObject *pObj = pItem->VPhysicsGetObject();

				if ( pObj )
				{
					Vector			vel;
					vel.x = random->RandomFloat( -100.0f, 100.0f );
					vel.y = random->RandomFloat( -100.0f, 100.0f );
					vel.z = random->RandomFloat( 800.0f, 1200.0f );
					AngularImpulse	angImp	= RandomAngularImpulse( -300.0f, 300.0f );

					vel[2] = 0.0f;
					pObj->AddVelocity( &vel, &angImp );
				}
			}
		}
	}

#ifdef _MSC_VER
	if ( g_AiMarineChargeManager.IsMarineCharging( this ) )
		g_AiMarineChargeManager.RemoveChargingMarine( this );
#else
	if ( g_AiMarineChargeManager.m_ChargingMarines.Find( this ) != g_AiMarineChargeManager.m_ChargingMarines.InvalidIndex() ) g_AiMarineChargeManager.m_ChargingMarines.FindAndRemove( this );
#endif

	CTakeDamageInfo newInfo = info;
	// Marine bodies fly 1 to 4 times further than the damage asked for
	newInfo.SetDamageForce( newInfo.GetDamageForce() * RandomFloat( 1.0f, 4.0f ) );












	BaseClass::Event_Killed( newInfo );
}

#ifdef _MSC_VER
bool CAI_MarineChargeManager::IsMarineCharging( CAI_BaseMarine *pMarine )
{
	return m_ChargingMarines.Find( pMarine ) != m_ChargingMarines.InvalidIndex();
}

void CAI_MarineChargeManager::RemoveChargingMarine( CAI_BaseMarine *pMarine )
{
	unsigned short i = m_ChargingMarines.Find( pMarine );
	if ( i != m_ChargingMarines.InvalidIndex() )
		m_ChargingMarines.Remove( i );
}
#endif

//=========================================================
// SpeakSentence
//=========================================================
void CAI_BaseMarine::SpeakSentence( int sentenceType )
{
	switch( sentenceType )
	{
	case 0: // assault
		AnnounceAssault();
		break;

	case 1: // Flanking the player
		// If I'm moving more than 20ft, I need to talk about it
		if ( GetNavigator()->GetPath()->GetPathLength() > 20 * 12.0f )
		{
			SpeakIfAllowed( "TLK_HG_COVER" );
		}
		break;
	}
}

void CAI_BaseMarine::StudioFrameAdvance()
{
	SetPlaybackRate( GetMovementSpeedScale() );

	BaseClass::StudioFrameAdvance();
}

float CAI_BaseMarine::GetIdealSpeed() const
{
	return BaseClass::GetIdealSpeed() * npc_marines_movement_speed.GetFloat() * GetMovementSpeedScale();
}

Vector CAI_BaseMarine::GetReasonableSuppressionPoint()
{
	return m_vecLastReasonableSuppressionPoint;
}

bool CAI_BaseMarine::ShouldIgnoreCurrentFailedTask()
{
	if ( IsCurSchedule( SCHED_MARINE_SUPPRESSION_PROTOCOL_LAST_RESORT ) )
	{
		if ( ++m_iSuppressionLastResortFailedExecutionsCount < 8 )
			return true;

		m_iSuppressionLastResortFailedExecutionsCount = 0;
	}

	if ( IsCurSchedule( SCHED_MARINE_RANGE_ATTACK1_MOVE_AWAY ) )
		return true;

	return IsCurSchedule( SCHED_MARINE_COMBAT_FAIL );
}

void CAI_BaseMarine::SetupSpeechConcepts()
{
	for ( const ConceptInfo_t &info : HGRUNT_CONCEPT_INFO )
	{
		GetAllySpeechManager()->AddCustomConcept( info );
	}
}

bool CAI_BaseMarine::IsPlayingReloadingGesture()
{
	bool bRet = false;
	Activity activity = TranslateActivity( ACT_GESTURE_RELOAD );
	if ( activity != ACT_INVALID )
		bRet = IsPlayingGesture( activity );

	return bRet;
}

//-----------------------------------------------------------------------------
// Chase the enemy, updating the target position as the player moves
//-----------------------------------------------------------------------------
void CAI_BaseMarine::StartTaskChaseEnemyContinuously( const Task_t *pTask )
{
	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
	{
		TaskFail( FAIL_NO_ENEMY );
		return;
	}

	// We're done once we get close enough
	if ( WorldSpaceCenter().DistToSqr( pEnemy->WorldSpaceCenter() ) <= pTask->flTaskData * pTask->flTaskData )
	{
		TaskComplete();
		return;
	}

	// TASK_GET_PATH_TO_ENEMY
	if ( IsUnreachable( pEnemy ) )
	{
		TaskFail(FAIL_NO_ROUTE);
		return;
	}

	if ( !GetNavigator()->SetGoal( GOALTYPE_ENEMY, AIN_NO_PATH_TASK_FAIL ) )
	{
		// no way to get there =( 
		DevWarning( 2, "GetPathToEnemy failed!!\n" );
		RememberUnreachable( pEnemy );
		TaskFail(FAIL_NO_ROUTE);
		return;
	}

	// NOTE: This is TaskRunPath here.
	if ( TranslateActivity( ACT_RUN ) != ACT_INVALID )
	{
		GetNavigator()->SetMovementActivity( ACT_RUN );
	}
	else
	{
		GetNavigator()->SetMovementActivity(ACT_WALK);
	}

	// Cover is void once I move
	Forget( bits_MEMORY_INCOVER );

	if (GetNavigator()->GetGoalType() == GOALTYPE_NONE)
	{
		TaskComplete();
		GetNavigator()->ClearGoal();		// Clear residual state
		return;
	}

	// No shooting delay when in this mode
	m_MoveAndShootOverlay.SetInitialDelay( 0.0 );

	if (!GetNavigator()->IsGoalActive())
	{
		SetIdealActivity( GetStoppedActivity() );
	}
	else
	{
		// Pre-task movement, in case the task's run method is not called before the first think
		ValidateNavGoal();
	}

	// set that we're probably going to stop before the goal
	GetNavigator()->SetArrivalDistance( pTask->flTaskData );
	m_vSavePosition = GetEnemy()->WorldSpaceCenter();
}

void CAI_BaseMarine::RunTaskChaseEnemyContinuously( const Task_t *pTask )
{
	if (!GetNavigator()->IsGoalActive())
	{
		SetIdealActivity( GetStoppedActivity() );
	}
	else
	{
		// Pre-task movement, in case the task's run method is not called before the first think
		ValidateNavGoal();
	}

	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
	{
		TaskFail( FAIL_NO_ENEMY );
		return;
	}

	// We're done once we get close enough
	if ( WorldSpaceCenter().DistToSqr( pEnemy->WorldSpaceCenter() ) <= pTask->flTaskData * pTask->flTaskData )
	{
		GetNavigator()->StopMoving();
		TaskComplete();
		return;
	}

	// Recompute path if the enemy has moved too much
	if ( m_vSavePosition.DistToSqr( pEnemy->WorldSpaceCenter() ) < (pTask->flTaskData * pTask->flTaskData) )
		return;

	if ( IsUnreachable( pEnemy ) )
	{
		TaskFail(FAIL_NO_ROUTE);
		return;
	}

	if ( !GetNavigator()->RefindPathToGoal() )
	{
		TaskFail(FAIL_NO_ROUTE);
		return;
	}

	m_vSavePosition = pEnemy->WorldSpaceCenter();
}

//=========================================================
// AnnounceAssault - Announce an assault if the enemy can see me
//=========================================================
void CAI_BaseMarine::AnnounceAssault(void)
{
	if (random->RandomInt(0,5) > 1)
		return;

	// If enemy can see me make assualt sound
	CBaseCombatCharacter* pBCC = GetEnemyCombatCharacterPointer();

	if (!pBCC)
		return;

	if (!FOkToMakeSound())
		return;

	// Make sure we are pretty close
	if ( WorldSpaceCenter().DistToSqr( pBCC->WorldSpaceCenter() ) > (2000 * 2000))
		return;

	// Make sure we are in view cone of player
	if (!pBCC->FInViewCone ( this ))
		return;

	// Make sure player can see me
	if ( FVisible( pBCC ) )
	{
		SpeakIfAllowed( "TLK_STARTCOMBAT" );
	}
}

void CAI_BaseMarine::AnnounceEnemyType( CBaseEntity *pEnemy )
{
}

void CAI_BaseMarine::AnnounceEnemyKill( CBaseEntity *pEnemy )
{
}

//-----------------------------------------------------------------------------
// Kick if possible. Shoot if one of the squad's two attack slots is free, or else throw a frag, or else move.
// If the enemy just went out of sight, flush them out with a frag or shoot at the thing they hide behind.
//-----------------------------------------------------------------------------
int CAI_BaseMarine::SelectScheduleAttack()
{
	// Kick attack?
	if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
	{
		return SCHED_MELEE_ATTACK1;
	}

	// Never true here: the ground sentry is npc_sentry_ground
	// If I'm fighting a turret, I can't really hurt it with bullets, so become grenade happy.
	if ( GetEnemy() && GetEnemy()->Classify() == CLASS_UNKNOWN_20 && FClassnameIs(GetEnemy(), "npc_turret_floor") )
	{
		// Don't do this until I've been fighting the turret for a few seconds
		float flTimeAtFirstHand = GetEnemies()->TimeAtFirstHand(GetEnemy());
		if ( flTimeAtFirstHand != AI_INVALID_TIME )
		{
			float flTimeEnemySeen = gpGlobals->curtime - flTimeAtFirstHand;
			if ( flTimeEnemySeen > 4.0 )
			{
				if ( CanGrenadeEnemy() && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) )
					return SCHED_RANGE_ATTACK2;
			}
		}

		// If we're not in the viewcone of the turret, run up and hit it. Do this a bit later to
		// give other squadmembers a chance to throw a grenade before I run in.
		if ( !GetEnemy()->MyNPCPointer()->FInViewCone( this ) && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) )
			return SCHED_MARINE_CHARGE_TURRET;
	}

	if ( m_bInC2A2C && m_bInC2A2CChaseSquad )
	{
		if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
			return SCHED_RANGE_ATTACK1;

		return SCHED_NONE;
	}

	// Can I shoot?
	if ( HasCondition(COND_CAN_RANGE_ATTACK1) )
	{
		// Engage if allowed
		if ( OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
		{
			return SCHED_RANGE_ATTACK1;
		}

		// Throw a grenade if not allowed to engage with weapon.
		if ( CanGrenadeEnemy() )
		{
			if ( OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) )
			{
				return SCHED_RANGE_ATTACK2;
			}
		}

		DesireCrouch();
		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	if ( GetEnemy() && !HasCondition(COND_SEE_ENEMY) )
	{
		// We don't see our enemy. If it hasn't been long since I last saw him,
		// and he's pretty close to the last place I saw him, throw a grenade in 
		// to flush him out. A wee bit of cheating here...

		float flTime;
		float flDist;

		flTime = gpGlobals->curtime - GetEnemies()->LastTimeSeen( GetEnemy() );
		flDist = ( GetEnemy()->GetAbsOrigin() - GetEnemies()->LastSeenPosition( GetEnemy() ) ).Length();

		//Msg("Time: %f   Dist: %f\n", flTime, flDist );
		if ( flTime <= npc_marines_grenade_flush_time.GetFloat() && flDist <= npc_marines_grenade_throw_dist.GetFloat() && CanGrenadeEnemy( false ) && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) )
		{
			return SCHED_RANGE_ATTACK2;
		}
	}

	if (HasCondition(COND_WEAPON_SIGHT_OCCLUDED))
	{
		// If they are hiding behind something that we can destroy, start shooting at it.
		CBaseEntity *pBlocker = GetEnemyOccluder();
		if ( pBlocker && pBlocker->GetHealth() > 0 && OccupyStrategySlot( SQUAD_SLOT_ATTACK_OCCLUDER ) )
		{
			return ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS : SCHED_SHOOT_ENEMY_COVER;
		}
	}

	return SCHED_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// In order: a new enemy (the first to see them shoots; others throw a frag if possible, or move), empty gun: reload,
// light damage: 50% crouch if they can still shoot from there, else cover. Then SelectScheduleAttack().
int CAI_BaseMarine::SelectCombatSchedule()
{
	// -----------
	// dead enemy
	// -----------
	if ( HasCondition( COND_ENEMY_DEAD ) )
	{
		// call base class, all code to handle dead enemies is centralized there.
		return SCHED_NONE;
	}

	// -----------
	// new enemy
	// -----------
	if ( HasCondition( COND_NEW_ENEMY ) )
	{
		CBaseEntity *pEnemy = GetEnemy();
		bool bFirstContact = false;
		float flTimeSinceFirstSeen = gpGlobals->curtime - GetEnemies()->FirstTimeSeen( pEnemy );

		if( flTimeSinceFirstSeen < 3.0f )
			bFirstContact = true;

		if ( m_pSquad && pEnemy )
		{
			if ( HasCondition( COND_SEE_ENEMY ) )
			{
				AnnounceEnemyType( pEnemy );
			}

			if ( m_bInC2A2C && m_bInC2A2CChaseSquad )
			{
				if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) )
					return SCHED_RANGE_ATTACK1;

				return SCHED_NONE;
			}

			if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) && OccupyStrategySlot( SQUAD_SLOT_ATTACK1 ) )
			{
				// Start suppressing if someone isn't firing already (SLOT_ATTACK1). This means
				// I'm the guy who spotted the enemy, I should react immediately.
				return SCHED_MARINE_SUPPRESS;
			}

			if ( m_pSquad->IsLeader( this ) || ( m_pSquad->GetLeader() && m_pSquad->GetLeader()->GetEnemy() != pEnemy ) )
			{
				// I'm the leader, but I didn't get the job suppressing the enemy. We know this because
				// This code only runs if the code above didn't assign me SCHED_MARINE_SUPPRESS.
				if ( HasCondition( COND_CAN_RANGE_ATTACK1 ) && OccupyStrategySlotRange( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
				{
					return SCHED_RANGE_ATTACK1;
				}

				if( HasCondition(COND_WEAPON_HAS_LOS) && IsStrategySlotRangeOccupied( SQUAD_SLOT_ATTACK1, SQUAD_SLOT_ATTACK2 ) )
				{
					// If everyone else is attacking and I have line of fire, wait for a chance to cover someone.
					if( OccupyStrategySlot( SQUAD_SLOT_OVERWATCH ) )
					{
						return SCHED_MARINE_PLAY_CAT_AND_MOUSE;
					}
				}
			}
			else
			{
				if ( m_pSquad->GetLeader() && FOkToMakeSound( SENTENCE_PRIORITY_MEDIUM ) )
				{
					JustMadeSound( SENTENCE_PRIORITY_MEDIUM );	// squelch anything that isn't high priority so the leader can speak
				}

				// First contact, and I'm solo, or not the squad leader.
				if( HasCondition( COND_SEE_ENEMY ) && CanGrenadeEnemy() )
				{
					if( OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) )
					{
						return SCHED_RANGE_ATTACK2;
					}
				}

				return SCHED_ESTABLISH_LINE_OF_FIRE;
			}
		}
	}

	// ---------------------
	// no ammo
	// ---------------------
	if ( ( HasCondition ( COND_NO_PRIMARY_AMMO ) || HasCondition ( COND_LOW_PRIMARY_AMMO ) ) && !HasCondition( COND_CAN_MELEE_ATTACK1) )
	{
		return SCHED_HIDE_AND_RELOAD;
	}

	// ----------------------
	// LIGHT DAMAGE
	// ----------------------
	if ( HasCondition( COND_LIGHT_DAMAGE ) )
	{
		if ( GetEnemy() != NULL )
		{
			// only try to take cover if we actually have an enemy!

			// A standing guy will either crouch or run.
			// A crouching guy tries to stay stuck in.
			if( !IsCrouching() )
			{
				if( GetEnemy() && random->RandomFloat( 0, 100 ) < 50 && CouldShootIfCrouching( GetEnemy() ) )
				{
					Crouch();
				}
				else
				{
					SpeakIfAllowed( "TLK_HG_COVER" );
					return SCHED_TAKE_COVER_FROM_ENEMY;
				}
			}
		}
	}

	// If I'm scared of this enemy run away
	if ( IRelationType( GetEnemy() ) == D_FR )
	{
		if (HasCondition( COND_SEE_ENEMY )	|| 
			HasCondition( COND_SEE_FEAR )	|| 
			HasCondition( COND_LIGHT_DAMAGE ) || 
			HasCondition( COND_HEAVY_DAMAGE ))
		{
			FearSound();
			//ClearCommandGoal();
			return SCHED_RUN_FROM_ENEMY;
		}

		// If I've seen the enemy recently, cower. Ignore the time for unforgettable enemies.
		AI_EnemyInfo_t *pMemory = GetEnemies()->Find( GetEnemy() );
		if ( (pMemory && pMemory->bUnforgettable) || (GetEnemyLastTimeSeen() > (gpGlobals->curtime - 5.0)) )
		{
			// If we're facing him, just look ready. Otherwise, face him.
			if ( FInAimCone( GetEnemy()->EyePosition() ) )
				return SCHED_COMBAT_STAND;

			return SCHED_FEAR_FACE;
		}
	}

	int attackSchedule = SelectScheduleAttack();
	if ( attackSchedule != SCHED_NONE )
		return attackSchedule;

	if (HasCondition(COND_ENEMY_OCCLUDED))
	{
		// stand up, just in case
		Stand();
		DesireStand();

		return SCHED_ESTABLISH_LINE_OF_FIRE;
	}

	// --------------------------------------------------------------
	// Enemy not occluded but isn't open to attack
	// --------------------------------------------------------------
	if ( HasCondition( COND_SEE_ENEMY ) && !HasCondition( COND_CAN_RANGE_ATTACK1 ) )
	{
		AnnounceAssault(); 
		return SCHED_MARINE_ASSAULT;
	}

	return SCHED_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: Check the innate weapon LOS for an owner at an arbitrary position
//			If bSetConditions is true, LOS related conditions will also be set
//-----------------------------------------------------------------------------
// Works out the throw and stores it in m_vecTossVelocity, slightly off on purpose. No count or range check here.
bool CAI_BaseMarine::CheckCanThrowGrenade( const Vector &vecTarget )
{
	// ---------------------------------------------------------------------
	// Check that throw is legal and clear
	// ---------------------------------------------------------------------
	// FIXME: this is only valid for hand grenades, not RPG's
	Vector vecToss;
	Vector vecMins = -Vector(4,4,4);
	Vector vecMaxs = Vector(4,4,4);
	float flThrowSpeed = npc_marines_grenade_throw_speed.GetFloat();
	float flGravityAdj = RandomFloat( 1.0f, 1.125f );

	vecToss = VecCheckThrow( this, EyePosition(), vecTarget, flThrowSpeed, flGravityAdj, &vecMins, &vecMaxs );
	if ( vecToss.IsZero() )
	{
		// Have to try a high toss. Do I have enough room?
		trace_t tr;
		AI_TraceLine( EyePosition(), EyePosition() + Vector( 0, 0, 64 ), MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
		if( tr.fraction != 1.0 )
		{
			return false;
		}

		vecToss = VecCheckToss( this, EyePosition(), vecTarget, 0.5, flGravityAdj, false, &vecMins, &vecMaxs );
	}

	if ( vecToss != vec3_origin )
	{
		m_vecTossVelocity = vecToss + Vector( RandomFloat( -32.0f, 32.0f ), RandomFloat( -32.0f, 32.0f ), RandomFloat( 0.0f, 64.0f ) );

		// don't check again for a while.
		m_flNextGrenadeCheck = gpGlobals->curtime + 0.25f;
		return true;
	}
	else
	{
		// don't check again for a while.
		m_flNextGrenadeCheck = gpGlobals->curtime + 1; // one full second.
		return false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return true if the marine has grenades, hasn't checked lately, and
//			can throw a grenade at the target point.
// Input  : &vecTarget - 
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::CanThrowGrenade( const Vector &vecTarget )
{
	if( m_iNumGrenades < 1 )
	{
		// Out of grenades!
		return false;
	}

	if (gpGlobals->curtime < m_flNextGrenadeCheck )
	{
		// Not allowed to throw another grenade right now.
		return false;
	}

	float flDist;
	flDist = ( vecTarget - GetAbsOrigin() ).Length();

	// There is no minimum distance
	if( flDist > 1536 )
	{
		// Too far!
		m_flNextGrenadeCheck = gpGlobals->curtime + 1; // one full second.
		return false;
	}

	// ---------------------------------------------------------------------
	// Are any of my squad members near the intended grenade impact area?
	// ---------------------------------------------------------------------
	if ( m_pSquad )
	{
		CAI_BaseNPC *pSquadmate = m_pSquad->SquadMemberInRange( vecTarget, npc_marines_min_grenade_clear_dist.GetFloat() );
		if ( pSquadmate && pSquadmate != this )
		{
			// crap, I might blow my own guy up. Don't throw a grenade and don't check again for a while.
			m_flNextGrenadeCheck = gpGlobals->curtime + 1; // one full second.

			// Tell my squad members to clear out so I can get a grenade in
			CSoundEnt::InsertSound( SOUND_MOVE_AWAY | SOUND_CONTEXT_COMBINE_ONLY, vecTarget, npc_marines_min_grenade_clear_dist.GetFloat(), 0.1 );
			return false;
		}
	}

	return CheckCanThrowGrenade( vecTarget );
}

// The commander's MP5 grenade: 256 to 2048 units away, no squadmate within 320 of the target
bool CAI_BaseMarine::CheckCanAltFireTarget( const Vector &vecTarget )
{
	if ( !IsValidPoint( vecTarget ) )
	{
		m_flNextGrenadeCheck = gpGlobals->curtime + 1;
		return false;
	}

	float flDist = ( EyePosition() - vecTarget ).Length();
	if ( flDist > 2048 || flDist < 256 )
	{
		m_flNextGrenadeCheck = gpGlobals->curtime + 1;
		return false;
	}

	if ( m_pSquad )
	{
		if ( m_pSquad->SquadMemberInRange( vecTarget, 320 ) )
		{
			// Don't check again for a while.
			m_flNextGrenadeCheck = gpGlobals->curtime + 1;

			// Tell my squad members to clear out so I can get a grenade in
			CSoundEnt::InsertSound( SOUND_MOVE_AWAY | SOUND_CONTEXT_COMBINE_ONLY, vecTarget, 320, 0.125 );
			return false;
		}
	}

	Vector vecSrc = EyePosition();
	if ( GetActiveWeapon() )
	{
		GetActiveWeapon()->GetAttachment( "muzzle", vecSrc );
	}

	ConVarRef sk_detenator_mp5_gravity( "sk_detenator_mp5_gravity" );
	float flSpeed = npc_marines_detenator_mp5_airspeed.GetFloat();
	float flGravity = UTIL_ScaleForGravity( sk_detenator_mp5_gravity.GetFloat() );
	Vector vecMins = -Vector( 16, 16, 16 );
	Vector vecMaxs = Vector( 16, 16, 16 );

	Vector vecThrow = VecCheckThrow( this, vecSrc, vecTarget, flSpeed, flGravity, &vecMins, &vecMaxs );
	if ( vecThrow.IsZero() )
	{
		m_vecAlternativeFireTarget = vec3_invalid;
		m_flNextGrenadeCheck = gpGlobals->curtime + 1;
		return false;
	}

	m_vecAlternativeFireTarget = vecTarget;
	m_flNextGrenadeCheck = gpGlobals->curtime + 0.25f;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::CanAltFireEnemy( bool bUseFreeKnowledge )
{
	if ( !IsCommander() )
		return false;

	if ( GetActiveWeapon() )
	if ( strcmp( GetActiveWeapon()->GetClassname(), "weapon_mp5" ) )
		return false;

	if ( gpGlobals->curtime < m_flNextAltFireTime )
		return false;

	if ( gpGlobals->curtime < m_flNextGrenadeCheck )
		return false;

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecSuppressionPoint = GetSuppressionPoint();
	Vector vecTarget = vec3_invalid;

	if ( pEnemy && FVisible( pEnemy ) )
	{
		vecTarget = pEnemy->EyePosition();
	}
	else if ( IsValidPoint( vecSuppressionPoint ) )
	{
		vecTarget = vecSuppressionPoint;
	}

	return CheckCanAltFireTarget( vecTarget );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// "Closeness" below: 1 next to the enemy, 0 at a random 256 to 768 units (a quarter of that if the enemy is out
// of sight). The closer, the more often the marine backs off into cat and mouse instead of attacking.
// Frag chance when one could be thrown: 35 / 42 / 49 % on easy / normal / hard, plus 9 / 18 / 27 within 192 units.
int CAI_BaseMarine::TranslateSchedule( int scheduleType ) 
{
	switch( scheduleType )
	{
	case SCHED_MELEE_ATTACK1:
		{
			if ( RandomFloat( 0.0f, 1.0f ) < 0.5f )
				return SCHED_MARINE_PLAY_CAT_AND_MOUSE;
		}
		break;
	case SCHED_TAKE_COVER_FROM_ENEMY:
	case SCHED_STANDOFF:
		{
			return SCHED_MARINE_PLAY_CAT_AND_MOUSE;
		}
	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		{
			return SCHED_MARINE_TAKE_COVER_FROM_BEST_SOUND;
		}
		break;
	case SCHED_FAIL_ESTABLISH_LINE_OF_FIRE:
		{
			if( !IsCrouching() )
			{
				if( GetEnemy() && CouldShootIfCrouching( GetEnemy() ) )
				{
					Crouch();
					return SCHED_COMBAT_FACE;
				}
			}

			if( HasCondition( COND_SEE_ENEMY ) )
			{
				return TranslateSchedule( SCHED_TAKE_COVER_FROM_ENEMY );
			}
			else if ( !m_AssaultBehavior.HasAssaultCue() )
			{
				// Don't patrol if I'm in the middle of an assault, because 
				// I'll never return to the assault. 
				if ( GetEnemy() )
				{
					RememberUnreachable( GetEnemy() );
				}

				return TranslateSchedule( SCHED_MARINE_PATROL );
			}
		}
		break;
	case SCHED_MARINE_ASSAULT:
		{
			CBaseEntity *pEntity = GetEnemy();

			// FIXME: this should be generalized by the schedules that are selected, or in the definition of 
			// what "cover" means (i.e., trace attack vulnerability vs. physical attack vulnerability
			if (pEntity && pEntity->MyNPCPointer())
			{
				if ( !(pEntity->MyNPCPointer()->CapabilitiesGet( ) & bits_CAP_WEAPON_RANGE_ATTACK1))
				{
					return TranslateSchedule( SCHED_ESTABLISH_LINE_OF_FIRE );
				}
			}
			// don't charge forward if there's a hint group
			if (GetHintGroup() != NULL_STRING)
			{
				return TranslateSchedule( SCHED_ESTABLISH_LINE_OF_FIRE );
			}
			return SCHED_MARINE_ASSAULT;
		}
	case SCHED_ESTABLISH_LINE_OF_FIRE:
		{
			if( CanAltFireEnemy(true) && OccupyStrategySlot(SQUAD_SLOT_SPECIAL_ATTACK) )
			{
				return SCHED_MARINE_AR2_ALTFIRE;
			}

			CBaseEntity *pEnemy = GetEnemy();
			float flDist = pEnemy ? EyePosition().DistTo( pEnemy->EyePosition() ) : MAX_TRACE_LENGTH;
			int nCloseBonus = ( pEnemy && flDist < 192.0f ) ? g_pGameRules->GetSkillLevel() * 9 : 0;
			bool bThrowGrenade = RandomInt( 0, 100 ) < 35 + ( g_pGameRules->GetSkillLevel() - 1 ) * 7 + nCloseBonus;

			if ( IsGrenadier() && CanGrenadeEnemy() && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) && bThrowGrenade )
				return SCHED_MARINE_RANGE_ATTACK2;

			float flRange = RandomFloat( 256.0f, 768.0f ) * ( ( pEnemy && FVisible( pEnemy ) ) ? 1.0f : 0.25f );
			float flCloseness = 1.0f - Clamp( flDist / flRange, 0.0f, 1.0f );

			if ( RandomFloat( 0.0f, 1.0f ) < flCloseness )
				return SCHED_MARINE_PLAY_CAT_AND_MOUSE;

			if ( RandomFloat( 0.0f, 1.0f ) < ( 1.0f - flCloseness ) * 0.25f )
				return SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY;

			if ( RandomFloat( 0.0f, 1.0f ) < 0.5f )
				return SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS;

			return SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_RADIUS_TO_ENEMY_LOS;
		}
		break;
	case SCHED_HIDE_AND_RELOAD:
		{
			CBaseEntity *pEnemy = GetEnemy();
			int nCloseBonus = ( pEnemy && EyePosition().DistToSqr( pEnemy->EyePosition() ) < Square( 192.0f ) ) ? g_pGameRules->GetSkillLevel() * 9 : 0;
			bool bThrowGrenade = RandomInt( 0, 100 ) < 35 + ( g_pGameRules->GetSkillLevel() - 1 ) * 7 + nCloseBonus;

			// Any marine may throw here; in the two similar tests in this function only grenadiers and commanders do
			if( CanGrenadeEnemy() && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) && bThrowGrenade )
			{
				// If I COULD throw a grenade and I need to reload, I might throw a grenade before I hide to reload.
				return SCHED_MARINE_GRENADE_AND_RELOAD;
			}

			return SCHED_MARINE_HIDE_AND_RELOAD;
		}
		break;
	case SCHED_RANGE_ATTACK1:
		{
			if ( HasCondition( COND_NO_PRIMARY_AMMO ) || HasCondition( COND_LOW_PRIMARY_AMMO ) )
			{
				// Ditch the strategy slot for attacking (which we just reserved!)
				VacateStrategySlot();
				return TranslateSchedule( SCHED_HIDE_AND_RELOAD );
			}

			if( CanAltFireEnemy(true) && OccupyStrategySlot(SQUAD_SLOT_SPECIAL_ATTACK) )
			{
				// Since I'm holding this squadslot, no one else can try right now. If I die before the shot 
				// goes off, I won't have affected anyone else's ability to use this attack at their nearest
				// convenience.
				return SCHED_MARINE_AR2_ALTFIRE;
			}

			CBaseEntity *pEnemy = GetEnemy();
			float flDist = pEnemy ? EyePosition().DistTo( pEnemy->EyePosition() ) : MAX_TRACE_LENGTH;
			int nCloseBonus = ( pEnemy && flDist < 192.0f ) ? g_pGameRules->GetSkillLevel() * 9 : 0;
			bool bThrowGrenade = RandomInt( 0, 100 ) < 35 + ( g_pGameRules->GetSkillLevel() - 1 ) * 7 + nCloseBonus;

			if ( IsGrenadier() && CanGrenadeEnemy() && OccupyStrategySlot( SQUAD_SLOT_GRENADE1 ) && bThrowGrenade )
				return SCHED_MARINE_RANGE_ATTACK2;

			if ( IsCrouching() || ( CrouchIsDesired() && !HasCondition( COND_HEAVY_DAMAGE ) ) )
			{
				// See if we can crouch and shoot
				if (GetEnemy() != NULL)
				{
					float dist = (GetLocalOrigin() - GetEnemy()->GetLocalOrigin()).Length();

					// only crouch if they are relatively far away
					if (dist > npc_marines_crouch_min_dist.GetFloat())
					{
						// try crouching
						Crouch();

						Vector targetPos = GetEnemy()->BodyTarget(GetActiveWeapon()->GetLocalOrigin());

						// if we can't see it crouched, stand up
						if (!WeaponLOSCondition(GetLocalOrigin(),targetPos,false))
						{
							Stand();
						}
					}
				}
			}
			else
			{
				// always assume standing
				Stand();
			}

			float flRange = RandomFloat( 256.0f, 768.0f ) * ( ( pEnemy && FVisible( pEnemy ) ) ? 1.0f : 0.25f );
			if ( RandomFloat( 0.0f, 1.0f ) < 1.0f - Clamp( flDist / flRange, 0.0f, 1.0f ) )
				return SCHED_MARINE_PLAY_CAT_AND_MOUSE;

			// 16 / 31 / 47 % on easy / normal / hard: go flanking instead of standing still to shoot
			if ( ( CapabilitiesGet() & bits_CAP_MOVE_SHOOT ) && RandomFloat( 0.0f, 1.0f ) < ( ( g_pGameRules->GetSkillLevel() - 1 ) + 1.0f ) * 0.15625f )
				return TranslateSchedule( SCHED_ESTABLISH_LINE_OF_FIRE );

			if ( RandomFloat( 0.0f, 1.0f ) < 0.5f )
				return SCHED_MARINE_RANGE_ATTACK1_MOVE_RANDOM_NODE;

			return SCHED_MARINE_RANGE_ATTACK1_MOVE_COVER_FROM_ORIGIN;
		}
	case SCHED_RANGE_ATTACK2:
		{
			// If my weapon can range attack 2 use the weapon
			if (GetActiveWeapon() && GetActiveWeapon()->CapabilitiesGet() & bits_CAP_WEAPON_RANGE_ATTACK2)
			{
				return SCHED_RANGE_ATTACK2;
			}
			// Otherwise use innate attack
			else
			{
				return SCHED_MARINE_RANGE_ATTACK2;
			}
		}
	case SCHED_VICTORY_DANCE:
		{
			return SCHED_MARINE_VICTORY_DANCE;
		}
	case SCHED_MARINE_SUPPRESS:
		{
			return TranslateSchedule( SCHED_RANGE_ATTACK1 );
		}
	case SCHED_FAIL:
		{
			if ( GetEnemy() != NULL )
			{
				return SCHED_MARINE_COMBAT_FAIL;
			}
			return SCHED_FAIL;
		}

	case SCHED_MARINE_PATROL:
		{
			// If I have an enemy, don't go off into random patrol mode.
			if ( GetEnemy() && GetEnemy()->IsAlive() )
				return SCHED_MARINE_PATROL_ENEMY;

			return SCHED_MARINE_PATROL;
		}
	}

	return BaseClass::TranslateSchedule( scheduleType );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Aims at the enemy if visible, or else at the suppression point near them. bUseFreeKnowledge is ignored.
bool CAI_BaseMarine::CanGrenadeEnemy( bool bUseFreeKnowledge )
{
	if ( gpGlobals->curtime < m_flNextGrenadeCheck )
		return false;

	CBaseEntity *pEnemy = GetEnemy();
	Vector vecSuppressionPoint = GetSuppressionPoint();
	Vector vecTarget = vec3_invalid;

	if ( pEnemy && FVisible( pEnemy ) )
	{
		vecTarget = pEnemy->EyePosition();
	}
	else if ( IsValidPoint( vecSuppressionPoint ) )
	{
		vecTarget = vecSuppressionPoint;
	}

	return CanThrowGrenade( vecTarget );
}

Vector CAI_BaseMarine::GetAltFireTarget()
{
	return m_vecAlternativeFireTarget;
}

// A marine who was hit nearly stops and gets back to full speed in 1.25 s walking or 0.625 s running, divided by
// the square root of the difficulty (1 easy, 3 hard). One hit per second at most restarts it.
float CAI_BaseMarine::GetMovementSpeedScale() const
{
	Activity activity = const_cast<CAI_BaseMarine *>( this )->GetActivity();
	bool bWalk = ( activity == ACT_WALK || activity == ACT_WALK_AIM || activity == ACT_WALK_CROUCH || activity == ACT_WALK_CROUCH_AIM );
	bool bRun = ( activity == ACT_RUN || activity == ACT_RUN_AIM || activity == ACT_RUN_CROUCH || activity == ACT_RUN_CROUCH_AIM || activity == ACT_RUN_PROTECTED );
	float flScale = 1.0f;

	if ( m_NPCState != NPC_STATE_SCRIPT && ( bWalk || bRun ) )
	{
		float flCurTime = gpGlobals->curtime;
		float flRecoveryTime = bWalk ? 1.25f : 0.625f;
		float flTimeSinceTag = flCurTime - m_flLastMovementTagTime;
		if ( flTimeSinceTag >= flRecoveryTime )
			return 1.0f;

		float flSkill = Clamp( g_pGameRules ? (float)g_pGameRules->GetSkillLevel() : 1.0f, 1.0f, 3.0f );

		float flFraction = ( sqrtf( flSkill ) * flTimeSinceTag ) / flRecoveryTime;
		if ( flFraction >= 1.0f )
			return 1.0f;

		flFraction = Clamp( flFraction, 1.0f / 256.0f, 1.0f );
		flScale = ( ( flFraction * flFraction + flFraction ) * 0.5f - sqrtf( flFraction ) ) / flSkill + sqrtf( flFraction );
	}

	return flScale;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::HasShotgun()
{
	if( GetActiveWeapon() && FClassnameIs( GetActiveWeapon(), "weapon_shotgun" ) )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Only supports weapons that use clips.
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::ActiveWeaponIsFullyLoaded()
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();

	if( !pWeapon )
		return false;

	if( !pWeapon->UsesClipsForAmmo1() )
		return false;

	return ( pWeapon->Clip1() >= pWeapon->GetMaxClip1() );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::IsUsingTacticalVariant( int variant )
{
	return m_iTacticalVariant == variant;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
// First match wins: rappelling, on fire (burns 2 to 5 s, then dies), flinch, ordered grenade, make room for a
// grenade, thrown physics object, danger sound, then the behaviors (rappel, act busy, assault, standoff, follow,
// func_tank). Only after all of those does the marine fight on its own (SelectCombatSchedule).
int CAI_BaseMarine::SelectSchedule( void )
{
	if ( IsWaitingToRappel() && BehaviorSelectSchedule() )
	{
		return BaseClass::SelectSchedule();
	}

	if ( HasCondition(COND_MARINE_ON_FIRE) )
		return SCHED_MARINE_BURNING_STAND;

	int nSched = SelectFlinchSchedule();
	if ( nSched != SCHED_NONE )
		return nSched;

	if ( m_hForcedGrenadeTarget )
	{
		if ( m_flNextGrenadeCheck < gpGlobals->curtime )
		{
			Vector vecTarget = m_hForcedGrenadeTarget->WorldSpaceCenter();

			if ( IsCommander() )
			{
				if ( FVisible( m_hForcedGrenadeTarget ) )
				{
					m_vecAlternativeFireTarget = vecTarget;
					m_hForcedGrenadeTarget = NULL;
					return SCHED_MARINE_AR2_ALTFIRE;
				}
			}
			else
			{
				// If we can, throw a grenade at the target. 
				// Ignore grenade count / distance / etc
				if ( CheckCanThrowGrenade( vecTarget ) )
				{
					m_hForcedGrenadeTarget = NULL;
					return SCHED_MARINE_FORCED_GRENADE_THROW;
				}
			}
		}

		// Can't throw at the target, so lets try moving to somewhere where I can see it
		if ( !FVisible( m_hForcedGrenadeTarget ) )
		{
			return SCHED_MARINE_MOVE_TO_FORCED_GREN_LOS;
		}
	}

	if ( m_NPCState != NPC_STATE_SCRIPT)
	{
		// If we're hit by bugbait, thrash around
		if ( HasCondition( COND_MARINE_HIT_BY_BUGBAIT ) )
		{
			// Don't do this if we're mounting a func_tank
			if ( m_FuncTankBehavior.IsMounted() == true )
			{
				m_FuncTankBehavior.Dismount();
			}

			ClearCondition( COND_MARINE_HIT_BY_BUGBAIT );
			return SCHED_MARINE_BUGBAIT_DISTRACTION;
		}

		// We've been told to move away from a target to make room for a grenade to be thrown at it
		if ( HasCondition( COND_HEAR_MOVE_AWAY ) )
		{
			return SCHED_MOVE_AWAY;
		}

		// These things are done in any state but dead and prone
		if (m_NPCState != NPC_STATE_DEAD && m_NPCState != NPC_STATE_PRONE )
		{
			// Cower when physics objects are thrown at me
			if ( HasCondition( COND_HEAR_PHYSICS_DANGER ) )
			{
				return SCHED_FLINCH_PHYSICS;
			}

			// grunts place HIGH priority on running away from danger sounds.
			if ( HasCondition(COND_HEAR_DANGER) && gpGlobals->curtime > m_flNextCowardiceActTime )
			{
				m_flNextCareAboutIncomingDangerTime = m_flNextCowardiceActTime = gpGlobals->curtime + RandomFloat( 3.0f, 7.5f );
				// Keeps shooting while running from the grenade: 37.5% on easy, 50% on normal, 62.5% on hard
				m_bScaredButWillShoot = RandomFloat( 0.0f, 1.0f ) < ( g_pGameRules->GetSkillLevel() - 1 ) * 0.125f + 0.375f;

				CSound *pSound;
				pSound = GetBestSound();

				Assert( pSound != NULL );
				if ( pSound)
				{
					if ( ( pSound->m_iType & SOUND_DANGER ) && !( pSound->m_iType & SOUND_CONTEXT_EXCLUDE_COMBINE ) )
					{
						// I hear something dangerous, probably need to take cover.
						// dangerous sound nearby!, call it out
						const char *pszConcept = "TLK_HG_COVER";

						CBaseEntity *pSoundOwner = pSound->m_hOwner;
						if ( pSoundOwner )
						{
							CBlackMesaBaseGrenade *pGrenade = dynamic_cast<CBlackMesaBaseGrenade *>(pSoundOwner);
							if ( pGrenade && pGrenade->GetThrower() )
							{
								if ( IRelationType( pGrenade->GetThrower() ) != D_LI )
								{
									// special case call out for enemy grenades
									pszConcept = "TLK_HG_GREN";
								}
							}
						}

						SpeakIfAllowed( pszConcept );

						// If the sound is approaching danger, I have no enemy, and I don't see it, turn to face.
						if( !GetEnemy() && pSound->IsSoundType(SOUND_CONTEXT_DANGER_APPROACH) && pSound->m_hOwner && !FInViewCone(pSound->GetSoundReactOrigin()) )
						{
							GetMotor()->SetIdealYawToTarget( pSound->GetSoundReactOrigin() );
							return SCHED_MARINE_FACE_IDEAL_YAW;
						}

						return SCHED_TAKE_COVER_FROM_BEST_SOUND;
					}

					// JAY: This was disabled in HL1.  Test?
					if (!HasCondition( COND_SEE_ENEMY ) && ( pSound->m_iType & (SOUND_PLAYER | SOUND_COMBAT) ))
					{
						GetMotor()->SetIdealYawToTarget( pSound->GetSoundReactOrigin() );
					}
				}
			}
		}

		if( BehaviorSelectSchedule() )
		{
			return BaseClass::SelectSchedule();
		}
	}

	switch	( m_NPCState )
	{
	case NPC_STATE_IDLE:
		{
			if ( m_bShouldPatrol )
				return SCHED_MARINE_PATROL;
		}
		// NOTE: Fall through!

	case NPC_STATE_ALERT:
		{
			if( HasCondition(COND_LIGHT_DAMAGE) || HasCondition(COND_HEAVY_DAMAGE) )
			{
				AI_EnemyInfo_t *pDanger = GetEnemies()->GetDangerMemory();
				if( pDanger && FInViewCone(pDanger->vLastKnownLocation) && !BaseClass::FVisible(pDanger->vLastKnownLocation) )
				{
					// I've been hurt, I'm facing the danger, but I don't see it, so move from this position.
					return SCHED_TAKE_COVER_FROM_ORIGIN;
				}
			}

			if( HasCondition( COND_HEAR_COMBAT ) )
			{
				CSound *pSound = GetBestSound();

				if( pSound && pSound->IsSoundType( SOUND_COMBAT ) )
				{
					if( m_pSquad && m_pSquad->GetSquadMemberNearestTo( pSound->GetSoundReactOrigin() ) == this && OccupyStrategySlot( SQUAD_SLOT_INVESTIGATE_SOUND ) )
					{
						return SCHED_INVESTIGATE_SOUND;
					}
				}
			}

			// Don't patrol if I'm in the middle of an assault, because I'll never return to the assault. 
			if ( !m_AssaultBehavior.HasAssaultCue() )
			{
				if( m_bShouldPatrol || HasCondition( COND_MARINE_SHOULD_PATROL ) )
					return SCHED_MARINE_PATROL;
			}
		}
		break;

	case NPC_STATE_COMBAT:
		{
			int nSched = SelectCombatSchedule();
			if ( nSched != SCHED_NONE )
				return nSched;
		}
		break;
	}

	// no special cases here, call the base class
	return BaseClass::SelectSchedule();
}

// Runs for this marine, all living squadmates at any distance, and every other marine within flRadius units
void CAI_BaseMarine::ExecuteLambdaExpressionForEachMarine( std::function<void( CAI_BaseMarine * )> expression, float flRadius )
{
	CUtlVector<CAI_BaseMarine *> marines;
	marines.SetGrowSize( 16 );
	marines.EnsureCapacity( 64 );
	marines.AddToTail( this );

	CAI_Squad *pSquad = m_pSquad;
	if ( pSquad )
	{
		AISquadIter_t iter;
		for ( CAI_BaseNPC *pSquadmate = pSquad->GetFirstMember( &iter ); pSquadmate; pSquadmate = pSquad->GetNextMember( &iter ) )
		{
			CAI_BaseMarine *pMarine = dynamic_cast<CAI_BaseMarine *>( pSquadmate );
			if ( pMarine && pMarine->IsAlive() && !pMarine->IsMarkedForDeletion() )
			if ( marines.Find( pMarine ) == -1 )
				marines.AddToTail( pMarine );
		}
	}

	CBaseEntity *pEntity;
	for ( CEntitySphereQuery sphere( GetAbsOrigin(), flRadius, FL_NPC, PARTITION_ENGINE_SOLID_EDICTS ); ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
	{
		CAI_BaseMarine *pMarine = dynamic_cast<CAI_BaseMarine *>( pEntity );
		if ( pMarine && pMarine->IsAlive() && !pMarine->IsMarkedForDeletion() )
		if ( marines.Find( pMarine ) == -1 )
			marines.AddToTail( pMarine );
	}

	for ( CAI_BaseMarine *pMarine : marines )
	{
		expression( pMarine );
	}
}

bool CAI_BaseMarine::IsSquadmateInSpread( const Vector &sourcePos, const Vector &targetPos, float flSpread, float maxDistOffCenter )
{
	bool bInSpread = false;

	ExecuteLambdaExpressionForEachMarine( [&bInSpread, this, sourcePos, targetPos, flSpread, maxDistOffCenter]( CAI_BaseMarine *pMarine )
	{
		if ( !bInSpread && pMarine != this )
			bInSpread = PointInSpread( pMarine, sourcePos, targetPos, pMarine->GetAbsOrigin(), flSpread, maxDistOffCenter * 1.25f );
	}, 512.0f );

	return bInSpread;
}

// Marines without an enemy get this one's enemy and position. Called when talking, shooting and dying.
void CAI_BaseMarine::AlertNearbyBuddies()
{
	if ( gpGlobals->curtime < m_flLastBuddyAlertTime + 0.1875f )
		return;

	m_flLastBuddyAlertTime = gpGlobals->curtime;

	CBaseEntity *pEnemy = GetEnemy();
	if ( !pEnemy )
		return;

	ExecuteLambdaExpressionForEachMarine( [this, pEnemy]( CAI_BaseMarine *pMarine )
	{
		if ( pMarine != this && !pMarine->GetEnemy() )
		{
			pMarine->UpdateEnemyMemory( pEnemy, pEnemy->GetAbsOrigin() );
			pMarine->ForceDecisionThink();
		}
	}, RandomFloat( 384.0f, 512.0f ) );
}

//=========================================================
// DeathSound 
//=========================================================
void CAI_BaseMarine::DeathSound( const CTakeDamageInfo &info )
{
	// NOTE: The response system deals with this at the moment
	if ( GetFlags() & FL_DISSOLVING )
		return;

	if ( !IsEFlagSet( EFL_IS_BEING_LIFTED_BY_BARNACLE ) )
	{
		if ( ShouldGib( info ) )
		{
			if ( info.GetAmmoName() && FStrEq( info.GetAmmoName(), "weapon_gluon" ) )
			{
				EmitSound( "NPC_hgrunt.GibDeathGluon" );
			}
			else
			{
				EmitSound( "NPC_hgrunt.GibDeath" );
			}
		}
		else
		{
			EmitSound( "NPC_hgrunt.Death" );
		}
	}

	if ( !GetEnemy() )
	{
		CBaseEntity *pInflictor = info.GetInflictor();
		CBaseEntity *pAttacker = info.GetAttacker();

		if ( pInflictor && IRelationType( pInflictor ) == D_HT )
			SetEnemy( pInflictor );

		if ( pAttacker && IRelationType( pAttacker ) == D_HT )
			SetEnemy( pAttacker );

		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy )
		{
			EHANDLE hEnemy = pEnemy;
			m_OnFoundEnemy.Set( hEnemy, this, this );
			m_OnLostEnemyLOS.FireOutput( hEnemy, this, 0.125f );

			if ( pEnemy->IsPlayer() )
			{
				m_OnFoundPlayer.Set( hEnemy, this, this );
				m_OnLostPlayerLOS.FireOutput( hEnemy, this, 0.125f );
			}
		}
	}

	AlertNearbyBuddies();

	CSoundEnt::InsertSound( SOUND_DANGER | SOUND_MOVE_AWAY, GetAbsOrigin(), RandomFloat( 128.0f, 384.0f ), 0.25f, this, SOUNDENT_CHANNEL_INJURY );
}

// Nobody in the squad throws for 2 to 5 seconds, 0.75 less on normal and 1.5 less on hard
void CAI_BaseMarine::DeferSquadGrenades()
{
	float flNextGrenadeCheck = gpGlobals->curtime + RandomFloat( 2.0f, 5.0f ) - ( g_pGameRules->GetSkillLevel() - 1 ) * 0.75f;

	ExecuteLambdaExpressionForEachMarine( [flNextGrenadeCheck, this]( CAI_BaseMarine *pMarine )
	{
		if ( pMarine->m_flNextAltFireTime < flNextGrenadeCheck )	// tests the MP5 grenade timer, not the frag one
			pMarine->m_flNextGrenadeCheck = flNextGrenadeCheck - ( pMarine != this ? 0.25f : 0.0f );
	}, 384.0f );
}

// The same for the MP5 grenade: 3 to 7.5 seconds
void CAI_BaseMarine::DeferSquadAlternativeFire()
{
	float flNextAltFireTime = gpGlobals->curtime + RandomFloat( 3.0f, 7.5f ) - ( g_pGameRules->GetSkillLevel() - 1 ) * 0.75f;

	ExecuteLambdaExpressionForEachMarine( [flNextAltFireTime, this]( CAI_BaseMarine *pMarine )
	{
		if ( pMarine->m_flNextAltFireTime < flNextAltFireTime )
			pMarine->m_flNextAltFireTime = flNextAltFireTime - ( pMarine != this ? 0.25f : 0.0f );
	}, 384.0f );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::StartTask( const Task_t *pTask )
{
	// NOTE: This reset is required because we change it in TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY
	m_MoveAndShootOverlay.SetInitialDelay( RandomFloat( 0.125f, 0.25f ) );

	switch ( pTask->iTask )
	{
	case TASK_GET_PATH_TO_ENEMY:
	case TASK_GET_PATH_TO_ENEMY_LKP:
	case TASK_GET_CHASE_PATH_TO_ENEMY:
	case TASK_GET_PATH_TO_ENEMY_LKP_LOS:
	case TASK_GET_PATH_TO_ENEMY_CORPSE:
	case TASK_GET_PATH_TO_PLAYER:
	case TASK_GET_PATH_TO_ENEMY_LOS:
	case TASK_GET_FLANK_RADIUS_PATH_TO_ENEMY_LOS:
	case TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS:
	case TASK_GET_PATH_TO_RANGE_ENEMY_LKP_LOS:
	case TASK_FIND_COVER_FROM_BEST_SOUND:
	case TASK_FIND_LATERAL_COVER_FROM_ENEMY:
	case TASK_FIND_NODE_COVER_FROM_ENEMY:
	case TASK_FIND_NEAR_NODE_COVER_FROM_ENEMY:
	case TASK_FIND_FAR_NODE_COVER_FROM_ENEMY:
	case TASK_FIND_COVER_FROM_ORIGIN:
		{
			CBaseEntity *pEnemy = GetEnemy();
			m_vSavePosition = pEnemy ? pEnemy->GetAbsOrigin() : GetAbsOrigin();
			GetNavigator()->ClearGoal();
			BaseClass::StartTask( pTask );
		}
		break;

	case TASK_MARINE_FACE_TOSS_DIR:
		break;

	case TASK_MARINE_PLAY_CAT_AND_MOUSE:
		{
			GetNavigator()->ClearGoal();
			Remember( bits_MEMORY_INCOVER );

			m_bForceHidingUpdate = true;
			m_bSavedIsVisibleByEnemyWhileHiding = true;

			SetWait( pTask->flTaskData < 0.0625f ? RandomFloat( 2.25f, 3.375f ) : pTask->flTaskData );
		}
		break;

	case TASK_RELOAD:
		{
			if ( IsPlayingReloadingGesture() )
				return;

			CheckAmmo();

			if ( HasCondition( COND_NO_PRIMARY_AMMO ) || HasCondition( COND_LOW_PRIMARY_AMMO ) )
			{
				Activity reloadGesture = TranslateActivity( ACT_GESTURE_RELOAD );
				if ( reloadGesture != ACT_INVALID && HaveSequenceForActivity( reloadGesture ) )
				{
					Stand();

					int iLayer = AddGesture( reloadGesture );
					SetLayerPriority( iLayer, 250 );

					float flDuration = GetLayerDuration( iLayer );
					m_MoveAndShootOverlay.SuspendMoveAndShoot( flDuration );
					GetShotRegulator()->FireNoEarlierThan( m_flWaitFinished );

					ChainStartTask( TASK_MARINE_PLAY_CAT_AND_MOUSE, flDuration );
					return;
				}

				TaskFail( FAIL_BAD_ACTIVITY );
				break;
			}

			TaskComplete();
		}
		break;

	case TASK_MARINE_RESTRAINED_ADVANCE:
		{
			float flRunChance = RandomFloat( 0.0f, 1.0f ) < ( ( g_pGameRules->GetSkillLevel() - 1 ) * 0.125f + 0.375f ) * ( HasShotgun() ? 0.5f : 1.0f ) ? 1 : 0;
			m_bShouldRunWhileAdvancing = RandomFloat( 0.0f, 1.0f ) < flRunChance;
			m_flRestrainedAdvancePeriod = RandomFloat( 2.25f, 3.375f ) * ( m_bShouldRunWhileAdvancing ? 1.0f : 1.375f );

			ChainStartTask( m_bShouldRunWhileAdvancing ? TASK_RUN_PATH_TIMED : TASK_WALK_PATH_TIMED, m_flRestrainedAdvancePeriod );
		}
		break;

	// Success = walk to where the suppression point is in sight and throw a frag, failure = the fail schedule (flank)
	// 44% success at full health, rising to 87% near death.
	case TASK_MARINE_TRY_COURAGEOUS_FAILURE:
		{
			float flHealthFraction = (float)GetHealth() / (float)GetMaxHealth();
			if ( RandomFloat( 0.0f, 1.0f ) < ( 1.0f + ( 1.0f - flHealthFraction ) ) * 0.4375f )
			{
				TaskComplete();
			}
			else
			{
				TaskFail( "Courageous Failure!" );
			}
		}
		break;

	case TASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION:
		{
			Vector vecSuppressionPoint = m_vecLastReasonableSuppressionPoint;
			if ( IsValidPoint( vecSuppressionPoint ) )
			{
				m_vSavePosition = vecSuppressionPoint;
				TaskComplete();
			}
			else
			{
				TaskFail( FAIL_NO_SHOOT );
			}
		}
		break;

	case TASK_MARINE_SUPPRESSION_PROTOCOL:
		{
			Vector vecSuppressionPoint = GetSuppressionPoint();
			if ( IsValidPoint( vecSuppressionPoint ) && CanThrowGrenade( vecSuppressionPoint ) )
			{
				AlertNearbyBuddies();
				SpeakIfAllowed( "TLK_HG_THROW" );
				ChainStartTask( TASK_PLAY_SEQUENCE, ACT_RANGE_ATTACK2 );
				return;
			}

			TaskComplete();
		}
		break;

	case TASK_MOVE_AWAY_PATH:
		CAI_BaseHumanoid::StartTask( pTask );
		break;

	case TASK_MARINE_SPEAK_GREN_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_GREN" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_ALERT_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_ALERT" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_THROW_SENTENCE:
		AlertNearbyBuddies();
		DeferSquadGrenades();
		DeferSquadAlternativeFire();
		SpeakIfAllowed( "TLK_HG_THROW" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_TAUNT_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_TAUNT" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_IDLE_SENTENCE:
		SpeakIfAllowed( "TLK_HG_IDLE" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_ANSWER_SENTENCE:
		SpeakIfAllowed( "TLK_HG_ANSWER" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_HURTARM_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_HURTARM" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_HURTLEG_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_HURTLEG" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_MEDIC_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_MEDIC" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_CHARGE_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_CHARGE" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_QUEST_SENTENCE:
		SpeakIfAllowed( "TLK_HG_QUEST" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_COVER_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_COVER" );
		TaskComplete();
		break;

	case TASK_MARINE_SPEAK_HEAR_COMBAT_SENTENCE:
		AlertNearbyBuddies();
		SpeakIfAllowed( "TLK_HG_HEAR_COMBAT" );
		TaskComplete();
		break;

	case TASK_MARINE_SET_STANDING:
		{
			if ( pTask->flTaskData == 1.0f)
			{
				Stand();
			}
			else
			{
				Crouch();
			}
			TaskComplete();
		}
		break;

	case TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY:
		StartTaskChaseEnemyContinuously( pTask );
		break;

	case TASK_MARINE_PLAY_SEQUENCE_FACE_ALTFIRE_TARGET:
		if ( !CheckCanAltFireTarget( m_vecAlternativeFireTarget ) )
		{
			TaskFail( FAIL_NO_SHOOT );
		}
		SetIdealActivity( (Activity)(int)pTask->flTaskData );
		GetMotor()->SetIdealYawToTargetAndUpdate( m_vecAlternativeFireTarget, AI_KEEP_YAW_SPEED );
		break;

	case TASK_MARINE_SIGNAL_BEST_SOUND:
		if( IsInSquad() && GetSquad()->NumMembers() > 1 )
		{
			CBasePlayer *pPlayer = AI_GetSinglePlayer();

			if( pPlayer && OccupyStrategySlot( SQUAD_SLOT_EXCLUSIVE_HANDSIGN ) && pPlayer->FInViewCone( this ) )
			{
				CSound *pSound;
				pSound = GetBestSound();

				Assert( pSound != NULL );

				if ( pSound )
				{
					Vector right, tosound;

					GetVectors( NULL, &right, NULL );

					tosound = pSound->GetSoundReactOrigin() - GetAbsOrigin();
					VectorNormalize( tosound);

					tosound.z = 0;
					right.z = 0;

					if( DotProduct( right, tosound ) > 0 )
					{
						// Right
						SetIdealActivity( ACT_SIGNAL_RIGHT );
					}
					else
					{
						// Left
						SetIdealActivity( ACT_SIGNAL_LEFT );
					}

					break;
				}
			}
		}

		// Otherwise, just skip it.
		TaskComplete();
		break;

	case TASK_ANNOUNCE_ATTACK:
		{
			AlertNearbyBuddies();

			// If Primary Attack
			if ((int)pTask->flTaskData == 1)
			{
				// -----------------------------------------------------------
				// If enemy isn't facing me and I haven't attacked in a while
				// annouce my attack before I start wailing away
				// -----------------------------------------------------------
				CBaseCombatCharacter *pBCC = GetEnemyCombatCharacterPointer();

				SpeakIfAllowed( "TLK_HG_TAUNT" );

				if ( !IsCrouching() )
				{
					SetActivity(ACT_IDLE);
				}
				else
				{
					SetActivity(ACT_COWER); // This is really crouch idle
				}

				if	(pBCC && pBCC->IsPlayer() && (!pBCC->FInViewCone ( this )) &&
					(gpGlobals->curtime - m_flLastAttackTime > 2.5) )
				{
					m_flLastAttackTime = gpGlobals->curtime;

					SetWait( 0.375, 0.75 );
				}
				// -------------------------------------------------------------
				//  Otherwise move on
				// -------------------------------------------------------------
				else
				{
					TaskComplete();
				}
			}
			else
			{
				SpeakIfAllowed( "TLK_HG_THROW" );
				SetActivity(ACT_IDLE);

				SetWait( RandomFloat( 0.75, 1.5 ) );
			}
			break;
		}	

	case TASK_RUN_PATH:
	case TASK_WALK_PATH:
	case TASK_WALK_PATH_TIMED:
	case TASK_WALK_PATH_WITHIN_DIST:
	case TASK_WALK_PATH_FOR_UNITS:
	case TASK_RUN_PATH_FLEE:
	case TASK_RUN_PATH_TIMED:
	case TASK_RUN_PATH_FOR_UNITS:
	case TASK_RUN_PATH_WITHIN_DIST:
	case TASK_STRAFE_PATH:
		// grunt no longer assumes he is covered if he moves
		Forget( bits_MEMORY_INCOVER );
		BaseClass::StartTask( pTask );

		if ( IsCurSchedule( SCHED_TAKE_COVER_FROM_ENEMY ) )
		{
			if ( TaskIsComplete() && GetHintNode() )
			{
				GetHintNode()->Lock( this );
			}
		}
		else if ( GetHintNode() )
		{
			GetHintNode()->Unlock();
		}
		break;

	case TASK_MARINE_GET_PATH_TO_FORCED_GREN_LOS:
		{
			if ( !m_hForcedGrenadeTarget )
			{
				TaskFail(FAIL_NO_ENEMY);
				return;
			}

			float flMaxRange = 2000;
			float flMinRange = 0;

			Vector vecEnemy = m_hForcedGrenadeTarget->GetAbsOrigin();
			Vector vecEnemyEye = vecEnemy + m_hForcedGrenadeTarget->GetViewOffset();

			Vector posLos;
			bool found = false;

			if ( GetTacticalServices()->FindLateralLos( vecEnemyEye, &posLos ) )
			{
				float dist = ( posLos - vecEnemyEye ).Length();
				if ( dist < flMaxRange && dist > flMinRange )
					found = true;
			}

			if ( !found )
			{
				if ( GetTacticalServices()->FindLos( vecEnemy, vecEnemyEye, flMinRange, flMaxRange, 1.0, &posLos ) )
				{
					found = true;
				}
			}

			if ( !found )
			{
				TaskFail( FAIL_NO_SHOOT );
			}
			else
			{
				// else drop into run task to offer an interrupt
				m_vInterruptSavePosition = posLos;
			}
		}
		break;

	// Holds fire for the task's seconds, only in a squad of 3 or more and with the enemy over 512 units away
	case TASK_MARINE_IGNORE_ATTACKS:
		// must be in a squad
		if (m_pSquad && m_pSquad->NumMembers() > 2)
		{
			// the enemy must be far enough away
			if (GetEnemy() && (GetEnemy()->WorldSpaceCenter() - WorldSpaceCenter()).Length() > 512.0 )
			{
				m_flNextAttack = Max( gpGlobals->curtime + pTask->flTaskData, m_flNextAttack.Get() );
			}
		}
		TaskComplete( );
		break;

	case TASK_MARINE_DEFER_SQUAD_GRENADES:
		{
			DeferSquadGrenades();
			TaskComplete();
			break;
		}

	case TASK_FACE_IDEAL:
	case TASK_FACE_ENEMY:
		{
			if( pTask->iTask == TASK_FACE_ENEMY && HasCondition( COND_CAN_RANGE_ATTACK1 ) )
			{
				TaskComplete();
				return;
			}

			BaseClass::StartTask( pTask );
			bool bIsFlying = (GetMoveType() == MOVETYPE_FLY) || (GetMoveType() == MOVETYPE_FLYGRAVITY);
			if (bIsFlying)
			{
				SetIdealActivity( ACT_GLIDE );
			}

		}
		break;

	case TASK_FIND_COVER_FROM_ENEMY:
		{
			if (GetHintGroup() == NULL_STRING)
			{
				CBaseEntity *pEntity = GetEnemy();

				// FIXME: this should be generalized by the schedules that are selected, or in the definition of 
				// what "cover" means (i.e., trace attack vulnerability vs. physical attack vulnerability
				if ( pEntity )
				{
					// NOTE: This is a good time to check to see if the player is hurt.
					// Have the marines notice this and call out
					if ( !HasMemory(bits_MEMORY_PLAYER_HURT) && pEntity->IsPlayer() && pEntity->GetHealth() <= 20 )
					{
						if ( m_pSquad )
						{
							m_pSquad->SquadRemember(bits_MEMORY_PLAYER_HURT);
						}

						SpeakIfAllowed( "TLK_HG_TAUNT" );
						JustMadeSound( SENTENCE_PRIORITY_HIGH );
					}
					if ( pEntity->MyNPCPointer() )
					{
						if ( !(pEntity->MyNPCPointer()->CapabilitiesGet( ) & bits_CAP_WEAPON_RANGE_ATTACK1) && 
							!(pEntity->MyNPCPointer()->CapabilitiesGet( ) & bits_CAP_INNATE_RANGE_ATTACK1) )
						{
							TaskComplete();
							return;
						}
					}
				}
			}
			BaseClass::StartTask( pTask );

			if ( GetHintNode() )
			{
				GetHintNode()->Lock( this );
			}
		}
		break;

	case TASK_RANGE_ATTACK1:
		{
			m_flNextAttack = gpGlobals->curtime;

			CBaseCombatWeapon *pWeapon = GetActiveWeapon();
			m_nShots = 0;
			if ( pWeapon )
			{
				// Burst size and speed are "npc_attack" in the .dmx: MP5 3 to 6 shots, shotgun 1 shipped.
				// The rest times there only apply while shooting on the move or on a rope.
				m_nShots = Max( 1, pWeapon->GetRandomBurst() );
				m_flShotDelay = Max( 0.03125f, pWeapon->GetFireRate( WEAPON_ATTACK_PRIMARY ) );
				m_flStopAttackingTime = gpGlobals->curtime + m_nShots * m_flShotDelay + RandomFloat( 0.125f, 0.375f );
			}
		}
		break;

	case TASK_MARINE_DIE_INSTANTLY:
		{
			CTakeDamageInfo info;

			info.SetAttacker( this );
			info.SetInflictor( this );
			info.SetDamage( m_iHealth );
			info.SetDamageType( pTask->flTaskData );
			info.SetDamageForce( Vector( 0.1, 0.1, 0.1 ) );

			TakeDamage( info );

			TaskComplete();
		}
		break;

	case TASK_SMALL_FLINCH:
		{
			Remember(bits_MEMORY_FLINCHED);
			SetIdealActivity( GetFlinchActivity( false, false ) );
			float flDuration = ( GetSequence() > 0 ) ? SequenceDuration() : 1.25f;
			m_flNextFlinchTime = gpGlobals->curtime + flDuration + random->RandomFloat( 0.25f, 0.5f );
		}
		break;

	case TASK_BIG_FLINCH:
		{
			SetIdealActivity( GetFlinchActivity( true, false ) );
			float flDuration = ( GetSequence() > 0 ) ? SequenceDuration() : 1.5f;
			m_flNextFlinchTime = gpGlobals->curtime + flDuration + random->RandomFloat( 0.375f, 0.75f );
		}
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

//=========================================================
// RunTask
//=========================================================
void CAI_BaseMarine::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_RELOAD:
	case TASK_MARINE_PLAY_CAT_AND_MOUSE:
		{
			CBaseEntity *pEnemy = GetEnemy();
			Vector vecSuppressionPoint = GetSuppressionPoint();

			bool bVisible;
			if ( pEnemy && pEnemy->FVisible( this ) )
			{
				bVisible = true;
				m_flLastTimeVisibleByEnemyWhileHiding = gpGlobals->curtime;
			}
			else
			{
				bVisible = false;
			}

			if ( m_bSavedIsVisibleByEnemyWhileHiding != bVisible || m_bForceHidingUpdate )
			{
				m_bForceHidingUpdate = false;

				if ( bVisible )
				{
					// Runs instead of walking: 37.5 / 50 / 62.5 % on easy / normal / hard, half of that with the shotgun
					float flRunChance = RandomFloat( 0.0f, 1.0f ) < ( ( g_pGameRules->GetSkillLevel() - 1 ) * 0.125f + 0.375f ) * ( HasShotgun() ? 0.5f : 1.0f ) ? 1 : 0;
					m_bShouldRunWhileAdvancing = RandomFloat( 0.0f, 1.0f ) < flRunChance;

					GetNavigator()->ClearGoal();
					Forget( bits_MEMORY_INCOVER );
					GetNavigator()->SetMovementActivity( m_bShouldRunWhileAdvancing ? ACT_RUN : ACT_WALK );

					Vector vecCoverPos;
					if ( !GetTacticalServices()->FindCoverPos( pEnemy->GetAbsOrigin(), pEnemy->EyePosition(), 64, 256, &vecCoverPos ) && !FindCoverPos( pEnemy, &vecCoverPos ) )
					{
						vecCoverPos.Invalidate();
					}

					bool bGoalSet = false;
					if ( IsValidPoint( vecCoverPos ) )
					{
						const AI_NavGoal_t &goal = AI_NavGoal_t( vecCoverPos );
						bGoalSet = GetNavigator()->SetGoal( goal, AIN_CLEAR_PREVIOUS_STATE );
					}

					if ( !bGoalSet )
					{
						if ( !GetNavigator()->SetRandomGoal( 384.0f ) )
						{
							Vector vecDir;
							QAngle angles = GetLocalAngles();
							angles.y = GetMotor()->GetIdealYaw() + 271.0f;
							AngleVectors( angles, &vecDir );
							if ( !GetNavigator()->SetVectorGoal( vecDir, 256, 64, true ) )
							{
								float flYaw = (float)( ( (int)( GetMotor()->GetIdealYaw() + 180.0f ) % 360 + 360 ) % 360 );
								if ( flYaw < 45.0f || flYaw >= 315.0f )
									angles.y = 0.0f;
								else if ( flYaw < 135.0f )
									angles.y = 90.0f;
								else if ( flYaw < 225.0f )
									angles.y = 180.0f;
								else
									angles.y = 270.0f;

								AngleVectors( angles, &vecDir );
								GetNavigator()->SetVectorGoal( vecDir, 128, 16, false );
							}
						}
					}

					GetNavigator()->SetArrivalDirection( pEnemy );
					GetNavigator()->SetArrivalDistance( 32.0f );
					m_bSavedIsVisibleByEnemyWhileHiding = bVisible;
				}
				else if ( gpGlobals->curtime > m_flLastTimeVisibleByEnemyWhileHiding + 0.375f )
				{
					GetNavigator()->ClearGoal();
					Remember( bits_MEMORY_INCOVER );

					if ( pTask->iTask == TASK_MARINE_PLAY_CAT_AND_MOUSE )
					{
						m_flNextAttack = gpGlobals->curtime;

						if ( IsValidPoint( vecSuppressionPoint ) && CanThrowGrenade( vecSuppressionPoint ) )
						{
							AlertNearbyBuddies();
							SpeakIfAllowed( "TLK_HG_THROW" );
							SetIdealActivity( ACT_RANGE_ATTACK2 );
							DeferSquadGrenades();
							m_flNextAttack += 1.5f;
						}

						CBaseCombatWeapon *pWeapon = GetActiveWeapon();
						m_nShots = 0;
						if ( pWeapon )
						{
							m_nShots = Max( 1, pWeapon->m_iClip1.Get() );
							m_flShotDelay = Max( 0.03125f, pWeapon->GetFireRate( WEAPON_ATTACK_PRIMARY ) );
							AlertNearbyBuddies();
							SpeakIfAllowed( "TLK_HG_TAUNT" );
						}
					}

					m_bSavedIsVisibleByEnemyWhileHiding = false;
				}
			}

			if ( pEnemy )
			{
				Vector vecTarget = GetEnemyLKP();
				if ( ValidHeadTarget( pEnemy->EyePosition() ) && FVisible( pEnemy ) )
				{
					vecTarget = pEnemy->GetAbsOrigin();
				}
				else if ( IsValidPoint( vecSuppressionPoint ) )
				{
					vecTarget = vecSuppressionPoint;
				}

				GetMotor()->AddFacingTarget( vecTarget, 1.0f, 0.25f );

				if ( pTask->iTask == TASK_MARINE_PLAY_CAT_AND_MOUSE && !GetNavigator()->IsGoalActive() && gpGlobals->curtime >= m_flNextAttack )
				{
					Vector los = vecTarget - GetAbsOrigin();
					los.z = 0;
					if ( BodyDirection2D().Dot( los.Normalized() ) > 0.9659258f )
					{
						if ( WeaponLOSCondition( EyePosition(), vecTarget + ( EyePosition() - GetAbsOrigin() ), false ) && m_nShots-- > 0 )
						{
							ResetIdealActivity( ACT_RANGE_ATTACK1 );
							m_flNextAttack = gpGlobals->curtime + m_flShotDelay + ( RandomFloat( 0.0f, 1.0f ) < 0.125f ? 0.25f : 0.0f );
						}
					}
				}
			}

			if ( GetNavigator()->GetGoalType() == GOALTYPE_NONE )
			{
				m_bSavedIsVisibleByEnemyWhileHiding = false;
			}

			if ( IsWaitFinished() )
			{
				GetNavigator()->ClearGoal();
				TaskComplete();
			}
		}
		break;

	case TASK_MARINE_RESTRAINED_ADVANCE:
		ChainRunTask( m_bShouldRunWhileAdvancing ? TASK_RUN_PATH_TIMED : TASK_WALK_PATH_TIMED, m_flRestrainedAdvancePeriod );
		break;

	case TASK_MARINE_SUPPRESSION_PROTOCOL:
		ChainRunTask( TASK_PLAY_SEQUENCE, ACT_RANGE_ATTACK2 );
		break;

	case TASK_MOVE_AWAY_PATH:
		CAI_BaseHumanoid::RunTask( pTask );
		break;

	case TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY:
		RunTaskChaseEnemyContinuously( pTask );
		break;

	case TASK_MARINE_SIGNAL_BEST_SOUND:
		AutoMovement( );
		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_ANNOUNCE_ATTACK:
		{
			// Stop waiting if enemy facing me or lost enemy
			CBaseCombatCharacter* pBCC = GetEnemyCombatCharacterPointer();
			if	(!pBCC || pBCC->FInViewCone( this ))
			{
				TaskComplete();
			}

			if ( IsWaitFinished() )
			{
				TaskComplete();
			}
		}
		break;

	case TASK_MARINE_PLAY_SEQUENCE_FACE_ALTFIRE_TARGET:
		GetMotor()->SetIdealYawToTargetAndUpdate( m_vecAlternativeFireTarget, AI_KEEP_YAW_SPEED );

		if ( IsActivityFinished() )
		{
			TaskComplete();
		}
		break;

	case TASK_MARINE_FACE_TOSS_DIR:
		{
			// project a point along the toss vector and turn to face that point.
			GetMotor()->SetIdealYawToTargetAndUpdate( GetLocalOrigin() + m_vecTossVelocity * 64, AI_KEEP_YAW_SPEED );

			if ( FacingIdeal() )
			{
				TaskComplete( true );
			}
			break;
		}

	case TASK_MARINE_GET_PATH_TO_FORCED_GREN_LOS:
		{
			if ( !m_hForcedGrenadeTarget )
			{
				TaskFail(FAIL_NO_ENEMY);
				return;
			}

			if ( GetTaskInterrupt() > 0 )
			{
				ClearTaskInterrupt();

				Vector vecEnemy = m_hForcedGrenadeTarget->GetAbsOrigin();
				AI_NavGoal_t goal( m_vInterruptSavePosition, ACT_RUN, AIN_HULL_TOLERANCE );

				GetNavigator()->SetGoal( goal, AIN_CLEAR_TARGET );
				GetNavigator()->SetArrivalDirection( vecEnemy - goal.dest );
			}
			else
			{
				TaskInterrupt();
			}
		}
		break;

	case TASK_RANGE_ATTACK1:
		{
			AutoMovement( );

			CBaseEntity *pEnemy = GetEnemy();
			Vector vecSuppressionPoint = GetSuppressionPoint();

			if ( !pEnemy || m_nShots <= 0 || gpGlobals->curtime >= m_flStopAttackingTime )
			{
				TaskComplete();
				break;
			}

			Vector vecTarget = GetEnemyLKP();
			if ( ValidHeadTarget( pEnemy->EyePosition() ) && FVisible( pEnemy ) )
			{
				vecTarget = pEnemy->GetAbsOrigin();
			}
			else if ( IsValidPoint( vecSuppressionPoint ) )
			{
				vecTarget = vecSuppressionPoint;
			}

			GetMotor()->AddFacingTarget( vecTarget, 1.0f, 0.25f );

			if ( gpGlobals->curtime >= m_flNextAttack )
			{
				Vector los = vecTarget - GetAbsOrigin();
				los.z = 0;
				if ( BodyDirection2D().Dot( los.Normalized() ) > 0.9659258f )
				{
					if ( WeaponLOSCondition( EyePosition(), vecTarget + ( EyePosition() - GetAbsOrigin() ), false ) && m_nShots-- > 0 )
					{
						ResetIdealActivity( ACT_RANGE_ATTACK1 );
						m_flNextAttack = gpGlobals->curtime + m_flShotDelay;
						m_flLastAttackTime = gpGlobals->curtime;
					}
				}
			}
		}
		break;

	case TASK_FIND_COVER_FROM_ENEMY:
		BaseClass::RunTask( pTask );
		break;

	default:
		{
			BaseClass::RunTask( pTask );
			break;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Where to shoot or throw while the enemy is hidden: a point near an AI node that both the marine and the enemy
// can see. It is built from the enemy's real position, not where they were last seen. Refreshed every
// 0.375 to 0.75 seconds. Without such a node within 192 to 320 units of the enemy it is invalid, unless the enemy
// was last seen within 192 units of the marine.
Vector CAI_BaseMarine::GetSuppressionPoint()
{	float flCurTime = gpGlobals->curtime;
	if ( flCurTime > m_flNextSuppressionPointUpdate )
	{
		m_vecSuppressionPoint.Invalidate();
		m_flNextSuppressionPointUpdate = flCurTime + RandomFloat( 0.375f, 0.75f );

		CBaseCombatCharacter *pEnemy = GetEnemyCombatCharacterPointer();
		if ( pEnemy )
		{
			Vector vecEnemyLKP = GetEnemyLKP();
			if ( ( EyePosition() - vecEnemyLKP ).Length() < 192.0f )
			{
				m_vecSuppressionPoint = vecEnemyLKP;
			}

			float flRadius = RandomFloat( 192.0f, 320.0f );
			Vector vecCenter = ( pEnemy->GetAbsOrigin() + pEnemy->EyePosition() ) * 0.5f;

			CAI_Node **ppNodes = g_pBigAINet->AccessNodes();
			CNodeListFilterSimple filter( vecCenter );

			AI_NearNode_t nodes[16];
			CNodeList list( nodes, ARRAYSIZE( nodes ) );
			g_pBigAINet->ListNodesInBox( list, ARRAYSIZE( nodes ), vecCenter - Vector( flRadius, flRadius, 96.0f ), vecCenter + Vector( flRadius, flRadius, 96.0f ), &filter );

			CUtlVector<Vector> candidates;
			candidates.EnsureCapacity( ARRAYSIZE( nodes ) );
			for ( ; list.Count(); list.RemoveAtHead() )
			{
				Vector vecNode = ppNodes[ list.ElementAtHead().nodeIndex ]->GetPosition( GetHullType() );

				trace_t tr;
				AI_TraceLine( EyePosition(), vecNode, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
				if ( tr.fraction != 1.0f )
					continue;

				AI_TraceLine( vecCenter, vecNode, MASK_SHOT, pEnemy, COLLISION_GROUP_NONE, &tr );
				if ( tr.fraction != 1.0f )
					continue;

				candidates.AddToTail( vecNode );
			}

			if ( candidates.Count() )
			{
				float flIdx = sqrtf( RandomFloat( 0.0f, candidates.Count() - 1 ) ) + 0.5f;
				int iCandidate = (int)floorf( flIdx );
				Vector vecCandidate = candidates[iCandidate];

				float flFraction = Clamp( vecCenter.DistTo( EyePosition() ) / flRadius * 0.5f, 0.0f, 1.0f );
				m_vecSuppressionPoint = vecCenter + ( vecCandidate - vecCenter ) * flFraction;
			}
		}
	}

	if ( IsValidPoint( m_vecSuppressionPoint ) )
	{
		m_vecLastReasonableSuppressionPoint = m_vecSuppressionPoint;
	}

	return m_vecSuppressionPoint;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Earlier ones win. Each behavior is a member of the class, added here, and also takes keyvalues from the map
// (for example "waitingtorappel" goes to the rappel behavior).
bool CAI_BaseMarine::CreateBehaviors()
{
	AddBehavior( &m_RappelBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_StandoffBehavior );
	AddBehavior( &m_FollowBehavior );
	AddBehavior( &m_FuncTankBehavior );

	return true;
}

Vector CAI_BaseMarine::Weapon_ShootPosition( )
{
	return CBaseCombatCharacter::Weapon_ShootPosition();
}

void CAI_BaseMarine::OnRestore()
{
	BaseClass::OnRestore();

	SetupSpeechConcepts();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseMarine::IsCurTaskContinuousMove()
{
	const Task_t* pTask = GetTask();
	if ( !pTask )
		return false;

	if ( pTask->iTask == TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY )
		return true;

	if ( pTask->iTask == TASK_MARINE_RESTRAINED_ADVANCE )
		return true;

	if ( pTask->iTask == TASK_MARINE_PLAY_CAT_AND_MOUSE )
		return true;

	if ( pTask->iTask == TASK_RELOAD )
		return true;

	return BaseClass::IsCurTaskContinuousMove();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
Activity CAI_BaseMarine::NPC_TranslateActivity( Activity eNewActivity )
{
	if ( eNewActivity == ACT_ARM )
		return TranslateActivity( ACT_GESTURE_RELOAD );

	if ( eNewActivity == ACT_DISARM )
		return TranslateActivity( ACT_GESTURE_RELOAD );

	//Slaming this back to ACT_COMBINE_BUGBAIT since we don't want ANYTHING to change our activity while we burn.
	if ( HasCondition( COND_MARINE_ON_FIRE ) )
		return BaseClass::NPC_TranslateActivity( ACT_COMBINE_BUGBAIT );

	if ( eNewActivity == ACT_COMBINE_AR2_ALTFIRE )
		return ACT_RANGE_ATTACK_AR2_GRENADE;

	if (eNewActivity == ACT_RANGE_ATTACK2)
	{
		// grunt is going to a secondary long range attack. This may be a thrown 
		// grenade or fired grenade, we must determine which and pick proper sequence
		if (Weapon_OwnsThisType( "weapon_grenadelauncher" ) )
		{
			return ( Activity )ACT_COMBINE_LAUNCH_GRENADE;
		}

		CBaseEntity *pEnemy = GetEnemy();
#ifdef _MSC_VER
		if ( pEnemy )
		{
			Vector vecEnemyEye = pEnemy->EyePosition();
			if ( EyePosition().DistToSqr( vecEnemyEye ) < 256.0f * 256.0f )
			{
				if ( RandomFloat( 0.0f, 1.0f ) < 0.5f )
					return ACT_SPECIAL_ATTACK1;
				return ACT_SPECIAL_ATTACK2;
			}
		}
		return ( Activity )ACT_COMBINE_THROW_GRENADE;
#else
		bool bClose = pEnemy && EyePosition().DistToSqr( pEnemy->EyePosition() ) < 256.0f * 256.0f;
		return bClose ? ( ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? ACT_SPECIAL_ATTACK1 : ACT_SPECIAL_ATTACK2 ) : ( Activity )ACT_COMBINE_THROW_GRENADE;
#endif
	}
	else if (eNewActivity == ACT_IDLE)
	{
		if ( !IsCrouching() && ( m_NPCState == NPC_STATE_COMBAT || m_NPCState == NPC_STATE_ALERT ) )
		{
			eNewActivity = ACT_IDLE_ANGRY;
		}
	}
	else if ( eNewActivity == ACT_RUN )
	{
		return ACT_RUN_RIFLE;
	}
	else if ( eNewActivity == ACT_WALK )
	{
		if ( m_NPCState != NPC_STATE_COMBAT && m_NPCState != NPC_STATE_ALERT )
		{
			eNewActivity = ACT_WALK_EASY;
		}
	}

	if ( m_AssaultBehavior.IsRunning() )
	{
		switch ( eNewActivity )
		{
		case ACT_IDLE:
			eNewActivity = ACT_IDLE_ANGRY;
			break;

		case ACT_WALK:
			eNewActivity = ACT_WALK_AIM;
			break;

		case ACT_RUN:
			eNewActivity = ACT_RUN_AIM_RIFLE;
			break;
		}
	}

	return BaseClass::NPC_TranslateActivity( eNewActivity );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Frags thrown by marines or assassins make an EXCLUDE_COMBINE sound (grenade_frag.cpp), which marines never react to
bool CAI_BaseMarine::QueryHearSound( CSound *pSound )
{
	if ( pSound->SoundContext() & SOUND_CONTEXT_COMBINE_ONLY )
		return true;

	if ( pSound->SoundContext() & SOUND_CONTEXT_EXCLUDE_COMBINE )
		return false;

	return BaseClass::QueryHearSound( pSound );
}

int CAI_BaseMarine::SelectFailSchedule( int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode )
{
	return BaseClass::SelectFailSchedule( failedSchedule, failedTask, taskFailCode );
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CAI_BaseMarine::HandleAnimEvent( animevent_t *pEvent )
{
	bool bHandledEvent = false;

	if (pEvent->type & AE_TYPE_NEWEVENTSYSTEM)
	{
		int nEvent = pEvent->Event();
		if ( nEvent == COMBINE_AE_BEGIN_ALTFIRE )
		{
			EmitSound( "Weapon_CombineGuard.Special1" );
			bHandledEvent = true;
		}
		else if ( nEvent == COMBINE_AE_ALTFIRE )
		{
			if ( IsCommander() )
			{
				animevent_t fakeEvent;

				fakeEvent.pSource = this;
				fakeEvent.event = EVENT_WEAPON_AR2_ALTFIRE;
				GetActiveWeapon()->Operator_HandleAnimEvent( &fakeEvent, this );

				// Stop other squad members from firing alternative grenades for a while.
				DeferSquadAlternativeFire();
			}
			bHandledEvent = true;
		}
		else
		{
			BaseClass::HandleAnimEvent( pEvent );
		}
	}
	else
	{
		int nEvent = pEvent->Event();
		switch( nEvent )
		{
		// Launches the MP5 grenade. If something moved into the way since the check, it still fires, straight at the
		// target, but with 1/8 of the damage and radius.
		case COMBINE_AE_AIM:	
			{
				if ( GetSequenceActivity( GetSequence() ) == ACT_RANGE_ATTACK_AR2_GRENADE )
				{
					Vector vecSrc = EyePosition();

					CBaseCombatWeapon *pWeapon = GetActiveWeapon();
					if ( pWeapon )
					{
						pWeapon->WeaponSound( WPN_DOUBLE );
						pWeapon->GetAttachment( "muzzle", vecSrc );
						pWeapon->DoMuzzleFlash();
					}

					ConVarRef sk_detenator_mp5_gravity( "sk_detenator_mp5_gravity" );
					float flSpeed = npc_marines_detenator_mp5_airspeed.GetFloat();
					float flGravity = UTIL_ScaleForGravity( sk_detenator_mp5_gravity.GetFloat() );
					Vector vecMins = -Vector( 16, 16, 16 );
					Vector vecMaxs = Vector( 16, 16, 16 );

					Vector vecVelocity = VecCheckThrow( this, vecSrc, m_vecAlternativeFireTarget, flSpeed, flGravity, &vecMins, &vecMaxs );
					Vector vecThrow = vecVelocity;
					if ( vecVelocity.IsZero() )
					{
						Vector vecDir = ( m_vecAlternativeFireTarget - vecSrc ).Normalized() * flSpeed;
						vecDir.z += 96.0f;
						vecThrow = vecDir;
					}

					Vector vecSpin( 512, RandomFloat( -256, 256 ), 0 );
					CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_MP5_CONTACT, vecSrc, vec3_angle, vecThrow, vecSpin, this );
					if ( vecVelocity.IsZero() )
					{
						DevMsg( "It was at this moment that Commander knew he screwed up\n" );
						pGrenade->SetDamage( pGrenade->GetDamage() * 0.125f );
						pGrenade->SetDamageRadius( pGrenade->GetDamageRadius() * 0.125f );
					}

					DeferSquadAlternativeFire();
				}
				bHandledEvent = true;
				break;
			}
		case COMBINE_AE_RELOAD:
			// We never actually run out of ammo, just need to refill the clip
			if (GetActiveWeapon())
			{
				GetActiveWeapon()->WeaponSound( RELOAD_NPC );
				GetActiveWeapon()->m_iClip1 = GetActiveWeapon()->GetMaxClip1(); 
				GetActiveWeapon()->m_iClip2 = GetActiveWeapon()->GetMaxClip2();  
			}
			ClearCondition(COND_LOW_PRIMARY_AMMO);
			ClearCondition(COND_NO_PRIMARY_AMMO);
			ClearCondition(COND_NO_SECONDARY_AMMO);
			bHandledEvent = true;
			break;

		case COMBINE_AE_GREN_TOSS:
			{
				Vector vecSpin;
				vecSpin.x = random->RandomFloat( -512.0, 512.0 );
				vecSpin.y = random->RandomFloat( -512.0, 512.0 );
				vecSpin.z = random->RandomFloat( -512.0, 512.0 );

				Vector vecStart;
				GetAttachment( "anim_attachment_LH", vecStart );

				if( m_NPCState == NPC_STATE_SCRIPT )
				{
					// Use a fixed velocity for grenades thrown in scripted state.
					// Grenades thrown from a script do not count against grenades remaining for the AI to use.
					Vector forward, up, vecThrow;

					GetVectors( &forward, NULL, &up );
					vecThrow = forward * 750 + up * 175;
					CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_FRAG, vecStart, vec3_angle, vecThrow, vecSpin, this );
					pGrenade->SetDetonateTimer( npc_marines_grenade_throw_timer.GetFloat() );
				}
				else
				{
					// Use the Velocity that AI gave us.
					CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_FRAG, vecStart, vec3_angle, m_vecTossVelocity, vecSpin, this );
					pGrenade->SetDetonateTimer( npc_marines_grenade_throw_timer.GetFloat() );
					m_iNumGrenades--;
				}

				// wait a random amount of time before even looking again to see if a grenade can be thrown.
				m_flNextGrenadeCheck = gpGlobals->curtime + RandomFloat( 2, 5 ) - ( g_pGameRules->GetSkillLevel() - 1 ) * 0.75f;
			}
			bHandledEvent = true;
			break;

		case COMBINE_AE_GREN_LAUNCH:
			{
				EmitSound( "NPC_Combine.GrenadeLaunch" );

				CBaseEntity *pGrenade = CreateNoSpawn( "npc_contactgrenade", Weapon_ShootPosition(), vec3_angle, this );
				pGrenade->KeyValue( "velocity", m_vecTossVelocity );
				pGrenade->Spawn( );

				// wait a random amount of time before shooting again
				m_flNextGrenadeCheck = gpGlobals->curtime + RandomFloat( 2, 5 ) - ( g_pGameRules->GetSkillLevel() - 1 ) * 0.75f;
			}
			bHandledEvent = true;
			break;

		case COMBINE_AE_GREN_DROP:
			{
				Vector vecStart;
				GetAttachment( "anim_attachment_LH", vecStart );

				CBlackMesaBaseDetonator *pGrenade = CBlackMesaBaseDetonator::Create( DETENATOR_FRAG, vecStart, vec3_angle, m_vecTossVelocity, vec3_origin, this );
				pGrenade->SetDetonateTimer( npc_marines_grenade_throw_timer.GetFloat() );
				m_iNumGrenades--;
			}
			bHandledEvent = true;
			break;

		case COMBINE_AE_KICK:
			{
				// Does no damage, because damage is applied based upon whether the target can handle the interaction
				// Reaches 70 units, further than the 56 at which the kick starts
				CBaseEntity *pHurt = CheckTraceHullAttack( 70, -Vector(16,16,18), Vector(16,16,18), 0, DMG_CLUB );
				CBaseCombatCharacter* pBCC = ToBaseCombatCharacter( pHurt );
				if (pBCC)
				{
					Vector forward, up;
					AngleVectors( GetLocalAngles(), &forward, NULL, &up );

					if ( !pBCC->DispatchInteraction( g_interactionCombineBash, NULL, this ) )
					{
						if ( pBCC->IsPlayer() )
						{
							pBCC->ViewPunch( UTIL_QAngleFromConVar( npc_marines_melee_viewpunch ) );
							pHurt->ApplyAbsVelocityImpulse( forward * 100 + up * 50 );
						}

						CTakeDamageInfo info( this, this, npc_marines_melee_dmg.GetFloat(), DMG_CLUB );
						CalculateMeleeDamageForce( &info, forward, pBCC->GetAbsOrigin() );
						pBCC->TakeDamage( info );

						EmitSound( "NPC_hgrunt.WeaponBash" );
					}
				}			

				SpeakIfAllowed( "TLK_HG_TAUNT" );
				bHandledEvent = true;
				break;
			}

		case COMBINE_AE_CAUGHT_ENEMY:
			bHandledEvent = true;
			break;

		default:
			BaseClass::HandleAnimEvent( pEvent );
			break;

		}
	}

	if ( bHandledEvent )
	{
		m_iLastAnimEventHandled = pEvent->Event();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CAI_BaseMarine::TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	const char *pszShotLocation = NULL;
	if ( ptr->hitgroup == HITGROUP_LEFTLEG || ptr->hitgroup == HITGROUP_RIGHTLEG )
		pszShotLocation = "shotloc:leg";
	else if ( ptr->hitgroup == HITGROUP_LEFTARM || ptr->hitgroup == HITGROUP_RIGHTARM )
		pszShotLocation = "shotloc:arm";
	else if ( ptr->hitgroup == HITGROUP_STOMACH )
		pszShotLocation = "shotloc:gut";

	CFmtStrN<128> modifiers( "%s,damageammo:%s", pszShotLocation, info.GetAmmoName() );

	switch ( ptr->hitgroup )
	{
	case HITGROUP_LEFTARM:
	case HITGROUP_RIGHTARM:
		SpeakIfAllowed( "TLK_HG_HURTARM", modifiers );
		break;
	case HITGROUP_LEFTLEG:
	case HITGROUP_RIGHTLEG:
		SpeakIfAllowed( "TLK_HG_HURTLEG", modifiers );
		break;
	default:
		SpeakIfAllowed( "TLK_SHOT", modifiers );
		break;
	}

	m_flNextPainSoundTime = gpGlobals->curtime + RandomFloat( 2.5f, 5.0f );

	CAI_BaseHumanoid::TraceAttack( info, vecDir, ptr, pAccumulator );
}

//-----------------------------------------------------------------------------
//
// Schedules
//
//-----------------------------------------------------------------------------

AI_BEGIN_CUSTOM_NPC( npc_cai_basemarine, CAI_BaseMarine )

	DECLARE_TASK( TASK_MARINE_FACE_TOSS_DIR )
	DECLARE_TASK( TASK_MARINE_IGNORE_ATTACKS )
	DECLARE_TASK( TASK_MARINE_SIGNAL_BEST_SOUND )
	DECLARE_TASK( TASK_MARINE_DEFER_SQUAD_GRENADES )
	DECLARE_TASK( TASK_MARINE_CHASE_ENEMY_CONTINUOUSLY )
	DECLARE_TASK( TASK_MARINE_DIE_INSTANTLY )
	DECLARE_TASK( TASK_MARINE_PLAY_SEQUENCE_FACE_ALTFIRE_TARGET )
	DECLARE_TASK( TASK_MARINE_GET_PATH_TO_FORCED_GREN_LOS )
	DECLARE_TASK( TASK_MARINE_SET_STANDING )
	DECLARE_TASK( TASK_MARINE_SPEAK_GREN_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_ALERT_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_THROW_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_TAUNT_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_IDLE_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_ANSWER_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_HURTARM_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_HURTLEG_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_MEDIC_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_CHARGE_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_QUEST_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_COVER_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SPEAK_HEAR_COMBAT_SENTENCE )
	DECLARE_TASK( TASK_MARINE_SUPPRESSION_PROTOCOL )
	DECLARE_TASK( TASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION )
	DECLARE_TASK( TASK_MARINE_TRY_COURAGEOUS_FAILURE )
	DECLARE_TASK( TASK_MARINE_RESTRAINED_ADVANCE )
	DECLARE_TASK( TASK_MARINE_PLAY_CAT_AND_MOUSE )
	DECLARE_ACTIVITY( ACT_COMBINE_THROW_GRENADE )
	DECLARE_ACTIVITY( ACT_COMBINE_LAUNCH_GRENADE )
	DECLARE_ACTIVITY( ACT_COMBINE_BUGBAIT )
	DECLARE_ACTIVITY( ACT_COMBINE_AR2_ALTFIRE )
	DECLARE_ACTIVITY( ACT_WALK_EASY )
	DECLARE_ACTIVITY( ACT_WALK_MARCH )
	DECLARE_ANIMEVENT( COMBINE_AE_BEGIN_ALTFIRE )
	DECLARE_ANIMEVENT( COMBINE_AE_ALTFIRE )

	DECLARE_SQUADSLOT( SQUAD_SLOT_GRENADE1 )
	DECLARE_SQUADSLOT( SQUAD_SLOT_GRENADE2 )
	DECLARE_CONDITION( COND_MARINE_NO_FIRE )
	DECLARE_CONDITION( COND_MARINE_DEAD_FRIEND )
	DECLARE_CONDITION( COND_MARINE_SHOULD_PATROL )
	DECLARE_CONDITION( COND_MARINE_HIT_BY_BUGBAIT )
	DECLARE_CONDITION( COND_MARINE_ON_FIRE )
	DECLARE_CONDITION( COND_MARINE_ATTACK_SLOT_AVAILABLE )

	DECLARE_INTERACTION( g_interactionCombineBash );

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_TAKE_COVER_FROM_BEST_SOUND,

		"\tTasks\t\t TASK_SET_FAIL_SCHEDULE\t\t\t\tSCHEDULE:SCHED_MARINE_RUN_AWAY_FROM_BEST_SOUND\t\t TASK_STOP_MOVING\t\t\t\t\t0\t\t TASK_MARINE_SIGNAL_BEST_SOUND\t\t0\t\t TASK_FIND_COVER_FROM_BEST_SOUND\t0\t\t TASK_MARINE_SPEAK_COVER_SENTENCE\t0\t\t TASK_RUN_PATH\t\t\t\t\t\t0\t\t TASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\t TASK_REMEMBER\t\t\t\t\t\tMEMORY:INCOVER\t\t TASK_FACE_REASONABLE\t\t\t\t0\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_RUN_AWAY_FROM_BEST_SOUND,

		"\tTasks\t\t TASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_COWER\t\t TASK_GET_PATH_AWAY_FROM_BEST_SOUND\t\t512\t\t TASK_MARINE_SPEAK_COVER_SENTENCE\t\t0\t\t TASK_RUN_PATH_TIMED\t\t\t\t\t2.5\t\t TASK_STOP_MOVING\t\t\t\t\t\t0\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_COMBAT_FAIL,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_IDLE\t\tTASK_WAIT_FACE_ENEMY\t\t\t0.25\t\tTASK_WAIT_FACE_ENEMY_RANDOM\t\t0.25\t\tTASK_SET_TOLERANCE_DISTANCE\t\t32.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t1.25\t\tTASK_MOVE_AWAY_PATH\t\t\t\t256.0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t1.25\t\tTASK_WAIT_FACE_ENEMY\t\t\t0.25\t\tTASK_WAIT_FACE_ENEMY_RANDOM\t\t0.25\t\tTASK_SET_TOLERANCE_DISTANCE\t\t64.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t10.0\t\tTASK_GET_PATH_TO_RANDOM_NODE\t512.0\t\tTASK_RUN_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t1.75\t\tTASK_WAIT_FACE_ENEMY\t\t\t0.25\t\tTASK_WAIT_FACE_ENEMY_RANDOM\t\t0.25\t\tTASK_WAIT_PVS\t\t\t\t\t0\tInterrupts\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_VICTORY_DANCE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t\t1.5\t\tTASK_GET_PATH_TO_ENEMY_CORPSE\t\t0\t\tTASK_WALK_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\t\t\tACTIVITY:ACT_VICTORY_DANCE\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ASSAULT,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t48.0\t\tTASK_GET_PATH_TO_ENEMY_LKP\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t0.2\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t0.0\t\tTASK_RUN_PATH\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t0.0\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_ENEMY_UNREACHABLE\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_FAR_TO_ATTACK\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_ARC_TO_ENEMY_LOS,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_RADIUS_TO_ENEMY_LOS\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS\t56.25\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_MARINE_RESTRAINED_ADVANCE\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_RADIUS_TO_ENEMY_LOS,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LKP_LOS\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_FLANK_RADIUS_PATH_TO_ENEMY_LOS\t256.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_MARINE_RESTRAINED_ADVANCE\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LKP_LOS,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LOS\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_PATH_TO_ENEMY_LKP_LOS\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_MARINE_RESTRAINED_ADVANCE\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LOS,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_PATH_TO_ENEMY_LOS\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_MARINE_RESTRAINED_ADVANCE\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_IGNORE_LIGHT_PAIN\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t192.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_PATH_TO_ENEMY\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_MARINE_RESTRAINED_ADVANCE\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_IGNORE_LIGHT_PAIN,

		"\tTasks \t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_LAST_RESORT\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t192.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t3.5\t\tTASK_GET_PATH_TO_ENEMY\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t1.0\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t0.0\t\tTASK_RUN_PATH\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t0.0\t\tTASK_SET_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_COMBAT_FACE\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_ARC_TO_ENEMY_LOS\t\tTASK_MARINE_TRY_COURAGEOUS_FAILURE\t\t\t\t\t\t\t\t0.0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_RADIUS_TO_ENEMY_LOS,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_FLANK_RADIUS_TO_ENEMY_LOS\t\tTASK_MARINE_TRY_COURAGEOUS_FAILURE\t\t\t\t\t\t\t\t0.0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LKP_LOS,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LKP_LOS\t\tTASK_MARINE_TRY_COURAGEOUS_FAILURE\t\t\t\t\t\t\t\t0.0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY_LOS,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY_LOS\t\tTASK_MARINE_TRY_COURAGEOUS_FAILURE\t\t\t\t\t\t\t\t0.0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_ENEMY,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_ESTABLISH_LINE_OF_FIRE_ENEMY\t\tTASK_MARINE_TRY_COURAGEOUS_FAILURE\t\t\t\t\t\t\t\t0.0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESSION_PROTOCOL_LAST_RESORT,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\t\t\t\t\t\tSCHEDULE:SCHED_FAIL_ESTABLISH_LINE_OF_FIRE\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_SET_STANDING\t\t\t\t\t\t\t\t\t\t1.0\t\tTASK_MARINE_STORE_REASONABLE_SUPPRESSION_POINT_IN_SAVEPOSITION\t0.0\t\tTASK_SET_GOAL\t\t\t\t\t\t\t\t\t\t\t\t\tGOAL:SAVED_POSITION\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_GOAL\t\t\t\t\t\t\t\t\t\t\tPATH:LOS\t\tTASK_MARINE_SPEAK_CHARGE_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_SPEAK_TAUNT_SENTENCE\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_MARINE_SUPPRESSION_PROTOCOL\t\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t\t\t\t\t\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t\t\t\t\t\t1.25\tInterrupts\t\tCOND_SEE_ENEMY\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_COMBAT_FACE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_SET_ACTIVITY\t\t\tACTIVITY:ACT_IDLE\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t1.5\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_HIDE_AND_RELOAD,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\tSCHEDULE:SCHED_MARINE_BACK_AWAY_AND_RELOAD\t\tTASK_FIND_COVER_FROM_ENEMY\t\t\t0\t\tTASK_MARINE_SPEAK_COVER_SENTENCE\t0\t\tTASK_RUN_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_REMEMBER\t\t\t\t\t\tMEMORY:INCOVER\t\tTASK_FACE_ENEMY\t\t\t\t\t\t0\t\tTASK_RELOAD\t\t\t\t\t\t\t0\tInterrupts\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_BACK_AWAY_AND_RELOAD,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_MOVE_AWAY_AND_RELOAD\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t0\t\tTASK_FIND_BACKAWAY_FROM_SAVEPOSITION\t\t0\t\tTASK_MARINE_SPEAK_COVER_SENTENCE\t\t\t0\t\tTASK_RUN_PATH_TIMED\t\t\t\t\t\t\t2.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0\t\tTASK_RELOAD\t\t\t\t\t\t\t\t\t0\tInterrupts\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_MOVE_AWAY_AND_RELOAD,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_RELOAD\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t192.0\t\tTASK_RUN_PATH\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t1.75\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_RELOAD\t\t\t\t\t\t\t\t\t0.0\tInterrupts\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SIGNAL_SUPPRESS,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_FACE_IDEAL\t\t\t\t\t0\t\tTASK_PLAY_SEQUENCE_FACE_ENEMY\tACTIVITY:ACT_SIGNAL_GROUP\t\tTASK_MARINE_SET_STANDING\t\t0\t\tTASK_RANGE_ATTACK1\t\t\t\t0\tInterrupts\t\tCOND_ENEMY_DEAD\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_WEAPON_BLOCKED_BY_FRIEND\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_SUPPRESS,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t0\t\tTASK_MARINE_SET_STANDING\t0\t\tTASK_RANGE_ATTACK1\t\t\t0\tInterrupts\t\tCOND_ENEMY_DEAD\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE\t\tCOND_WEAPON_BLOCKED_BY_FRIEND"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_RANGE_ATTACK1_MOVE_RANDOM_NODE,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_RANGE_ATTACK1_MOVE_AWAY\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t\t\t0.0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t\t\t1.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t0.125\t\tTASK_RANGE_ATTACK1\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t\t0.25\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t3.5\t\tTASK_GET_PATH_TO_RANDOM_NODE\t\t\t\t384.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t2.75\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_WEAPON_BLOCKED_BY_FRIEND\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_RANGE_ATTACK1_MOVE_COVER_FROM_ORIGIN,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_RANGE_ATTACK1_MOVE_AWAY\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t\t\t0.0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t\t\t1.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t0.125\t\tTASK_RANGE_ATTACK1\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t\t0.25\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t3.5\t\tTASK_FIND_COVER_FROM_ENEMY\t\t\t\t\t0.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t0.0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t2.25\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_WEAPON_BLOCKED_BY_FRIEND\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_RANGE_ATTACK1_MOVE_AWAY,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t\t\t0.0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t\t\t1.0\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t0.125\t\tTASK_RANGE_ATTACK1\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_IGNORE_ATTACKS\t\t\t\t\t0.25\t\tTASK_STORE_ENEMY_POSITION_IN_SAVEPOSITION\t0.0\t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t48.0\t\tTASK_SET_ROUTE_SEARCH_TIME\t\t\t\t\t1.75\t\tTASK_MOVE_AWAY_PATH\t\t\t\t\t\t\t192.0\t\tTASK_WALK_PATH\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t1.75\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_HEAVY_DAMAGE\t\tCOND_LOW_PRIMARY_AMMO\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_WEAPON_BLOCKED_BY_FRIEND\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_GIVE_WAY\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_MARINE_NO_FIRE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_AR2_ALTFIRE,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t\t\t0\t\tTASK_MARINE_SPEAK_COVER_SENTENCE\t\t\t\t\t0\t\tTASK_PLAY_SEQUENCE\t\t\t\t\t\t\t\t\tACTIVITY:ACT_SIGNAL_TAKECOVER\t\tTASK_MARINE_SPEAK_THROW_SENTENCE\t\t\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t\t\t\t\t\t0.125\t\tTASK_WAIT_RANDOM\t\t\t\t\t\t\t\t\t0.25\t\tTASK_MARINE_PLAY_SEQUENCE_FACE_ALTFIRE_TARGET\t\tACTIVITY:ACT_COMBINE_AR2_ALTFIRE\t\tTASK_WAIT_FACE_ENEMY\t\t\t\t\t\t\t\t0.125\t\tTASK_WAIT_FACE_ENEMY_RANDOM\t\t\t\t\t\t\t0.25\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_FORCED_GRENADE_THROW,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_MARINE_FACE_TOSS_DIR\t\t\t0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t2\t\tTASK_PLAY_SEQUENCE\t\t\t\t\tACTIVITY:ACT_RANGE_ATTACK2\t\tTASK_MARINE_DEFER_SQUAD_GRENADES\t0\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_MOVE_TO_FORCED_GREN_LOS,

		"\tTasks \t\tTASK_SET_TOLERANCE_DISTANCE\t\t\t\t\t48\t\tTASK_MARINE_GET_PATH_TO_FORCED_GREN_LOS\t\t0\t\tTASK_MARINE_SPEAK_THROW_SENTENCE\t\t\t0\t\tTASK_RUN_PATH\t\t\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t\t\t0\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_RANGE_ATTACK2,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_MARINE_FACE_TOSS_DIR\t\t\t0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t2\t\tTASK_PLAY_SEQUENCE\t\t\t\t\tACTIVITY:ACT_RANGE_ATTACK2\t\tTASK_MARINE_DEFER_SQUAD_GRENADES\t0\t\tTASK_SET_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_TAKE_COVER_FROM_ENEMY\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_GRENADE_AND_RELOAD,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_MARINE_FACE_TOSS_DIR\t\t\t0\t\tTASK_ANNOUNCE_ATTACK\t\t\t\t2\t\tTASK_PLAY_SEQUENCE\t\t\t\t\tACTIVITY:ACT_RANGE_ATTACK2\t\tTASK_MARINE_DEFER_SQUAD_GRENADES\t0\t\tTASK_SET_SCHEDULE\t\t\t\t\tSCHEDULE:SCHED_HIDE_AND_RELOAD\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_PATROL,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_WANDER\t\t\t\t\t\t8192\t\tTASK_WALK_PATH\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t0\t\tTASK_STOP_MOVING\t\t\t\t0\t\tTASK_FACE_REASONABLE\t\t\t0\t\tTASK_WAIT\t\t\t\t\t\t0.5\t\tTASK_WAIT_RANDOM\t\t\t\t1.5\t\tTASK_SET_SCHEDULE\t\t\t\tSCHEDULE:SCHED_MARINE_PATROL\tInterrupts\t\tCOND_ENEMY_DEAD\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_NEW_ENEMY\t\tCOND_SEE_ENEMY\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_BUGBAIT_DISTRACTION,

		"\tTasks\t\tTASK_STOP_MOVING\t\t0\t\tTASK_RESET_ACTIVITY\t\t0\t\tTASK_PLAY_SEQUENCE\t\tACTIVITY:ACT_COMBINE_BUGBAIT\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_CHARGE_TURRET,

		"\tTasks\t\tTASK_MARINE_DEFER_SQUAD_GRENADES\t0\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\tSCHEDULE:SCHED_CHASE_ENEMY_FAILED\t\tTASK_GET_CHASE_PATH_TO_ENEMY\t\t300\t\tTASK_RUN_PATH\t\t\t\t\t\t0\t\tTASK_WAIT_FOR_MOVEMENT\t\t\t\t0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t0\tInterrupts\t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_ENEMY_UNREACHABLE\t\tCOND_CAN_MELEE_ATTACK1\t\tCOND_CAN_MELEE_ATTACK2\t\tCOND_TOO_CLOSE_TO_ATTACK\t\tCOND_TASK_FAILED\t\tCOND_LOST_ENEMY\t\tCOND_BETTER_WEAPON_AVAILABLE\t\tCOND_HEAR_DANGER"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_PATROL_ENEMY,

		"\tTasks\t\tTASK_STOP_MOVING\t\t\t\t\t0\t\tTASK_WAIT_FACE_ENEMY\t\t\t\t0.5\t\tTASK_MARINE_SPEAK_ALERT_SENTENCE\t0.0\t\tTASK_WAIT_FACE_ENEMY_RANDOM\t\t\t1.5\tInterrupts\t\tCOND_ENEMY_DEAD\t\tCOND_LIGHT_DAMAGE\t\tCOND_HEAVY_DAMAGE\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_NEW_ENEMY\t\tCOND_SEE_ENEMY\t\tCOND_CAN_RANGE_ATTACK1\t\tCOND_CAN_RANGE_ATTACK2"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_BURNING_STAND,

		"\tTasks\t\tTASK_SET_ACTIVITY\t\t\t\tACTIVITY:ACT_COMBINE_BUGBAIT\t\tTASK_RANDOMIZE_FRAMERATE\t\t20\t\tTASK_WAIT\t\t\t\t\t\t2\t\tTASK_WAIT_RANDOM\t\t\t\t3\t\tTASK_MARINE_DIE_INSTANTLY\t\tDMG_BURN\t\tTASK_WAIT\t\t\t\t\t\t1.0\t\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_FACE_IDEAL_YAW,

		"\tTasks\t\tTASK_FACE_IDEAL\t\t\t\t0\t\tInterrupts"
	)

	DEFINE_SCHEDULE
	(
		SCHED_MARINE_PLAY_CAT_AND_MOUSE,

		"\tTasks\t\tTASK_SET_FAIL_SCHEDULE\t\t\t\t\t\tSCHEDULE:SCHED_MARINE_SUPPRESSION_PROTOCOL_ELOF_FLANK_ARC_TO_ENEMY_LOS\t\tTASK_STOP_MOVING\t\t\t\t\t\t\t0.0\t\tTASK_FACE_ENEMY\t\t\t\t\t\t\t\t0.0\t\tTASK_MARINE_PLAY_CAT_AND_MOUSE\t\t\t\t0.0\t\tInterrupts \t\tCOND_NEW_ENEMY\t\tCOND_ENEMY_DEAD\t\tCOND_NO_PRIMARY_AMMO\t\tCOND_HEAR_DANGER\t\tCOND_HEAR_MOVE_AWAY\t\tCOND_HEAVY_DAMAGE\t\tCOND_LIGHT_DAMAGE"
	)

AI_END_CUSTOM_NPC()

//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa personnel (scientists and security guards)
//
// Turning on the player:
// - Hurting a colleague makes it hostile for 6 seconds (security guards use their own rules, npc_human_security.cpp).
//   Not if it follows the player, is in a script or a fight with an NPC, or if the damage was an explosion.
// - Killing one makes every armed colleague (and every guard) who saw the victim hostile until death, if the player is
//   within 500 units of it.
// - Colleagues with keyvalue GameEndAlly 1 never turn hostile.
// Following: started and stopped with the use key. Not possible while the global "predisaster" is on (the levels before
// the accident), with spawnflag 65536 or after input DisableFollow. Followers regain about 3 health per second
// (sk_ally_regen_time), half of that on hard and 1.5 times on easy.
//
//=============================================================================//

#include "cbase.h"
#include "ai_basecolleague.h"
#include "ai_squad.h"
#include "ai_memory.h"
#include "ai_senses.h"
#include "soundent.h"
#include "npcevent.h"
#include "eventlist.h"
#include "player.h"
#include "basecombatweapon.h"
#include "sceneentity.h"
#include "globalstate.h"
#include "vstdlib/random.h"
#include "bms_basedetenator.h"
#include "fmtstr.h"
#include "animation.h"
#include "npc_alien_slave.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_COLLEAGUE_PREVENT_FOLLOW		( 1 << 16 )		// 65536, changed by EnableFollow/DisableFollow
#define SF_COLLEAGUE_SKIP_HELLO			( 1 << 17 )		// 131072, doesn't greet the player
#define SF_COLLEAGUE_NO_GENERAL_IDLES	( 1 << 20 )		// 1048576, no chatter; ai_ally_manager doesn't count these

enum
{
	COLLEAGUE_EXPRESSION_NONE = 0,
	COLLEAGUE_EXPRESSION_SCARED,
	COLLEAGUE_EXPRESSION_NORMAL,
	COLLEAGUE_EXPRESSION_ANGRY,
};

enum
{
	COLLEAGUE_SENTENCE_GRENADE_FOE = 1100,
	COLLEAGUE_SENTENCE_GRENADE_FRIEND,
};

#define COLLEAGUE_EXPRESSIONS_PER_STATE	1

// One face per state: idle, alert, combat.
const char *ScaredExpressions[] =
{
	"scenes/Expressions/colleague_scared_idle_01.vcd",
	"scenes/Expressions/colleague_scared_alert_01.vcd",
	"scenes/Expressions/colleague_scared_combat_01.vcd",
};

const char *NormalExpressions[] =
{
	"scenes/Expressions/colleague_normal_idle_01.vcd",
	"scenes/Expressions/colleague_normal_alert_01.vcd",
	"scenes/Expressions/colleague_normal_combat_01.vcd",
};

const char *AngryExpressions[] =
{
	"scenes/Expressions/colleague_angry_idle_01.vcd",
	"scenes/Expressions/colleague_angry_alert_01.vcd",
	"scenes/Expressions/colleague_angry_combat_01.vcd",
};

int AE_NPC_ITEM_ATTACH;
int AE_NPC_ITEM_DROP;
int AE_NPC_ITEM_REMOVE;

// Black Mesa's model events keep the new-system id in the high half of 'event' (see animevent_t::Event())
static inline int StudioEventIndex( const mstudioevent_t *pEvent )
{
	if ( pEvent->type & AE_TYPE_NEWEVENTSYSTEM )
		return reinterpret_cast< const unsigned short * >( &pEvent->event )[1];
	return pEvent->event;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CAI_BaseColleague::GetSoundInterests()
{
	return SOUND_WORLD | SOUND_COMBAT | SOUND_PLAYER | SOUND_DANGER | SOUND_BULLET_IMPACT | SOUND_PHYSICS_DANGER | SOUND_MOVE_AWAY;
}

bool CAI_BaseColleague::AllowGeneralIdleTalk()
{
	return !HasSpawnFlags( SF_COLLEAGUE_NO_GENERAL_IDLES );
}

bool CAI_BaseColleague::IsCommandable()
{
	return false;
}

bool CAI_BaseColleague::IsProvoked()
{
	return HasMemory( bits_MEMORY_PROVOKED );
}

bool CAI_BaseColleague::IsReadinessCapable()
{
	return true;
}

void CAI_BaseColleague::OnKilledNPC( CBaseCombatCharacter *pKilled )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
Disposition_t CAI_BaseColleague::IRelationType( CBaseEntity *pTarget )
{
	if ( IsProvoked() )
	{
		if ( pTarget && pTarget->IsPlayer() )
			return D_HT;
	}

#ifdef _MSC_VER
	CNPC_AlienSlave *pSlave = dynamic_cast< CNPC_AlienSlave * >( pTarget );
	// Friends with vortigaunts that are not under the Nihilanth's control.
	if ( pSlave && !pSlave->IsPossessed() )
		return D_LI;
#else
	if ( pTarget && dynamic_cast< CNPC_AlienSlave * >( pTarget ) && !dynamic_cast< CNPC_AlienSlave * >( pTarget )->IsPossessed() )
		return D_LI;
#endif

	return BaseClass::IRelationType( pTarget );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
const char *CAI_BaseColleague::SelectRandomExpressionForState( NPC_STATE state )
{
	if ( IsRunningScriptedScene( this ) == true )
		return NULL;

	int iExpressionState = 0;
	switch ( state )
	{
	case NPC_STATE_IDLE:
		iExpressionState = 0;
		break;

	case NPC_STATE_ALERT:
		iExpressionState = 1;
		break;

	case NPC_STATE_COMBAT:
		iExpressionState = 2;
		break;

	default:
		if ( !CanSpeakWhileScripting() )
			return NULL;
		break;
	}

	switch ( m_ExpressionType )
	{
	case COLLEAGUE_EXPRESSION_SCARED:
		return ScaredExpressions[ iExpressionState + RandomInt( 0, COLLEAGUE_EXPRESSIONS_PER_STATE - 1 ) ];

	case COLLEAGUE_EXPRESSION_NORMAL:
		return NormalExpressions[ iExpressionState + RandomInt( 0, COLLEAGUE_EXPRESSIONS_PER_STATE - 1 ) ];

	case COLLEAGUE_EXPRESSION_ANGRY:
		return AngryExpressions[ iExpressionState + RandomInt( 0, COLLEAGUE_EXPRESSIONS_PER_STATE - 1 ) ];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
float CAI_BaseColleague::PlayScene( const char *pszScene, float flDelay, AI_Response *response, IRecipientFilter *filter )
{
	if ( GetExpression() )
	{
		float flTime = gpGlobals->curtime + flDelay;
		if ( flTime > m_flNextRandomExpressionTime )
			m_flNextRandomExpressionTime = flTime;
		ClearExpression();
	}

	return BaseClass::PlayScene( pszScene, flDelay, response, filter );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::OnStartSpeaking()
{
	if ( GetExpression() )
	{
		float flTime = GetExpresser()->GetTimeSpeechComplete() + 0.2f;
		if ( flTime > m_flNextRandomExpressionTime )
			m_flNextRandomExpressionTime = flTime;
		ClearExpression();
	}

	BaseClass::OnStartSpeaking();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Precache()
{
	BaseClass::Precache();

	if ( m_ExpressionType == COLLEAGUE_EXPRESSION_NONE )
	{
		m_ExpressionType = IsPredisaster() ? COLLEAGUE_EXPRESSION_NORMAL : RandomInt( COLLEAGUE_EXPRESSION_SCARED, COLLEAGUE_EXPRESSION_NORMAL );
	}

#ifdef _MSC_VER
	for ( int i = 0; i < 3; i++ )
	{
		PrecacheInstancedScene( ScaredExpressions[i] );
		PrecacheInstancedScene( NormalExpressions[i] );
		PrecacheInstancedScene( AngryExpressions[i] );
	}
#else
	PrecacheInstancedScene( ScaredExpressions[0] );
	PrecacheInstancedScene( NormalExpressions[0] );
	PrecacheInstancedScene( AngryExpressions[0] );
	PrecacheInstancedScene( ScaredExpressions[1] );
	PrecacheInstancedScene( NormalExpressions[1] );
	PrecacheInstancedScene( AngryExpressions[1] );
	PrecacheInstancedScene( ScaredExpressions[2] );
	PrecacheInstancedScene( NormalExpressions[2] );
	PrecacheInstancedScene( AngryExpressions[2] );
#endif
}

//-----------------------------------------------------------------------------
// Purpose: precache the items the model's sequences attach to the hands
//-----------------------------------------------------------------------------
void CAI_BaseColleague::PrecacheModelComponents()
{
	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( !pStudioHdr )
		return;

	VerifySequenceIndex( pStudioHdr );

	for ( int i = 0; i < pStudioHdr->GetNumSeq(); i++ )
	{
		mstudioseqdesc_t &seqdesc = pStudioHdr->pSeqdesc( i );
		for ( int j = 0; j < seqdesc.numevents; j++ )
		{
			mstudioevent_t *pEvent = seqdesc.pEvent( j );
			if ( pEvent->type & AE_TYPE_NEWEVENTSYSTEM )
			{
				if ( StudioEventIndex( pEvent ) == AE_NPC_ITEM_ATTACH )
				{
					UTIL_PrecacheOther( pEvent->pszOptions() );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Spawn()
{
	BaseClass::Spawn();

	PrecacheModelComponents();

	if ( !IsGameEndAlly() )
	{
		CapabilitiesRemove( bits_CAP_FRIENDLY_DMG_IMMUNE );
	}

	if ( HasSpawnFlags( SF_COLLEAGUE_SKIP_HELLO ) )
	{
		if ( !GetExpresser()->SpokeConcept( TLK_HELLO ) )
		{
			GetExpresser()->SetSpokeConcept( TLK_HELLO, NULL );
		}
	}

	SetUse( &CAI_BaseColleague::Use );

	m_flProvokedDuration = 0;

	AddContext( "noanswer:0" );
	AddContext( "noquestion:0" );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Activate()
{
	// Also runs after a save is loaded, so every colleague is back at full health then.
	m_iHealth = GetMaxHealth();

	BaseClass::Activate();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::DoCustomSpeechAI()
{
	if ( GetEnemy() && HasCondition( COND_NEW_ENEMY ) )
	{
		SpeakIfAllowed( "TLK_NEW_ENEMY", UTIL_VarArgs( "enemy:%s", GetEnemy()->GetClassname() ) );
	}

	CBasePlayer *pPlayer = AI_GetSinglePlayer();
	if ( pPlayer )
	{
		if ( !HasMemory( bits_MEMORY_PROVOKED ) )
		{
			CBaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
			if ( pWeapon )
			{
				// Reminds the player to reload when less than 75% of the clip is left.
				if ( pWeapon->UsesClipsForAmmo1() &&
					pWeapon->Clip1() < ( pWeapon->GetMaxClip1() * .75 ) &&
					pWeapon->GetActivity() != ACT_RELOAD &&
					pPlayer->GetAmmoCount( pWeapon->GetPrimaryAmmoType() ) )
				{
					SpeakIfAllowed( TLK_PLRELOAD );
				}
			}
		}
	}

	BaseClass::DoCustomSpeechAI();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::ShouldStopFollowing( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return true;

#ifdef _MSC_VER
	if ( m_FollowBehavior.GetFollowTarget() && m_FollowBehavior.GetFollowTarget()->IsPlayer() )
		return true;

	return false;
#else
	if ( !m_FollowBehavior.GetFollowTarget() )
		return false;

	return m_FollowBehavior.GetFollowTarget()->IsPlayer();
#endif
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::InputCeaseFollowing( inputdata_t &inputdata )
{
	m_FollowBehavior.SetFollowTarget( NULL );
	RemoveFromSquad();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::GatherConditions()
{
	if ( m_FollowBehavior.GetFollowTarget() && m_FollowBehavior.GetFollowTarget()->IsPlayer() )
	{
		if ( IsPredisaster() || HasSpawnFlags( SF_COLLEAGUE_PREVENT_FOLLOW ) || m_NPCState == NPC_STATE_SCRIPT || IsCurSchedule( SCHED_AISCRIPT ) || IsInAScript() )
		{
			m_FollowBehavior.SetFollowTarget( NULL );
			if ( m_pSquad && MAKE_STRING( m_pSquad->GetName() ) == GetPlayerSquadName() )
			{
				RemoveFromSquad();
			}
		}
	}

	if ( IsProvoked() && !IsProvokedForever() )
	{
		if ( !GetEnemy() )
		{
			Forget( bits_MEMORY_PROVOKED );
		}
		else
		{
			AI_EnemyInfo_t *pEnemyInfo = GetEnemies()->Find( GetEnemy() );
			if ( !GetEnemy()->IsPlayer() || ( pEnemyInfo && gpGlobals->curtime - pEnemyInfo->timeFirstSeen >= m_flProvokedDuration ) )
			{
				Forget( bits_MEMORY_PROVOKED );
			}
		}

		if ( !IsProvoked() && !IsGameEndAlly() )
		{
			CapabilitiesAdd( bits_CAP_NO_HIT_PLAYER );
		}
	}

	BaseClass::GatherConditions();

	AIEnemiesIter_t iter;
	// Calls for help with three or more living enemies within 128 units, all seen in the last half second.
	float flNumEnemies = 0;
	for ( AI_EnemyInfo_t *pEMemory = GetEnemies()->GetFirst( &iter ); pEMemory != NULL; pEMemory = GetEnemies()->GetNext( &iter ) )
	{
		if ( IRelationType( pEMemory->hEnemy ) != D_NU && IRelationType( pEMemory->hEnemy ) != D_LI &&
			pEMemory->hEnemy->GetAbsOrigin().DistToSqr( GetAbsOrigin() ) <= Square( 128 ) )
		{
			if ( pEMemory->hEnemy && pEMemory->hEnemy->IsAlive() &&
				gpGlobals->curtime - pEMemory->timeLastSeen <= 0.5f &&
				pEMemory->hEnemy->Classify() != CLASS_BULLSEYE )
			{
				flNumEnemies += 1;
			}
		}
	}

	if ( flNumEnemies > 2 )
	{
		SpeakIfAllowed( TLK_HELP_ME );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	SetCustomInterruptCondition( COND_RECEIVED_ORDERS );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::IsPredisaster()
{
	return GlobalEntity_GetState( GlobalEntity_GetIndex( "predisaster" ) ) == GLOBAL_ON;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::ModifyOrAppendCriteria( AI_CriteriaSet &set )
{
	BaseClass::ModifyOrAppendCriteria( set );

	set.AppendCriteria( "predisaster", IsPredisaster() ? "1" : "0" );
	set.AppendCriteria( "provoked", IsProvoked() ? "1" : "0" );
	set.AppendCriteria( "gameendally", IsGameEndAlly() ? "1" : "0" );
	set.AppendCriteria( "followingplayer", ( m_FollowBehavior.GetFollowTarget() && m_FollowBehavior.GetFollowTarget()->IsPlayer() ) ? "1" : "0" );
	set.AppendCriteria( "allowgeneralidles", AllowGeneralIdleTalk() ? "1" : "0" );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CSound *CAI_BaseColleague::GetBestSound( int validTypes )
{
	AISoundIter_t iter;
	for ( CSound *pSound = GetSenses()->GetFirstHeardSound( &iter ); pSound; pSound = GetSenses()->GetNextHeardSound( &iter ) )
	{
		if ( pSound->FIsSound() && ( pSound->m_iType & SOUND_CONTEXT_PLAYER_VEHICLE ) )
			return pSound;
	}

	return BaseClass::GetBestSound( validTypes );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CAI_BaseColleague::SelectSchedule()
{
	return BaseClass::SelectSchedule();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::ShouldRegenerateHealth()
{
#ifdef _MSC_VER
	if ( Classify() != CLASS_PLAYER_ALLY_VITAL )
	{
		if ( m_FollowBehavior.GetFollowTarget() && m_FollowBehavior.GetFollowTarget()->IsPlayer() )
			return true;

		return false;
	}

	return true;
#else
	if ( Classify() == CLASS_PLAYER_ALLY_VITAL )
		return true;

	if ( !m_FollowBehavior.GetFollowTarget() )
		return false;

	return m_FollowBehavior.GetFollowTarget()->IsPlayer();
#endif
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::IgnorePlayerPushing()
{
	if ( IsScripting() || IsPredisaster() )
		return true;

	// Only colleagues who follow someone step aside for the player.
	if ( !m_FollowBehavior.GetFollowTarget() )
		return true;

	return BaseClass::IgnorePlayerPushing();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( pCaller && pCaller->IsPlayer() )
	{
		AddLookTarget( pCaller, 1.0, 0.5, 0.2 );
		ToggleFollow( pCaller );
		m_OnPlayerUse.FireOutput( pActivator, pCaller );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Event_KilledOther( CBaseEntity *pVictim, const CTakeDamageInfo &info )
{
	if ( pVictim->IsNPC() )
	{
		SpeakIfAllowed( TLK_ENEMY_DEAD, UTIL_VarArgs( "enemy:%s", pVictim->GetClassname() ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::IsScripting()
{
	return ( m_NPCState == NPC_STATE_SCRIPT || IsCurSchedule( SCHED_AISCRIPT ) || IsInAScript() || !IsInterruptable() );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Hates the player for flDuration seconds, or until death if it is negative, and stops following.
void CAI_BaseColleague::BecomeProvoked( CBaseEntity *pEnemy, float flDuration )
{
	if ( !pEnemy || IsGameEndAlly() )
		return;

	CapabilitiesRemove( bits_CAP_NO_HIT_PLAYER );
	Remember( bits_MEMORY_PROVOKED );

	m_FollowBehavior.SetFollowTarget( NULL );
	if ( m_pSquad && MAKE_STRING( m_pSquad->GetName() ) == GetPlayerSquadName() )
	{
		RemoveFromSquad();
	}

	SetEnemy( pEnemy );
	if ( GetEnemy() == pEnemy )
	{
		UpdateEnemyMemory( GetEnemy(), GetEnemy()->GetAbsOrigin(), GetEnemy() );

		AI_EnemyInfo_t *pEnemyInfo = GetEnemies()->Find( GetEnemy() );
		if ( pEnemyInfo )
		{
			m_flProvokedDuration = flDuration;
			pEnemyInfo->timeFirstSeen = gpGlobals->curtime;
		}
	}

	m_ExpressionType = GetActiveWeapon() ? COLLEAGUE_EXPRESSION_ANGRY : COLLEAGUE_EXPRESSION_SCARED;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::ShouldPreventFollowing()
{
	return ( IsPredisaster() || IsScripting() || IsProvoked() || HasSpawnFlags( SF_COLLEAGUE_PREVENT_FOLLOW ) );
}

bool CAI_BaseColleague::PreventFollowPlayer()
{
	return ( IsPredisaster() || HasSpawnFlags( SF_COLLEAGUE_PREVENT_FOLLOW ) );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CAI_BaseColleague::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	CTakeDamageInfo subInfo = info;

	CBaseEntity *pAttacker = subInfo.GetAttacker();
	CBaseEntity *pInflictor = subInfo.GetInflictor();

	if ( pAttacker && pAttacker->IsPlayer() )
	{
		// Only hits that don't kill. Deaths are handled in Event_Killed().
		if ( m_iHealth - subInfo.GetDamage() > 0 )
		{
			PlayerInfractionAnyalizer( subInfo );

			// Find the nearest colleague who saw it and can complain
			CAI_BaseColleague *pNearest = NULL;
			float flNearestDistSqr = Square( 500 );
			for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
			{
				CAI_BaseColleague *pColleague = dynamic_cast< CAI_BaseColleague * >( g_AI_Manager.AccessAIs()[i] );
				if ( !pColleague || pColleague == this )
					continue;

				if ( pColleague->IsAlive() && pColleague->FVisible( this, MASK_BLOCKLOS ) && !pColleague->IsScripting() && pColleague->IsOkToSpeak( SPEECH_IMPORTANT ) )
				{
					Vector vDiff = subInfo.GetAttacker()->GetAbsOrigin() - pColleague->GetAbsOrigin();
					float flDistSqr = DotProduct( vDiff, vDiff );
					if ( flDistSqr < flNearestDistSqr )
					{
						flNearestDistSqr = flDistSqr;
						pNearest = pColleague;
					}
				}
			}

			if ( pNearest )
			{
				pNearest->Speak( "TLK_FRIENDLYFIRE" );
			}
		}
	}
	else if ( pInflictor && pInflictor->IsDetonator() && !IsGameEndAlly() && ( subInfo.GetDamageType() & DMG_BLAST ) )
	{
#ifdef _MSC_VER
		CBlackMesaBaseDetonator *pDet = ToBlackMesaBaseDetonator( pInflictor );
		if ( pDet && pDet->GetDetenatorID() == DETENATOR_TRIPMINE )
#else
		if ( pInflictor->IsDetonator() )
		if ( static_cast< CBlackMesaBaseDetonator * >( pInflictor )->GetDetenatorID() == DETENATOR_TRIPMINE )
#endif
		{
			// A tripmine blast always kills colleagues.
			subInfo.SetDamage( MAX( m_iHealth, subInfo.GetDamage() ) );
		}
	}

	return BaseClass::OnTakeDamage_Alive( subInfo );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::OnBehaviorChangeStatus( CAI_BehaviorBase *pBehavior, bool fCanFinishSchedule )
{
	bool bResult = BaseClass::OnBehaviorChangeStatus( pBehavior, fCanFinishSchedule );
	if ( !bResult )
	{
		if ( dynamic_cast< CAI_BurningBehavior * >( pBehavior ) )
			return true;

		if ( dynamic_cast< CAI_FollowBehavior * >( pBehavior ) )
			return ( m_NPCState == NPC_STATE_IDLE || m_NPCState == NPC_STATE_ALERT );
	}

	return bResult;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::InputEnableFollow( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_COLLEAGUE_PREVENT_FOLLOW );
}

void CAI_BaseColleague::InputDisableGeneralIdles( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_COLLEAGUE_NO_GENERAL_IDLES );
}

void CAI_BaseColleague::InputEnableGeneralIdles( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_COLLEAGUE_NO_GENERAL_IDLES );
}

//-----------------------------------------------------------------------------
// Purpose: the player hurt us
//-----------------------------------------------------------------------------
void CAI_BaseColleague::PlayerInfractionAnyalizer( const CTakeDamageInfo &info )
{
	if ( IsScripting() || !info.GetAttacker() || !info.GetAttacker()->IsPlayer() )
		return;

	if ( GetEnemy() )
	if ( !GetEnemy()->IsPlayer() )
		return;

	if ( IsOkToSpeak( SPEECH_PRIORITY ) )
	{
		SetSpeechTarget( info.GetAttacker() );
		Speak( TLK_NOSHOOT );
		GetExpresser()->SpokeConcept( TLK_WOUND );
	}

	if ( !IsGameEndAlly() && !m_FollowBehavior.GetFollowTarget() )
	if ( !( info.GetDamageType() & DMG_BLAST ) )
	{
		BecomeProvoked( info.GetAttacker(), 6.0 );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::ToggleFollow( CBaseEntity *pActivator )
{
	if ( !pActivator )
		return;

	m_bDontUseSemaphore = true;

	if ( ShouldPreventFollowing() )
	{
		if ( IsOkToSpeakInResponseToPlayer() )
		{
			if ( !PreventFollowPlayer() )
			{
				SetSpeechTarget( pActivator );
				Speak( TLK_STOPFOLLOW );
			}
			else
			{
				if ( GetExpresser()->SpokeConcept( TLK_HELLO ) || !Speak( TLK_HELLO ) )
				{
					if ( !Speak( "TLK_VITALIDLE" ) )
					{
						if ( !Speak( TLK_USE ) )
						{
							SetSpeechTarget( pActivator );
							Speak( TLK_STOPFOLLOW );
						}
					}
				}
			}

			DeferAllIdleSpeech();
		}

		m_FollowBehavior.SetFollowTarget( NULL );
	}
	else
	{
		GetExpresser()->SetSpokeConcept( TLK_HELLO, NULL );

		if ( ShouldStopFollowing( pActivator ) )
		{
			if ( IsOkToSpeak( SPEECH_PRIORITY ) )
			{
				m_FollowBehavior.SetFollowTarget( NULL );
				SetSpeechTarget( pActivator );
				Speak( TLK_STOPFOLLOW );
				if ( m_pSquad && MAKE_STRING( m_pSquad->GetName() ) == GetPlayerSquadName() )
				{
					RemoveFromSquad();
				}
			}
		}
		else
		{
			if ( IsOkToSpeak( SPEECH_PRIORITY ) )
			{
				m_FollowBehavior.SetFollowTarget( pActivator );
				SetSpeechTarget( pActivator );
				Speak( TLK_STARTFOLLOW );
				if ( !m_pSquad )
				{
					AddToSquad( GetPlayerSquadName() );
				}
			}
		}
	}

	m_bDontUseSemaphore = false;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::InputDisableFollow( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_COLLEAGUE_PREVENT_FOLLOW );
	m_FollowBehavior.SetFollowTarget( NULL );
	RemoveFromSquad();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
int CAI_BaseColleague::SelectScheduleDanger()
{
	if ( m_FragEvadeBehavior.CanSelectSchedule() )
	{
		DeferSchedulingToBehavior( &m_FragEvadeBehavior );
		return CAI_PlayerAlly::SelectSchedule();
	}

	if ( m_MoveAwayBehavior.CanSelectSchedule() )
	{
		// This picks the frag behavior although the test above was for m_MoveAwayBehavior.
		DeferSchedulingToBehavior( &m_FragEvadeBehavior );
		return CAI_PlayerAlly::SelectSchedule();
	}

	if ( HasCondition( COND_PC_HURTBYFIRE ) )
	{
		ClearCondition( COND_PC_HURTBYFIRE );
		return SCHED_MOVE_AWAY;
	}

	return SCHED_NONE;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();
	// The event option is an entity class name, for example an item_* prop. ATTACH spawns it in the hand (once), DROP lets
	// it fall and REMOVE deletes it.
	if ( nEvent == AE_NPC_ITEM_ATTACH )
	{
		for ( CBaseEntity *pChild = FirstMoveChild(); pChild; pChild = pChild->NextMovePeer() )
		{
			if ( pChild->ClassMatches( pEvent->options ) )
				return;
		}

		CBaseEntity *pItem = CBaseEntity::CreateNoSpawn( pEvent->options, vec3_origin, vec3_angle );
		if ( pItem )
		{
			pItem->Spawn();

			if ( !pItem->AcceptInput( "AttachTo", this, this, variant_t(), 0 ) )
			{
				UTIL_Remove( pItem );
			}
		}
	}
	else if ( nEvent == AE_NPC_ITEM_DROP )
	{
		for ( CBaseEntity *pChild = FirstMoveChild(); pChild; pChild = pChild->NextMovePeer() )
		{
			if ( pChild->ClassMatches( pEvent->options ) )
			{
				pChild->AcceptInput( "Fall", this, this, variant_t(), 0 );
			}
		}
	}
	else if ( nEvent == AE_NPC_ITEM_REMOVE )
	{
		for ( CBaseEntity *pChild = FirstMoveChild(); pChild; pChild = pChild->NextMovePeer() )
		{
			if ( pChild->ClassMatches( pEvent->options ) )
			{
				UTIL_Remove( pChild );
			}
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::Event_Killed( const CTakeDamageInfo &info )
{
	if ( info.GetAttacker()->IsPlayer() )
	{
		DeferAllIdleSpeech( random->RandomFloat( 10, 30 ) );

		// Everyone who saw the player kill me turns on him
		for ( int i = 0; i < g_AI_Manager.NumAIs(); i++ )
		{
			CAI_BaseColleague *pColleague = dynamic_cast< CAI_BaseColleague * >( g_AI_Manager.AccessAIs()[i] );
			if ( !pColleague || pColleague == this )
				continue;

			if ( !pColleague->IsAlive() || !pColleague->FVisible( this, MASK_BLOCKLOS ) || pColleague->IsScripting() )
				continue;

			if ( pColleague->GetEnemy() && pColleague->GetEnemy() != info.GetAttacker() && !GetEnemies()->HasEludedMe( pColleague->GetEnemy() ) )
				continue;

			if ( ( info.GetAttacker()->GetAbsOrigin() - pColleague->GetAbsOrigin() ).LengthSqr() > Square( 500.0 ) )
				continue;

			if ( pColleague->GetActiveWeapon() || FClassnameIs( pColleague, "npc_human_security" ) )
			{
				if ( !pColleague->IsGameEndAlly() )
				{
					pColleague->BecomeProvoked( info.GetAttacker(), -1 );
					pColleague->SetSpeechTarget( info.GetAttacker() );
				}
			}

			if ( pColleague->IsOkToSpeak( SPEECH_PRIORITY ) )
			{
				pColleague->SetSpeechTarget( info.GetAttacker() );
				pColleague->Speak( TLK_BETRAYED );
			}
		}
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAI_BaseColleague::SpeakSentence( int sentenceType )
{
	switch ( sentenceType )
	{
	case COLLEAGUE_SENTENCE_GRENADE_FOE:
	case COLLEAGUE_SENTENCE_GRENADE_FRIEND:
		{
			CFmtStrN<128> modifiers( "grenadeowner:%s", sentenceType == COLLEAGUE_SENTENCE_GRENADE_FOE ? "foe" : "friend" );
			SpeakIfAllowed( TLK_DANGER, modifiers );
		}
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAI_BaseColleague::CreateBehaviors()
{
	AddBehavior( &m_FragEvadeBehavior );
	AddBehavior( &m_MoveAwayBehavior );
	AddBehavior( &m_BurningBehavior );

	return BaseClass::CreateBehaviors();
}

AI_BEGIN_CUSTOM_NPC( npc_cai_basecolleague, CAI_BaseColleague )

	DECLARE_ANIMEVENT( AE_NPC_ITEM_ATTACH )
	DECLARE_ANIMEVENT( AE_NPC_ITEM_DROP )
	DECLARE_ANIMEVENT( AE_NPC_ITEM_REMOVE )

AI_END_CUSTOM_NPC()

BEGIN_DATADESC( CAI_BaseColleague )
	DEFINE_USEFUNC( Use ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableFollow", InputEnableFollow ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableFollow", InputDisableFollow ),
	DEFINE_INPUTFUNC( FIELD_VOID, "CeaseFollowing", InputCeaseFollowing ),
	DEFINE_OUTPUT( m_OnPlayerUse, "OnPlayerUse" ),
	DEFINE_KEYFIELD( m_ExpressionType, FIELD_INTEGER, "expressiontype" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableGeneralIdles", InputEnableGeneralIdles ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableGeneralIdles", InputDisableGeneralIdles ),
END_DATADESC()

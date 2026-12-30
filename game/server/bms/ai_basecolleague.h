//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the friendly Black Mesa staff: npc_human_security, npc_human_scientist and its variants.
//			Following the player, getting angry at the player, faces, grenade dodging and item animations.
//
//=============================================================================//

#ifndef AI_BASECOLLEAGUE_H
#define AI_BASECOLLEAGUE_H
#ifdef _WIN32
#pragma once
#endif

#include "npc_playercompanion.h"
#include "ai_behavior_burn.h"
#include "ai_behavior_moveaway.h"
#include "ai_behavior_fragevade.h"

class CAI_BaseColleague : public CNPC_PlayerCompanion
{
public:
	DECLARE_CLASS( CAI_BaseColleague, CNPC_PlayerCompanion );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Activate();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Event_KilledOther( CBaseEntity* a0, CTakeDamageInfo const& a1 );
	virtual void Use( CBaseEntity* a0, CBaseEntity* a1, USE_TYPE a2, float a3 );
	virtual void ModifyOrAppendCriteria( AI_CriteriaSet& a0 );
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual float PlayScene( char const* a0, float a1, AI_Response* a2, IRecipientFilter* a3 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual void OnKilledNPC( CBaseCombatCharacter* a0 );
	virtual Disposition_t IRelationType( CBaseEntity* a0 );
	virtual void GatherConditions();
	virtual int SelectSchedule();
	virtual void BuildScheduleTestBits();
	virtual bool OnBehaviorChangeStatus( CAI_BehaviorBase* a0, bool a1 );
	virtual int GetSoundInterests();
	virtual CSound * GetBestSound( int a0 );
	virtual bool IsCommandable();
	virtual void SpeakSentence( int a0 );
	virtual CAI_Expresser * GetExpresser() { return CAI_BaseActor::GetExpresser(); }
	virtual bool CreateBehaviors();
	virtual const char * SelectRandomExpressionForState( NPC_STATE a0 );
	virtual void OnStartSpeaking();
	virtual bool ShouldRegenerateHealth();
	virtual void DoCustomSpeechAI();
	virtual int SelectScheduleDanger();
	virtual bool IgnorePlayerPushing();
	virtual bool IsReadinessCapable();
	virtual bool AllowGeneralIdleTalk();
	virtual bool PreventFollowPlayer();
	virtual void ToggleFollow( CBaseEntity* a0 );
	virtual bool ShouldPreventFollowing();
	virtual bool ShouldStopFollowing( CBaseEntity* a0 );
	virtual bool IsPredisaster();
	virtual bool IsProvoked();
	virtual bool IsScripting();
	virtual void BecomeProvoked( CBaseEntity* a0, float a1 );
	virtual void PlayerInfractionAnyalizer( CTakeDamageInfo const& a0 );
	virtual void PrecacheModelComponents();
	virtual bool IsProvokedForever() { return m_flProvokedDuration < 0; }
	void InputEnableFollow( inputdata_t &inputdata );
	void InputDisableFollow( inputdata_t &inputdata );
	void InputCeaseFollowing( inputdata_t &inputdata );
	void InputEnableGeneralIdles( inputdata_t &inputdata );
	void InputDisableGeneralIdles( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

protected:
	// Seconds to stay an enemy of the player.
	float					m_flProvokedDuration;	// 0x14e4: <0 means provoked until death
	COutputEvent			m_OnPlayerUse;			// 0x14e8
	CAI_BurningBehavior		m_BurningBehavior;		// 0x1500
	CAI_MoveAwayBehavior	m_MoveAwayBehavior;		// 0x1514
	CAI_FragEvadeBehavior	m_FragEvadeBehavior;	// 0x1524

public:
	// Keyvalue "expressiontype": 1 scared, 2 normal, 3 angry face. 0 = scared or normal at random.
	int						m_ExpressionType;		// 0x153c
	// sizeof 0x1540: derived classes' schedule loaders sit at 0x1540, their members start at 0x1544
};

#endif // AI_BASECOLLEAGUE_H

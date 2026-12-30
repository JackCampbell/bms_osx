//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: NextBot based bot NPC.
//
//=============================================================================//

#ifndef BOTAI_H
#define BOTAI_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBot.h"
#include "NextBotBehavior.h"
#include "BotAIBody.h"
#include "BotAILocoMotion.h"
#include "BotAIVision.h"
#include "BotAIIntention.h"
#include "BotAIAnimationLayer.h"
#include "tier2/resourceprecacher.h"

DECLARE_AUTO_LIST( IBotAIAutoList );

// One static object per bot type, for precaching and for the co-op director, which can only spawn registered types.
// Trap: the constructor always links the new one behind the first, so with three types or more only the first and the
// last registered are in the list.
class IBotAIRegister
{
public:
	IBotAIRegister()
	{
		m_pNext = NULL;

		if ( GetHead() )
			GetHead()->m_pNext = this;
		else
			GetHead() = this;
	}

	virtual ~IBotAIRegister() { }

	virtual void Precache( IPrecacheHandler *pPrecacheHandler, bool bPrecache, ResourceList_t hResourceList ) = 0;
	virtual const char *GetEntityClassName( void ) = 0;

	static IBotAIRegister *&GetHead( void ) { static IBotAIRegister *s_pHead = NULL; return s_pHead; }

	IBotAIRegister *m_pNext;
};

class CBotAI : public NextBotCombatCharacter, public IBotAIAutoList
{
public:
	DECLARE_CLASS( CBotAI, NextBotCombatCharacter );
	DECLARE_SERVERCLASS();

	CBotAI();
	virtual ~CBotAI();

	virtual void Spawn( void );
	virtual void OnSequenceChanged( int nOldSequence, int nNewSequence );

	virtual CBotAI *MyBotAIPointer( void ) const { return const_cast< CBotAI * >( this ); }
	virtual CBotAI *GetEntity( void ) const { return MyBotAIPointer(); }

	virtual void CreateComponents( void ) = 0;
	virtual const char *SelectModelName( void ) const = 0;

	// INextBot
	virtual void Update( void );
	virtual bool IsAbleToBlockMovementOf( const INextBot *botInMotion ) const;
	virtual bool IsEnemy( const CBaseEntity *them ) const;
	virtual bool IsFriend( const CBaseEntity *them ) const;
	virtual CBotAIBody *GetBodyInterface( void ) const { return m_body; }
	virtual CBotAIIntention *GetIntentionInterface( void ) const { return m_intention; }
	virtual CBotAILocomotion *GetLocomotionInterface( void ) const { return m_locomotor; }
	virtual CBotAIVision *GetVisionInterface( void ) const { return m_vision; }

	virtual bool IsCandiateForMeleeAttack( const CKnownEntity *threat ) const;
	virtual float GetMeleeAttackRange( void ) const { return 0.0f; }
	virtual float GetMeleeAttackCone( void ) const { return 0.0f; }
	virtual float OnStartMeleeAttack( CBaseEntity *pTarget ) { return 0.0f; }
	virtual void OnFinishMeleeAttack( void ) { }
	virtual bool IsImmediateThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat ) const;
	virtual const CKnownEntity *SelectMoreDangerousThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const;

	void UpdateClientAnimationLayers( void );

	float GetDesiredPathLookAheadRange( void ) const;
	float GetDesiredEngageRange( void ) const;
	float GetAttackRange( void ) const;

	bool IsLineOfFireClear( const Vector &from, const Vector &to ) const;
	bool IsLineOfFireClear( const Vector &to ) const;
	bool IsLineOfFireClear( const Vector &from, CBaseEntity *who ) const;
	bool IsLineOfFireClear( CBaseEntity *who ) const;

	void SetAttentionFocus( CBaseEntity *pFocus );
	void ClearAttentionFocus( void );
	bool IsAttentionFocused( void ) const;
	bool IsAttentionFocusedOn( CBaseEntity *pEntity ) const;

	const CKnownEntity *SelectCloserThreat( const CKnownEntity *threat1, const CKnownEntity *threat2 ) const;

	int GetDifficulty( void ) const { return m_iDifficulty; }
#ifdef BMS_WIN32_SERVER
	__declspec(noinline) float GetSequenceTimeRemaining();
#endif
	bool IsMeleeAttacking( void ) const { return m_bIsMeleeAttacking; }
	const CUtlVector< CHandle< CBotAI > > &GetNeighbors( void ) const { return m_neighbors; }

protected:
	CBotAILocomotion *m_locomotor;
	CBotAIBody *m_body;
	CBotAIIntention *m_intention;
	CBotAIVision *m_vision;

	CUtlVector< CBotAIAnimationLayer > m_clientAnimatedOverlay;
	CNetworkVar( float, m_sequenceStartTime );

	EHANDLE m_hAttentionFocus;
	int m_iDifficulty;
	int m_iUnknown968;
	bool m_bIsMeleeAttacking;
	CUtlVector< CHandle< CBotAI > > m_neighbors;		// nothing fills this, so bots never step out of each other's way
};

class CBotAIDefaultIntention : public CBotAIIntention
{
public:
	CBotAIDefaultIntention( CBotAI *pBot ) : CBotAIIntention( pBot ) { }

	virtual Action< CBotAI > *InitialAction( void ) const;
};

#endif // BOTAI_H

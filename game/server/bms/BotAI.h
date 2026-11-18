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
#include "NextBotBodyInterface.h"
#include "NextBotLocomotionInterface.h"
#include "NextBotVisionInterface.h"

class CBotAIBody : public IBody
{
public:
	CBotAIBody( INextBot *bot ) : IBody( bot ) {}
};

class CBotAILocomotion : public ILocomotion
{
public:
	CBotAILocomotion( INextBot *bot ) : ILocomotion( bot ) {}

	virtual void SetAcceleration( const Vector &accel ) = 0;
	virtual void SetVelocity( const Vector &vel ) = 0;
};

DECLARE_AUTO_LIST( IBotAIAutoList );

class CBotAI : public NextBotCombatCharacter, public IBotAIAutoList
{
public:
	DECLARE_CLASS( CBotAI, NextBotCombatCharacter );

	virtual CBotAI *MyBotAIPointer( void ) const;

	// The names of these two pure virtuals (vtable slots 350/351) are not known.
	virtual void PureVirtual350( void ) = 0;
	virtual void PureVirtual351( void ) = 0;

	// INextBot
	virtual void Update( void );
	virtual bool IsAbleToBlockMovementOf( const INextBot *botInMotion ) const;
	virtual bool IsEnemy( const CBaseEntity *them ) const;
	virtual bool IsFriend( const CBaseEntity *them ) const;
	virtual CBotAIBody *GetBodyInterface( void ) const;
	virtual IIntention *GetIntentionInterface( void ) const;
	virtual CBotAILocomotion *GetLocomotionInterface( void ) const;
	virtual IVision *GetVisionInterface( void ) const;

	virtual bool IsCandiateForMeleeAttack( const CKnownEntity *threat ) const;
	virtual float GetMeleeAttackRange( void ) const;
	virtual float GetMeleeAttackCone( void ) const;
	virtual float OnStartMeleeAttack( CBaseEntity *pTarget );
	virtual void OnFinishMeleeAttack( void );
	virtual bool IsImmediateThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat ) const;
	virtual const CKnownEntity *SelectMoreDangerousThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const;

	float GetDesiredPathLookAheadRange() const;
	float GetDesiredEngageRange() const;

	void SetAttentionFocus( CBaseEntity *pFocus );
	void ClearAttentionFocus( void );
};

#endif // BOTAI_H

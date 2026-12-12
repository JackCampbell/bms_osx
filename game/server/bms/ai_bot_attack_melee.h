//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behaviors: melee attack and the root action.
//
//=============================================================================//

#ifndef AI_BOT_ATTACK_MELEE_H
#define AI_BOT_ATTACK_MELEE_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"

class CBotAttackMelee : public Action< CBotAI >
{
public:
	CBotAttackMelee( CBaseEntity *pTarget );

	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );
	virtual ActionResult< CBotAI > Update( CBotAI *me, float interval );
	virtual void OnEnd( CBotAI *me, Action< CBotAI > *nextAction );
	virtual ActionResult< CBotAI > OnSuspend( CBotAI *me, Action< CBotAI > *interruptingAction );

	virtual const char *GetName( void ) const;

	static bool IsPossible( CBotAI *me, const CKnownEntity *threat );

private:
	CHandle< CBaseEntity > m_hTarget;
	CountdownTimer m_attackTimer;
};

class CBotMainAction : public Action< CBotAI >
{
public:
	virtual Action< CBotAI > *InitialContainedAction( CBotAI *me );

	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );

	virtual EventDesiredResult< CBotAI > OnKilled( CBotAI *me, const CTakeDamageInfo &info );
	virtual EventDesiredResult< CBotAI > OnInjured( CBotAI *me, const CTakeDamageInfo &info );

	virtual QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const;
	virtual const CKnownEntity *SelectMoreDangerousThreat( const INextBot *me, const CBaseCombatCharacter *subject, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const;

#ifdef BMS_WIN32_SERVER
	virtual const char *GetName( void ) const { return "MainAction"; }
#else
	virtual const char *GetName( void ) const;
#endif
};

#endif // AI_BOT_ATTACK_MELEE_H

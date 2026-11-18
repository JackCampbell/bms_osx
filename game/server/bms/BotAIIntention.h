//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Intention component of the BotAI bots
//
//=============================================================================//

#ifndef BOTAIINTENTION_H
#define BOTAIINTENTION_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBotIntentionInterface.h"
#include "NextBotBehavior.h"

class CBotAI;

class CBotAIIntention : public IIntention
{
public:
	CBotAIIntention( CBotAI *pBot );
	virtual ~CBotAIIntention();

	virtual void Reset( void );
	virtual void Update( void );

	virtual INextBotEventResponder *FirstContainedResponder( void ) const { return m_behavior; }
	virtual INextBotEventResponder *NextContainedResponder( INextBotEventResponder *current ) const { return NULL; }

	virtual Action< CBotAI > *InitialAction( void ) const = 0;

private:
	CBotAI *m_pBot;
	Behavior< CBotAI > *m_behavior;
};

#endif // BOTAIINTENTION_H

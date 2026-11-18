//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: attack the current threat.
//
//=============================================================================//

#ifndef AI_BOT_ATTACK_H
#define AI_BOT_ATTACK_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"
#include "Path/NextBotPathFollow.h"
#include "Path/NextBotChasePath.h"

class CBotAttack : public Action< CBotAI >
{
public:
	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );
	virtual ActionResult< CBotAI > Update( CBotAI *me, float interval );

	virtual const char *GetName( void ) const;

	static bool IsPossible( CBotAI *me );

private:
	PathFollower m_path;
	ChasePath m_chasePath;
};

#endif // AI_BOT_ATTACK_H

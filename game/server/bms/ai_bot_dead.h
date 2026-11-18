//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: dead.
//
//=============================================================================//

#ifndef AI_BOT_DEAD_H
#define AI_BOT_DEAD_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"
#include "takedamageinfo.h"

class CBotDead : public Action< CBotAI >
{
public:
	CBotDead();
	CBotDead( const CTakeDamageInfo &info );

	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );

	virtual const char *GetName( void ) const;

private:
	CTakeDamageInfo m_damageInfo;
};

#endif // AI_BOT_DEAD_H

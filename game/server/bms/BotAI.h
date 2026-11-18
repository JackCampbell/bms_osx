//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: NextBot-based bots (zombies)
//
//=============================================================================//

#ifndef BOTAI_H
#define BOTAI_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBot.h"

DECLARE_AUTO_LIST( IBotAIAutoList );

class CBotAI : public NextBotCombatCharacter, public IBotAIAutoList
{
public:
	DECLARE_CLASS( CBotAI, NextBotCombatCharacter );
};

#endif // BOTAI_H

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

DECLARE_AUTO_LIST( IBotAIAutoList );

class CBotAI : public NextBotCombatCharacter, public IBotAIAutoList
{
public:
	DECLARE_CLASS( CBotAI, NextBotCombatCharacter );

	float GetDesiredPathLookAheadRange() const;
	float GetDesiredEngageRange() const;
};

#endif // BOTAI_H

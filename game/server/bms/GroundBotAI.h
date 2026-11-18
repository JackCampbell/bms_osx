//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: BotAI bot that walks on the ground
//
//=============================================================================//

#ifndef GROUNDBOTAI_H
#define GROUNDBOTAI_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"
#include "GroundBotAILocomotion.h"

class CGroundBotAI : public CBotAI
{
public:
	DECLARE_CLASS( CGroundBotAI, CBotAI );

	virtual CGroundBotAI *GetEntity( void ) const;
	virtual CGroundBotAILocomotion *GetLocomotionInterface( void ) const;
};

#endif // GROUNDBOTAI_H

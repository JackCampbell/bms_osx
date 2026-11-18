//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Locomotion component shared by the BotAI bots
//
//=============================================================================//

#ifndef BOTAILOCOMOTION_H
#define BOTAILOCOMOTION_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBotLocomotionInterface.h"

class CBotAI;

struct SBotAILocomotionParams
{
	CBotAI *m_pBot;
};

class CBotAILocomotion : public ILocomotion
{
public:
	CBotAILocomotion( const SBotAILocomotionParams &params );
	virtual ~CBotAILocomotion();

	virtual void SetAcceleration( const Vector &accel ) = 0;
	virtual void SetVelocity( const Vector &vel ) = 0;
};

#endif // BOTAILOCOMOTION_H

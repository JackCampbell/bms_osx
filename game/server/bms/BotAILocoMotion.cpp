//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Locomotion component shared by the BotAI bots
//
//=============================================================================//

#include "cbase.h"
#include "BotAI.h"
#include "BotAILocoMotion.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

CBotAILocomotion::~CBotAILocomotion()
{
}

CBotAILocomotion::CBotAILocomotion( const SBotAILocomotionParams &params ) : ILocomotion( params.m_pBot )
{
}
